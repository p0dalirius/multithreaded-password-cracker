#ifndef WORKER_H
#define WORKER_H

#include <stdbool.h>
#include <openssl/evp.h>

#include "../candidates_queue/candidates_queue.h"
#include "../utils/utils.h"

typedef struct WorkerState {
  pthread_mutex_t mutex;
  bool stop_requested;
  bool password_found;
  bool worker_error;
  char *found_password;
} WorkerState;

typedef struct ThreadArgs {
  CandidatesQueue *queue;
  const unsigned char *target_md5;
  const EVP_MD *digest_algorithm;
  WorkerState *state;
} ThreadArgs;

void *worker_thread(void *argument);

#endif
