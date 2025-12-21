#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <pthread.h>
#include <fcntl.h>
#include <unistd.h>
#include <time.h>
#include <errno.h>
#include <openssl/evp.h>
#include <openssl/des.h>

#include "producer/producer.h"
#include "candidates_queue/candidates_queue.h"
#include "utils/utils.h"
#include "logger/logger.h"

typedef struct ProducerContext {
    CmdOptions opts;
    CandidatesQueue *queue;
    short *threads_running;
    size_t target_backlog;
    FILE *fp;
} ProducerContext;

static void trim_line(char *line) {
    size_t len = strlen(line);
    while (len > 0 && (line[len-1] == '\n' || line[len-1] == '\r')) {
        line[--len] = '\0';
    }
}

static void * producer_thread(void *arg) {
    ProducerContext *ctx = (ProducerContext *)arg;
    const char *path = ctx->opts.wordlist_path;

    ctx->fp = fopen(path, "r");
    if (ctx->fp == NULL) {
        char message[512];
        snprintf(message, sizeof(message), "Failed to open wordlist: %s (errno=%d)", path, errno);
        logger_error(message);
        candidates_queue_close(ctx->queue);
        free(ctx);
        return NULL;
    }

    char line[512];
    for (;;) {
        if (*(ctx->threads_running) == 0) {
            break;
        }
        size_t count = candidates_queue_count(ctx->queue);
        if (count >= ctx->target_backlog) {
            struct timespec ts = { .tv_sec = 0, .tv_nsec = 250000000 };
            nanosleep(&ts, NULL);
            continue;
        }
        while (*(ctx->threads_running) != 0 && count < ctx->target_backlog) {
            if (fgets(line, sizeof(line), ctx->fp) == NULL) {
                candidates_queue_close(ctx->queue);
                fclose(ctx->fp);
                ctx->fp = NULL;
                free(ctx);
                return NULL;
            }
            trim_line(line);
            if (line[0] == '\0') {
                continue;
            }
            int r = candidates_queue_push(ctx->queue, line);
            if (r <= 0) {
                if (ctx->fp) {
                    fclose(ctx->fp);
                    ctx->fp = NULL;
                }
                free(ctx);
                return NULL;
            }
            count = candidates_queue_count(ctx->queue);
        }
        struct timespec ts = { .tv_sec = 0, .tv_nsec = 250000000 };
        nanosleep(&ts, NULL);
    }

    if (ctx->fp) {
        fclose(ctx->fp);
        ctx->fp = NULL;
    }
    candidates_queue_close(ctx->queue);
    free(ctx);
    return NULL;
}

int producer_start(CmdOptions opts, CandidatesQueue *queue, short *threads_running, size_t target_backlog, ProducerHandle *out) {
    if (queue == NULL || threads_running == NULL || out == NULL) {
        return -1;
    }
    ProducerContext *ctx = (ProducerContext *)calloc(1, sizeof(ProducerContext));
    if (ctx == NULL) {
        return -1;
    }
    ctx->opts = opts;
    ctx->queue = queue;
    ctx->threads_running = threads_running;
    ctx->target_backlog = target_backlog;
    ctx->fp = NULL;

    int rc = pthread_create(&out->thread, NULL, producer_thread, ctx);
    if (rc != 0) {
        free(ctx);
        return -1;
    }
    return 0;
}

int producer_join(ProducerHandle *handle) {
    if (handle == NULL) return -1;
    pthread_join(handle->thread, NULL);
    return 0;
}