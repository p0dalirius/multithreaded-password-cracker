#ifndef CANDIDATES_QUEUE_H
#define CANDIDATES_QUEUE_H

#include <pthread.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct CandidatesQueue {
  char **ring_buffer;
  uint64_t *seq_ring_buffer; // sequence number per slot (debug/guard)
  size_t capacity;
  size_t head;
  size_t tail;
  size_t count;
  bool closed;
  // FIFO verification (optional):
  bool fifo_guard_enabled;
  uint64_t next_seq_push;
  uint64_t next_seq_pop_expected;
  pthread_mutex_t mutex;
  pthread_cond_t not_empty;
  pthread_cond_t not_full;
} CandidatesQueue;

int candidates_queue_init(CandidatesQueue *queue, size_t capacity);
void candidates_queue_close(CandidatesQueue *queue);
void candidates_queue_destroy(CandidatesQueue *queue);
int candidates_queue_push(CandidatesQueue *queue, const char *password);
int candidates_queue_pop(CandidatesQueue *queue, char **out_password);
int candidates_queue_bulk_push(CandidatesQueue *queue,
                               const char *const *passwords, size_t count);
void candidates_queue_enable_fifo_guard(CandidatesQueue *queue, bool enable);
size_t candidates_queue_count(CandidatesQueue *queue);
bool candidates_queue_is_closed(CandidatesQueue *queue);
bool candidates_queue_is_drained(CandidatesQueue *queue);
void candidates_queue_flush(CandidatesQueue *queue);

#endif
