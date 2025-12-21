#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "utils.h"

static void print_usage(const char *prog) {
    const char *base = prog;
    const char *slash = strrchr(prog, '/');
    if (slash) {
        base = slash + 1;
    }
    prog = base;
    fprintf(stderr,
            "Usage: %s -w <file> -t <string> [-d]\n"
            "       %s --wordist <file> --target <string> [--debug]\n",
            prog, prog);
}

int parseArgs(int argc, char **argv, CmdOptions *out) {
    if (out == NULL) return -1;
    out->wordlist_path = NULL;
    out->target = NULL;
    out->debug = false;

    for (int i = 1; i < argc; ++i) {
        const char *arg = argv[i];
        if ((strcmp(arg, "-w") == 0 || strcmp(arg, "--wordist") == 0)) {
            if (i + 1 >= argc) {
                fprintf(stderr, "Missing value for %s\n", arg);
                print_usage(argv[0]);
                return -1;
            }
            out->wordlist_path = argv[++i];
        } else if ((strcmp(arg, "-t") == 0 || strcmp(arg, "--target") == 0)) {
            if (i + 1 >= argc) {
                fprintf(stderr, "Missing value for %s\n", arg);
                print_usage(argv[0]);
                return -1;
            }
            out->target = argv[++i];
        } else if ((strcmp(arg, "-d") == 0 || strcmp(arg, "--debug") == 0)) {
            out->debug = true;
        } else if (strcmp(arg, "-h") == 0 || strcmp(arg, "--help") == 0) {
            print_usage(argv[0]);
            return 1;
        } else {
            fprintf(stderr, "Unknown argument: %s\n", arg);
            print_usage(argv[0]);
            return -1;
        }
    }

    if (out->wordlist_path == NULL || out->target == NULL) {
        fprintf(stderr, "Both -w/--wordist and -t/--target are required.\n");
        print_usage(argv[0]);
        return -1;
    }

    return 0;
}

