# Multithreaded Password Cracker

A POSIX C command-line program that searches a wordlist for the candidate matching one raw MD5 digest. It uses a bounded producer-consumer queue and parallel OpenSSL hashing workers.

## Features

- Uses one worker per online CPU by default
- Accepts an explicit worker count for predictable resource usage
- Streams wordlists through a bounded queue
- Handles empty and arbitrary-length candidate lines
- Accepts uppercase or lowercase MD5 digests
- Stops cleanly after a match, exhausted wordlist, input failure, or `Ctrl+C`

## Requirements

- A POSIX-compatible operating system such as Linux or macOS
- A C compiler and `make`
- OpenSSL development headers and `libcrypto`

On Debian and Ubuntu, install `build-essential libssl-dev`. On Fedora, install `gcc make openssl-devel`. On macOS with Homebrew, install `openssl` and add its compiler and linker paths when needed.

## Build

```bash
make
```

The binary is written to `bin/multithreaded-password-cracker`. Compiler settings can be supplied through the standard `CC`, `CFLAGS`, `CPPFLAGS`, `LDFLAGS`, and `LDLIBS` variables. For example, a Homebrew OpenSSL installation may require this command.

```bash
make CPPFLAGS="-I$(brew --prefix openssl)/include" LDFLAGS="-L$(brew --prefix openssl)/lib"
```

Remove generated files with `make clean`.

## Usage

```text
multithreaded-password-cracker -w <file> -t <md5> [-j <count>] [-d]
multithreaded-password-cracker --wordlist <file> --target <md5> [--threads <count>] [--debug]
```

Options include the following.

- `-w`, `--wordlist` supplies a text file with one candidate per line
- `-t`, `--target` supplies exactly 32 hexadecimal characters representing a raw MD5 digest
- `-j`, `--threads` sets the number of workers from 1 through 4096
- `-d`, `--debug` enables diagnostic output
- `-h`, `--help` prints usage

The worker count defaults to the number of online CPUs. Both LF and CRLF line endings are stripped. Every other character is part of the candidate.

## Example

Given a wordlist containing these lines

```text
alpha
password
omega
```

run

```bash
./bin/multithreaded-password-cracker \
  --wordlist wordlist.txt \
  --target 5f4dcc3b5aa765d61d8327deb882cf99
```

## Exit status

- `0` when a matching candidate is found, or help is displayed
- `1` for invalid arguments, input errors, thread failures, or hashing errors
- `2` when the wordlist is exhausted without a match
- `130` when interrupted with `Ctrl+C`

## Implementation

The producer reads candidates with `getline()` and pushes copies into a fixed-capacity queue. Workers pop candidates, calculate raw MD5 with OpenSSL EVP, and compare the binary digest. Closing the queue wakes blocked producers and workers during every termination path.

## License

Released under the [MIT License](LICENSE).
