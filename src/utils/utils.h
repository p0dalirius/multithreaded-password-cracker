#ifndef UTILS_H
#define UTILS_H

#include <stdbool.h>
#include <stddef.h>

#define MD5_DIGEST_SIZE 16
#define MD5_HEX_SIZE 32

typedef struct CmdOptions {
  const char *wordlist_path;
  unsigned char target_md5[MD5_DIGEST_SIZE];
  size_t worker_count;
  bool debug;
} CmdOptions;

int parse_args(int argc, char **argv, CmdOptions *out);

#endif
