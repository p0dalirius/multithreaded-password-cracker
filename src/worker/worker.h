#ifndef WORKER_H
#define WORKER_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <openssl/evp.h>

#include "../candidates_queue/candidates_queue.h"

/*
    Thread arguments
    @param queue: candidates queue
    @param target_md5_hex: target MD5 hex
*/
typedef struct ThreadArgs {
    CandidatesQueue *queue;
    const char *target_md5_hex;
    short *threads_running;
    pthread_mutex_t *mutex_threads_running;
} ThreadArgs;

/*
    Worker thread
    @param vargp: thread arguments
    @return: NULL
*/
void * worker_thread(void * vargp);

#endif // WORKER_H