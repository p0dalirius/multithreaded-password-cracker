#include "candidates_queue.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char *cq_strdup(const char *s) {
  if (s == NULL) {
    return NULL;
  }
  size_t n = strlen(s) + 1;
  char *p = (char *)malloc(n);
  if (p == NULL) {
    return NULL;
  }
  memcpy(p, s, n);
  return p;
}

int candidates_queue_init(CandidatesQueue *queue, size_t capacity) {
  if (queue == NULL || capacity == 0) {
    return -1;
  }
  queue->ring_buffer = (char **)calloc(capacity, sizeof(char *));
  if (queue->ring_buffer == NULL) {
    return -1;
  }
  queue->seq_ring_buffer = (uint64_t *)calloc(capacity, sizeof(uint64_t));
  if (queue->seq_ring_buffer == NULL) {
    free(queue->ring_buffer);
    return -1;
  }
  queue->capacity = capacity;
  queue->head = 0;
  queue->tail = 0;
  queue->count = 0;
  queue->closed = false;
  queue->fifo_guard_enabled = false;
  queue->next_seq_push = 0;
  queue->next_seq_pop_expected = 0;
  if (pthread_mutex_init(&queue->mutex, NULL) != 0) {
    free(queue->seq_ring_buffer);
    free(queue->ring_buffer);
    return -1;
  }
  if (pthread_cond_init(&queue->not_empty, NULL) != 0) {
    pthread_mutex_destroy(&queue->mutex);
    free(queue->seq_ring_buffer);
    free(queue->ring_buffer);
    return -1;
  }
  if (pthread_cond_init(&queue->not_full, NULL) != 0) {
    pthread_cond_destroy(&queue->not_empty);
    pthread_mutex_destroy(&queue->mutex);
    free(queue->seq_ring_buffer);
    free(queue->ring_buffer);
    return -1;
  }
  return 0;
}

size_t candidates_queue_count(CandidatesQueue *queue) {
  if (queue == NULL) {
    return 0;
  }
  size_t c;
  pthread_mutex_lock(&queue->mutex);
  c = queue->count;
  pthread_mutex_unlock(&queue->mutex);
  return c;
}

bool candidates_queue_is_closed(CandidatesQueue *queue) {
  if (queue == NULL)
    return true;
  bool closed;
  pthread_mutex_lock(&queue->mutex);
  closed = queue->closed;
  pthread_mutex_unlock(&queue->mutex);
  return closed;
}

bool candidates_queue_is_drained(CandidatesQueue *queue) {
  if (queue == NULL)
    return true;
  bool drained;
  pthread_mutex_lock(&queue->mutex);
  drained = (queue->closed && queue->count == 0);
  pthread_mutex_unlock(&queue->mutex);
  return drained;
}

void candidates_queue_close(CandidatesQueue *queue) {
  if (queue == NULL) {
    return;
  }
  pthread_mutex_lock(&queue->mutex);
  queue->closed = true;
  pthread_cond_broadcast(&queue->not_empty);
  pthread_cond_broadcast(&queue->not_full);
  pthread_mutex_unlock(&queue->mutex);
}

void candidates_queue_destroy(CandidatesQueue *queue) {
  if (queue == NULL) {
    return;
  }
  pthread_mutex_lock(&queue->mutex);
  for (size_t i = 0; i < queue->count; i++) {
    size_t idx = (queue->head + i) % queue->capacity;
    free(queue->ring_buffer[idx]);
  }
  pthread_mutex_unlock(&queue->mutex);
  pthread_cond_destroy(&queue->not_full);
  pthread_cond_destroy(&queue->not_empty);
  pthread_mutex_destroy(&queue->mutex);
  free(queue->ring_buffer);
  free(queue->seq_ring_buffer);
  queue->ring_buffer = NULL;
  queue->seq_ring_buffer = NULL;
  queue->capacity = 0;
  queue->head = queue->tail = queue->count = 0;
  queue->closed = true;
}

