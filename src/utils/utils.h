#ifndef UTILS_H
#define UTILS_H

#include <stdbool.h>

typedef struct CmdOptions {
    const char *wordlist_path;
    const char *target;
    bool debug;
} CmdOptions;

int parseArgs(int argc, char **argv, CmdOptions *out);

#endif // UTILS_H

