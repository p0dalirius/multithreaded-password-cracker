#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "utils.h"

#define MAX_WORKER_COUNT 4096

static void print_usage(FILE *stream, const char *program) {
  const char *base = strrchr(program, '/');
  if (base != NULL) {
    program = base + 1;
  }
  fprintf(stream,
          "Usage: %s -w <file> -t <md5> [-j <count>] [-d]\n"
          "       %s --wordlist <file> --target <md5> [--threads <count>] "
          "[--debug]\n",
          program, program);
}

static int parse_thread_count(const char *text, size_t *result) {
  char *end = NULL;
  errno = 0;
  unsigned long value = strtoul(text, &end, 10);
  if (errno != 0 || text[0] == '\0' || *end != '\0' || value == 0 ||
      value > MAX_WORKER_COUNT) {
    return -1;
  }
  *result = (size_t)value;
  return 0;
}

static int hex_nibble(char character) {
  unsigned char value = (unsigned char)character;
  if (value >= '0' && value <= '9') {
    return value - '0';
  }
  value = (unsigned char)tolower(value);
  if (value >= 'a' && value <= 'f') {
    return value - 'a' + 10;
  }
  return -1;
}

static int parse_md5(const char *text, unsigned char digest[MD5_DIGEST_SIZE]) {
  if (strlen(text) != MD5_HEX_SIZE) {
    return -1;
  }
  for (size_t i = 0; i < MD5_DIGEST_SIZE; ++i) {
    int high = hex_nibble(text[i * 2]);
    int low = hex_nibble(text[i * 2 + 1]);
    if (high < 0 || low < 0) {
      return -1;
    }
    digest[i] = (unsigned char)((high << 4) | low);
  }
  return 0;
}

int parse_args(int argc, char **argv, CmdOptions *out) {
  if (out == NULL) {
    return -1;
  }
  out->wordlist_path = NULL;
  out->worker_count = 0;
  out->debug = false;
  const char *target = NULL;

  for (int i = 1; i < argc; ++i) {
    const char *arg = argv[i];
    if (strcmp(arg, "-w") == 0 || strcmp(arg, "--wordlist") == 0 ||
        strcmp(arg, "--wordist") == 0) {
      if (++i >= argc) {
        fprintf(stderr, "Missing value for %s.\n", arg);
        print_usage(stderr, argv[0]);
        return -1;
      }
      out->wordlist_path = argv[i];
    } else if (strcmp(arg, "-t") == 0 || strcmp(arg, "--target") == 0) {
      if (++i >= argc) {
        fprintf(stderr, "Missing value for %s.\n", arg);
        print_usage(stderr, argv[0]);
        return -1;
      }
      target = argv[i];
    } else if (strcmp(arg, "-j") == 0 || strcmp(arg, "--threads") == 0) {
      if (++i >= argc || parse_thread_count(argv[i], &out->worker_count) != 0) {
        fprintf(stderr, "Worker count must be between 1 and %d.\n",
                MAX_WORKER_COUNT);
        print_usage(stderr, argv[0]);
        return -1;
      }
    } else if (strcmp(arg, "-d") == 0 || strcmp(arg, "--debug") == 0) {
      out->debug = true;
    } else if (strcmp(arg, "-h") == 0 || strcmp(arg, "--help") == 0) {
      print_usage(stdout, argv[0]);
      return 1;
    } else {
      fprintf(stderr, "Unknown argument: %s\n", arg);
      print_usage(stderr, argv[0]);
      return -1;
    }
  }

  if (out->wordlist_path == NULL || target == NULL) {
    fprintf(stderr, "Both --wordlist and --target are required.\n");
    print_usage(stderr, argv[0]);
    return -1;
  }
  if (parse_md5(target, out->target_md5) != 0) {
    fprintf(stderr, "Target must be exactly 32 hexadecimal characters.\n");
    return -1;
  }
  return 0;
}