int candidates_queue_push(CandidatesQueue *queue, const char *password) {
  if (queue == NULL || password == NULL) {
    return -1;
  }
  pthread_mutex_lock(&queue->mutex);
  while (!queue->closed && queue->count == queue->capacity) {
    pthread_cond_wait(&queue->not_full, &queue->mutex);
  }
  if (queue->closed) {
    pthread_mutex_unlock(&queue->mutex);
    return 0;
  }
  char *copy = cq_strdup(password);
  if (copy == NULL) {
    pthread_mutex_unlock(&queue->mutex);
    return -1;
  }
  uint64_t seq = queue->next_seq_push++;
  queue->ring_buffer[queue->tail] = copy;
  queue->seq_ring_buffer[queue->tail] = seq;
  queue->tail = (queue->tail + 1) % queue->capacity;
  queue->count++;
  pthread_cond_signal(&queue->not_empty);
  pthread_mutex_unlock(&queue->mutex);
  return 1;
}

int candidates_queue_pop(CandidatesQueue *queue, char **out_password) {
  if (queue == NULL || out_password == NULL) {
    return -1;
  }
  pthread_mutex_lock(&queue->mutex);
  while (queue->count == 0 && !queue->closed) {
    pthread_cond_wait(&queue->not_empty, &queue->mutex);
  }
  if (queue->count == 0 && queue->closed) {
    pthread_mutex_unlock(&queue->mutex);
    *out_password = NULL;
    return 0;
  }
  char *ret = queue->ring_buffer[queue->head];
  uint64_t seq = queue->seq_ring_buffer[queue->head];
  if (queue->fifo_guard_enabled) {
    if (seq != queue->next_seq_pop_expected) {
      fprintf(stderr,
              "[-] FIFO violation detected: expected seq=%llu, got seq=%llu\n",
              (unsigned long long)queue->next_seq_pop_expected,
              (unsigned long long)seq);
      // Do not consume item on violation
      pthread_mutex_unlock(&queue->mutex);
      *out_password = NULL;
      return -1;
    }
    queue->next_seq_pop_expected++;
  }
  queue->ring_buffer[queue->head] = NULL;
  queue->head = (queue->head + 1) % queue->capacity;
  queue->count--;
  pthread_cond_signal(&queue->not_full);
  pthread_mutex_unlock(&queue->mutex);
  *out_password = ret;
  return 1;
}

int candidates_queue_bulk_push(CandidatesQueue *queue,
                               const char *const *passwords, size_t count) {
  if (queue == NULL || passwords == NULL) {
    return -1;
  }
  size_t pushed = 0;
  for (size_t i = 0; i < count; i++) {
    int r = candidates_queue_push(queue, passwords[i]);
    if (r <= 0) {
      return (int)pushed == 0 ? r : (int)pushed;
    }
    pushed++;
  }
  return (int)pushed;
}

void candidates_queue_enable_fifo_guard(CandidatesQueue *queue, bool enable) {
  if (queue == NULL)
    return;
  pthread_mutex_lock(&queue->mutex);
  if (enable && !queue->fifo_guard_enabled) {
    queue->next_seq_pop_expected =
        queue->count == 0 ? queue->next_seq_push
                          : queue->seq_ring_buffer[queue->head];
  }
  queue->fifo_guard_enabled = enable;
  pthread_mutex_unlock(&queue->mutex);
}

void candidates_queue_flush(CandidatesQueue *queue) {
  if (queue == NULL) {
    return;
  }
  pthread_mutex_lock(&queue->mutex);

  // Free any allocated strings in the buffer before discarding pointers
  for (size_t i = 0; i < queue->capacity; ++i) {
    if (queue->ring_buffer[i] != NULL) {
      free(queue->ring_buffer[i]);
      queue->ring_buffer[i] = NULL;
    }
    // It is safe to clear sequence numbers for a new run or discard
    if (queue->seq_ring_buffer) {
      queue->seq_ring_buffer[i] = 0;
    }
  }

  queue->head = 0;
  queue->tail = 0;
  queue->count = 0;
  if (queue->fifo_guard_enabled) {
    queue->next_seq_push = 0;
    queue->next_seq_pop_expected = 0;
  }
  pthread_cond_broadcast(&queue->not_full);
  pthread_mutex_unlock(&queue->mutex);
}
