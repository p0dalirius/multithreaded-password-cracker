#ifndef PRODUCER_H
#define PRODUCER_H

#include "../candidates_queue/candidates_queue.h"

typedef struct ProducerHandle {
  pthread_t thread;
  int error;
} ProducerHandle;

int producer_start(const char *wordlist_path, CandidatesQueue *queue,
                   ProducerHandle *out);
int producer_join(ProducerHandle *handle);

#endif // PRODUCER_H
