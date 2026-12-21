#include <signal.h>
#include <openssl/evp.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#include "candidates_queue/candidates_queue.h"
#include "logger/logger.h"
#include "producer/producer.h"
#include "utils/utils.h"
#include "worker/worker.h"

#define DEFAULT_QUEUE_CAPACITY 4096

static volatile sig_atomic_t interrupted = 0;

static void handle_interrupt(int signal_number) {
  (void)signal_number;
  interrupted = 1;
}

static size_t available_cpus(void) {
  long cpu_count = sysconf(_SC_NPROCESSORS_ONLN);
  return cpu_count > 0 ? (size_t)cpu_count : 1;
}

static const EVP_MD *initialize_md5(void) {
  const EVP_MD *algorithm = EVP_md5();
  EVP_MD_CTX *context = EVP_MD_CTX_new();
  if (algorithm == NULL || context == NULL ||
      EVP_DigestInit_ex(context, algorithm, NULL) != 1) {
    EVP_MD_CTX_free(context);
    return NULL;
  }
  EVP_MD_CTX_free(context);
  return algorithm;
}

static void stop_workers(WorkerState *state) {
  pthread_mutex_lock(&state->mutex);
  state->stop_requested = true;
  pthread_mutex_unlock(&state->mutex);
}

static bool workers_stopped(WorkerState *state) {
  pthread_mutex_lock(&state->mutex);
  bool stopped = state->stop_requested;
  pthread_mutex_unlock(&state->mutex);
  return stopped;
}

int main(int argc, char **argv) {
  printf("Multithreaded MD5 Password Cracker\n\n");

  CmdOptions options;
  int parse_result = parse_args(argc, argv, &options);
  if (parse_result != 0) {
    return parse_result > 0 ? 0 : 1;
  }

  size_t worker_count = options.worker_count;
  if (worker_count == 0) {
    worker_count = available_cpus();
  }

  const EVP_MD *md5_algorithm = initialize_md5();
  if (md5_algorithm == NULL) {
    logger_error("OpenSSL MD5 support is unavailable.");
    return 1;
  }

  struct sigaction action = {0};
  action.sa_handler = handle_interrupt;
  sigemptyset(&action.sa_mask);
  if (sigaction(SIGINT, &action, NULL) != 0) {
    logger_error("Failed to install the SIGINT handler.");
    return 1;
  }

  WorkerState state = {
      .stop_requested = false,
      .password_found = false,
      .worker_error = false,
      .found_password = NULL,
  };
  if (pthread_mutex_init(&state.mutex, NULL) != 0) {
    logger_error("Failed to initialize the worker state.");
    return 1;
  }

  CandidatesQueue queue;
  if (candidates_queue_init(&queue, DEFAULT_QUEUE_CAPACITY) != 0) {
    logger_error("Failed to initialize the candidate queue.");
    pthread_mutex_destroy(&state.mutex);
    return 1;
  }

  pthread_t *threads = calloc(worker_count, sizeof(*threads));
  if (threads == NULL) {
    logger_error("Failed to allocate the worker thread list.");
    candidates_queue_destroy(&queue);
    pthread_mutex_destroy(&state.mutex);
    return 1;
  }

  ThreadArgs worker_args = {
      .queue = &queue,
      .target_md5 = options.target_md5,
      .digest_algorithm = md5_algorithm,
      .state = &state,
  };
  ProducerHandle producer = {0};

  logger_info("Started.");
  logger_date_printf("INFO: Workers: %zu\n", worker_count);
  logger_date_printf("INFO: Reading candidates from '%s'.\n",
                     options.wordlist_path);
  if (options.debug) {
    logger_date_printf("DEBUG: Candidate queue capacity: %d\n",
                       DEFAULT_QUEUE_CAPACITY);
  }

  if (producer_start(options.wordlist_path, &queue, &producer) != 0) {
    logger_error("Failed to start the producer thread.");
    free(threads);
    candidates_queue_destroy(&queue);
    pthread_mutex_destroy(&state.mutex);
    return 1;
  }

  size_t created_threads = 0;
  for (; created_threads < worker_count; ++created_threads) {
    int error = pthread_create(&threads[created_threads], NULL, worker_thread,
                               &worker_args);
    if (error != 0) {
      logger_date_printf("ERROR: Failed to start worker %zu: %s\n",
                         created_threads, strerror(error));
      stop_workers(&state);
      candidates_queue_close(&queue);
      break;
    }
  }

  struct timespec poll_delay = {.tv_sec = 0, .tv_nsec = 50000000};
  while (created_threads == worker_count && !workers_stopped(&state) &&
         !candidates_queue_is_drained(&queue)) {
    if (interrupted) {
      stop_workers(&state);
      candidates_queue_close(&queue);
      break;
    }
    nanosleep(&poll_delay, NULL);
  }

  candidates_queue_close(&queue);
  for (size_t i = 0; i < created_threads; ++i) {
    int error = pthread_join(threads[i], NULL);
    if (error != 0) {
      logger_date_printf("ERROR: Failed to join worker %zu: %s\n", i,
                         strerror(error));
      state.worker_error = true;
    }
  }
  int producer_join_error = producer_join(&producer);

  bool password_found = state.password_found;
  bool worker_error = state.worker_error;
  char *found_password = state.found_password;
  int producer_error = producer.error;

  free(threads);
  candidates_queue_destroy(&queue);
  pthread_mutex_destroy(&state.mutex);

  int exit_status;
  if (interrupted) {
    logger_warn("Interrupted.");
    exit_status = 130;
  } else if (created_threads != worker_count || worker_error || producer_error ||
             producer_join_error != 0) {
    logger_error("Stopped because of a runtime error.");
    exit_status = 1;
  } else if (password_found) {
    logger_date_printf("INFO: Found password: %s\n", found_password);
    exit_status = 0;
  } else {
    logger_warn("Password not found in the wordlist.");
    exit_status = 2;
  }

  free(found_password);
  return exit_status;
}
