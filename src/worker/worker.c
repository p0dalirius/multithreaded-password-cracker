#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <openssl/evp.h>

#include "candidates_queue/candidates_queue.h"
#include "worker.h"
#include "logger/logger.h"

void * worker_thread(void * vargp) {
    ThreadArgs *args = (ThreadArgs *)vargp;
    CandidatesQueue *queue = args->queue;
    const char *target_md5_hex = args->target_md5_hex;

    // Wait for 1 second to ensure all workers are started
    sleep(1);

    char *candidate = NULL;
    while (candidates_queue_pop(queue, &candidate) == 1 && candidate != NULL) {
        pthread_mutex_lock(args->mutex_threads_running);
        if (*args->threads_running != 0) {
            pthread_mutex_unlock(args->mutex_threads_running);

            unsigned char md5_digest[16];

            // Compute MD5 hash
            EVP_MD_CTX *mdctx = EVP_MD_CTX_new();
            EVP_DigestInit_ex(mdctx, EVP_md5(), NULL);
            EVP_DigestUpdate(mdctx, candidate, strlen(candidate));
            EVP_DigestFinal_ex(mdctx, md5_digest, NULL);
            EVP_MD_CTX_free(mdctx);

            // Convert digest to hex string
            char md5_string[33];
            for (int i = 0; i < 16; ++i) {
                sprintf(&md5_string[i * 2], "%02x", md5_digest[i]);
            }
            md5_string[32] = '\0';

            // Compare with target hash
            if (strcmp(md5_string, target_md5_hex) == 0) {
                char message[256];
                sprintf(message, "Found password: %s", candidate);
                logger_info(message);
                free(candidate);
                pthread_mutex_lock(args->mutex_threads_running);
                args->threads_running = 0;
                pthread_mutex_unlock(args->mutex_threads_running);
                // Normally: signal to other threads to stop as match found, etc.
                break;
            }

            free(candidate);
        }
    }

    return NULL;
}