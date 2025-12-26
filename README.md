![](./.github/banner.png)

<p align="center">
    multithreaded-password-cracker, A high-performance multithreaded MD5 password cracker.
    <br>
    <a href="https://github.com/p0dalirius/multithreaded-password-cracker/actions/workflows/release.yaml" title="Build"><img alt="Build and Release" src="https://github.com/p0dalirius/multithreaded-password-cracker/actions/workflows/release.yaml/badge.svg"></a>
    <img alt="GitHub release (latest by date)" src="https://img.shields.io/github/v/release/p0dalirius/multithreaded-password-cracker">
    <a href="https://twitter.com/intent/follow?screen_name=podalirius_" title="Follow"><img src="https://img.shields.io/twitter/follow/podalirius_?label=Podalirius&style=social"></a>
    <a href="https://www.youtube.com/c/Podalirius_?sub_confirmation=1" title="Subscribe"><img alt="YouTube Channel Subscribers" src="https://img.shields.io/youtube/channel/subscribers/UCF_x5O7CSfr82AfNVTKOv_A?style=social"></a>
    <br>
</p>

## Features

- **Multithreaded Architecture**: Automatically detects CPU cores and spawns worker threads for maximum performance
- **Producer-Consumer Pattern**: Efficient queue-based system for distributing password candidates to worker threads
- **MD5 Hashing**: Uses OpenSSL for fast MD5 hash computation
- **Large Wordlist Support**: Handles large wordlists efficiently with async producer thread
- **Debug Mode**: Optional verbose logging for troubleshooting
- **Graceful Shutdown**: Handles SIGINT (Ctrl+C) signals cleanly

## Requirements

- GCC compiler
- OpenSSL development libraries (`libssl-dev` on Debian/Ubuntu, `openssl-devel` on RHEL/CentOS)
- POSIX-compatible system (Linux, macOS, etc.)

## Building

The Makefile automatically detects your CPU core count and configures the number of worker threads accordingly:

```bash
make
```

This will:
- Detect the number of CPU cores
- Configure the number of worker threads
- Compile the project
- Output the binary to `bin/multithreaded-password-cracker`

To clean build artifacts:

```bash
make clean
```

## Usage

```
Usage: multithreaded-password-cracker -w <file> -t <string> [-d]
       multithreaded-password-cracker --wordist <file> --target <string> [--debug]
```

### Arguments

- `-w, --wordist <file>`: Path to the wordlist file containing password candidates (one per line)
- `-t, --target <string>`: Target MD5 hash to crack (hexadecimal format)
- `-d, --debug`: Enable debug mode for verbose logging
- `-h, --help`: Display usage information

### Example

```bash
./bin/multithreaded-password-cracker -w ../rockyou.txt -t 'f806fc5a2a0d5ba2471600758452799c'
```

With debug mode:

```bash
./bin/multithreaded-password-cracker -w ../rockyou.txt -t 'f806fc5a2a0d5ba2471600758452799c' --debug
```

## How It Works

1. **Producer Thread**: Reads password candidates from the wordlist file and enqueues them into a shared queue
2. **Worker Threads**: Multiple threads (one per CPU core) dequeue candidates, compute MD5 hashes, and compare against the target
3. **Queue System**: Thread-safe queue manages the distribution of candidates to workers
4. **Termination**: The program stops when either:
   - A matching password is found
   - The wordlist is exhausted and the queue is empty

## Contributing

Pull requests are welcome. Feel free to open an issue if you want to add other features.

