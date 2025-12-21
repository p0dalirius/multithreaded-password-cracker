#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <pthread.h>
#include <fcntl.h>
#include <unistd.h>
#include <time.h>
#include <openssl/evp.h>
#include <openssl/des.h>

#include "candidates_queue/candidates_queue.h"
#include "worker/worker.h"
#include "utils/utils.h"
#include "producer/producer.h"
#include "logger/logger.h"

#define _NUM_THREADS 32

pthread_mutex_t mutex_report_value;
pthread_t threads[_NUM_THREADS];
short threads_running = 1;

const char *banner = "Multithreaded MD5 Password Cracker";

/*
    Handler for SIGINT signal
    @param _: _ parameter
*/
void handler_sigint(int signal) {
    threads_running = 0;
    char message[100];
    sprintf(message, "\nReceived signal %d. Preparing for stop ...", signal);
    logger_error(message);
    exit(-1);
}

int main(int argc, char **argv) {
    printf("%s\n\n", banner);

    short thread_id = 0; // Thread counter in loops
    char message[255]; // Message buffer
    ThreadArgs args;
    args.threads_running = &threads_running;
    // Initialize a real mutex and point args to it
    pthread_mutex_t mutex_threads_running;
    args.mutex_threads_running = &mutex_threads_running;
    pthread_mutex_init(args.mutex_threads_running, NULL);

    // Parse command line arguments
    CmdOptions opts;
    if (parseArgs(argc, argv, &opts) != 0) {
        return 1;
    }
    args.target_md5_hex = opts.target;
    
    // Connecting Signal INTERRUPT (Ctrl + C) to function handler_sigint
    signal(SIGINT, handler_sigint);

    // Starting
    logger_info("Started!");
    sprintf(message, "Workers : %d", _NUM_THREADS);
    logger_info(message);

    // Setup candidates queue
    if (opts.debug) {
        logger_debug("Initializing candidates queue ...");
    }
    // Initialize a real queue and point args to it
    CandidatesQueue queue;
    args.queue = &queue;
    if (candidates_queue_init(args.queue, 1024) != 0) {
        fprintf(stderr, "[-] Failed to initialize password queue\n");
        return 1;
    }
    if (opts.debug) {
        logger_debug("Successfully initialized candidates queue!");
    }

    // Loading candidates from wordlist
    sprintf(message, "Loading candidates from wordlist '%s' ...", opts.wordlist_path);
    logger_info(message);
    if (opts.debug) {
        struct stat st;
        if (stat(opts.wordlist_path, &st) == 0) {
            sprintf(message, "Wordlist file size: %lld bytes", (long long)st.st_size);
            logger_debug(message);
        } else {
            logger_debug("Could not get wordlist file size.");
        }
    }
    if (opts.debug) {
        logger_debug("Starting async producer (100000 backlog)...");
    }
    ProducerHandle prod;
    if (producer_start(opts, args.queue, &threads_running, 100000, &prod) != 0) {
        logger_error("Failed to start producer thread!");
        return 1;
    }
    if (opts.debug) {
        sprintf(message, "  | initial queued: %zu", candidates_queue_count(args.queue));
        logger_debug(message);
    }
    
    // Setup workers
    if (opts.debug) {
        logger_debug("Setting up workers...");
    }

    args.threads_running = &threads_running;
    if (opts.debug) {
        logger_debug("Successfully set up workers!");
    }

    // Starting workers and saving them in threads[...] table
    logger_info("Starting workers ...");
    logger_date_printf("INFO:  |");
    int created_threads = 0;
    for (thread_id = 0; thread_id < _NUM_THREADS; thread_id++) {
        printf("%d|", thread_id);
        sleep(0.25);
        pthread_mutex_lock(args.mutex_threads_running);
        if (threads_running) {
            pthread_create(&threads[thread_id], NULL, worker_thread, &args);
            created_threads++;
        }
        pthread_mutex_unlock(args.mutex_threads_running);
    }
    printf("\n\n");
    
    // Stop condition: either a password was found (threads_running==0)
    // or the queue is drained (producer closed and no items left).
    for (;;) {
        pthread_mutex_lock(args.mutex_threads_running);
        short running = *args.threads_running;
        pthread_mutex_unlock(args.mutex_threads_running);
        if (!running) {
            break;
        }
        if (candidates_queue_is_drained(args.queue)) {
            pthread_mutex_lock(args.mutex_threads_running);
            *args.threads_running = 0;
            pthread_mutex_unlock(args.mutex_threads_running);
            break;
        }
        usleep(250000);
    }

    // Stopping workers
    printf("\n");
    logger_info("Stopping workers ...");
    logger_date_printf("INFO:  |");
    for (thread_id = 0; thread_id < _NUM_THREADS; thread_id++) {
        printf("%d|", thread_id);
        pthread_join(threads[thread_id], NULL);
    }
    printf("\n\n");
    // Ensure producer has finished before destroying the queue
    producer_join(&prod);
    candidates_queue_destroy(args.queue);

    logger_info("Stopped!");
    exit(0);
}
