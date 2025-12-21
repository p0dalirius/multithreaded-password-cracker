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
#include <openssl/evp.h>
#include <openssl/des.h>

#include "producer/producer.h"
#include "candidates_queue/candidates_queue.h"
#include "utils/utils.h"

/*
    Producer: read candidate passwords from wordlist (one per line)
    @param opts: command line options
    @param queue: candidates queue
    @param threads_running: threads running flag
    @return: 0 if successful, -1 if error
*/
int producer(CmdOptions opts, CandidatesQueue *queue, short threads_running) {
    FILE *in = fopen(opts.wordlist_path, "r");
    if (in == NULL) {
        char message[255];
        sprintf(message, "Failed to open wordlist: %s", opts.wordlist_path);
        logger_error(message);
        return -1;
    }
    char line[512];
    while (threads_running && fgets(line, sizeof(line), in) != NULL) {
        size_t len = strlen(line);
        while (len > 0 && (line[len-1] == '\n' || line[len-1] == '\r')) {
            line[--len] = '\0';
        }
        if (len == 0) continue;
        int r = candidates_queue_push(queue, line);
        if (r <= 0) {
            break;
        }
    }
    fclose(in);
    candidates_queue_close(queue);
    return 0;
}