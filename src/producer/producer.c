#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "candidates_queue/candidates_queue.h"
#include "logger/logger.h"
#include "producer/producer.h"

typedef struct ProducerContext {
  const char *wordlist_path;
  CandidatesQueue *queue;
  ProducerHandle *handle;
} ProducerContext;

static void trim_line_ending(char *line, ssize_t *length) {
  while (*length > 0 &&
         (line[*length - 1] == '\n' || line[*length - 1] == '\r')) {
    line[--(*length)] = '\0';
  }
}

static void *producer_thread(void *argument) {
  ProducerContext *context = argument;
  FILE *wordlist = fopen(context->wordlist_path, "r");
  if (wordlist == NULL) {
    logger_date_printf("ERROR: Failed to open wordlist '%s': %s\n",
                       context->wordlist_path, strerror(errno));
    context->handle->error = 1;
    candidates_queue_close(context->queue);
    free(context);
    return NULL;
  }

  char *line = NULL;
  size_t capacity = 0;
  ssize_t length;
  while ((length = getline(&line, &capacity, wordlist)) >= 0) {
    trim_line_ending(line, &length);
    int push_result = candidates_queue_push(context->queue, line);
    if (push_result < 0) {
      logger_error("Failed to queue a wordlist candidate.");
      context->handle->error = 1;
      break;
    }
    if (push_result == 0) {
      break;
    }
  }

  if (ferror(wordlist)) {
    logger_date_printf("ERROR: Failed while reading wordlist '%s'.\n",
                       context->wordlist_path);
    context->handle->error = 1;
  }

  free(line);
  fclose(wordlist);
  candidates_queue_close(context->queue);
  free(context);
  return NULL;
}

int producer_start(const char *wordlist_path, CandidatesQueue *queue,
                   ProducerHandle *out) {
  if (wordlist_path == NULL || queue == NULL || out == NULL) {
    return -1;
  }

  ProducerContext *context = calloc(1, sizeof(*context));
  if (context == NULL) {
    return -1;
  }
  context->wordlist_path = wordlist_path;
  context->queue = queue;
  context->handle = out;
  out->error = 0;

  int error = pthread_create(&out->thread, NULL, producer_thread, context);
  if (error != 0) {
    free(context);
    return -1;
  }
  return 0;
}

int producer_join(ProducerHandle *handle) {
  if (handle == NULL) {
    return -1;
  }
  return pthread_join(handle->thread, NULL);
}
