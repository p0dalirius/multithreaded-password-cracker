// Thread-safe password queue for multiple producers and consumers.
// Items are owned by the queue on push (string is duplicated) and owned by
// the consumer on pop (caller must free()).
//
// API:
//   int  candidates_queue_init(CandidatesQueue*, size_t capacity);
//   void candidates_queue_close(CandidatesQueue*);   // signal no more pushes
//   void candidates_queue_destroy(CandidatesQueue*); // free resources (after
//   close) int  candidates_queue_push(CandidatesQueue*, const char* password);
//   // 1 ok, 0 closed, -1 err int  candidates_queue_pop(CandidatesQueue*,
//   char** out);            // 1 ok, 0 drained, -1 err int
//   candidates_queue_bulk_push(CandidatesQueue*, const char* const* list,
//   size_t count); // pushes in order void
//   candidates_queue_enable_fifo_guard(CandidatesQueue*, bool enable); //
//   verify FIFO at runtime

#ifndef candidates_queue_H
#define candidates_queue_H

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

#endif // candidates_queue_H
