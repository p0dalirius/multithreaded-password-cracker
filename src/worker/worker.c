#include <openssl/evp.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

#include "candidates_queue/candidates_queue.h"
#include "worker.h"

static bool stop_requested(WorkerState *state) {
  pthread_mutex_lock(&state->mutex);
  bool stopped = state->stop_requested;
  pthread_mutex_unlock(&state->mutex);
  return stopped;
}

static void report_worker_error(ThreadArgs *args) {
  pthread_mutex_lock(&args->state->mutex);
  if (!args->state->stop_requested) {
    args->state->worker_error = true;
    args->state->stop_requested = true;
  }
  pthread_mutex_unlock(&args->state->mutex);
  candidates_queue_close(args->queue);
}

void *worker_thread(void *argument) {
  ThreadArgs *args = argument;
  EVP_MD_CTX *digest_context = EVP_MD_CTX_new();
  if (digest_context == NULL) {
    report_worker_error(args);
    return NULL;
  }

  char *candidate = NULL;
  int pop_result;
  while ((pop_result = candidates_queue_pop(args->queue, &candidate)) == 1) {
    if (stop_requested(args->state)) {
      free(candidate);
      break;
    }

    unsigned char digest[EVP_MAX_MD_SIZE];
    unsigned int digest_length = 0;
    if (EVP_DigestInit_ex(digest_context, args->digest_algorithm, NULL) != 1 ||
        EVP_DigestUpdate(digest_context, candidate, strlen(candidate)) != 1 ||
        EVP_DigestFinal_ex(digest_context, digest, &digest_length) != 1 ||
        digest_length != MD5_DIGEST_SIZE) {
      free(candidate);
      report_worker_error(args);
      break;
    }

    if (memcmp(digest, args->target_md5, MD5_DIGEST_SIZE) == 0) {
      pthread_mutex_lock(&args->state->mutex);
      bool recorded = !args->state->stop_requested;
      if (recorded) {
        args->state->found_password = candidate;
        args->state->password_found = true;
        args->state->stop_requested = true;
      }
      pthread_mutex_unlock(&args->state->mutex);
      if (recorded) {
        candidate = NULL;
      }
      free(candidate);
      candidates_queue_close(args->queue);
      break;
    }

    free(candidate);
    candidate = NULL;
  }

  if (pop_result < 0) {
    report_worker_error(args);
  }
  EVP_MD_CTX_free(digest_context);
  return NULL;
}
