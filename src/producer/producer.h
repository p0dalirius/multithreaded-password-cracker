#ifndef PRODUCER_H
#define PRODUCER_H

#include "../candidates_queue/candidates_queue.h"
#include "../utils/utils.h"

int producer(CmdOptions opts, CandidatesQueue *queue, short threads_running);

#endif // PRODUCER_H