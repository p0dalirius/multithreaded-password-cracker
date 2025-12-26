#ifndef PRODUCER_H
#define PRODUCER_H

#include "../candidates_queue/candidates_queue.h"
#include "../utils/utils.h"

typedef struct ProducerHandle {
  pthread_t thread;
} ProducerHandle;

int producer_start(CmdOptions opts, CandidatesQueue *queue,
                   short *threads_running, size_t target_backlog,
                   ProducerHandle *out);
int producer_join(ProducerHandle *handle);

#endif // PRODUCER_H