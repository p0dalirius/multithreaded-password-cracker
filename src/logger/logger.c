#include <stdio.h>
#include <stdarg.h>
#include <time.h>
#include <pthread.h>

// Logger lock to ensure thread safety
static pthread_mutex_t logger_lock = PTHREAD_MUTEX_INITIALIZER;

void logger_lock_acquire() {
    pthread_mutex_lock(&logger_lock);
}

void logger_lock_release() {
    pthread_mutex_unlock(&logger_lock);
}

// ---- Timestamp formatting helpers ----

static void get_timestamp(char *buf, size_t buflen) {
    // Format: YYYY-MM-DD HHhMMmSSs
    time_t t = time(NULL);
    struct tm tm_struct;
#ifdef _WIN32
    localtime_s(&tm_struct, &t);
#else
    localtime_r(&t, &tm_struct);
#endif
    strftime(buf, buflen, "%Y-%m-%d %Hh%Mm%Ss", &tm_struct);
}

static void get_timestamp_milliseconds(char *buf, size_t buflen) {
    struct timespec ts;
    struct tm tm_struct;
    clock_gettime(CLOCK_REALTIME, &ts);
    time_t t = ts.tv_sec;
#ifdef _WIN32
    localtime_s(&tm_struct, &t);
#else
    localtime_r(&t, &tm_struct);
#endif
    int ms = ts.tv_nsec / 1000000;
    strftime(buf, buflen, "%Y-%m-%d %Hh%Mm%Ss", &tm_struct);
    int len = (int)strlen(buf);
    snprintf(buf+len, buflen-len, ".%03d", ms);
}

static void get_timestamp_microseconds(char *buf, size_t buflen) {
    struct timespec ts;
    struct tm tm_struct;
    clock_gettime(CLOCK_REALTIME, &ts);
    time_t t = ts.tv_sec;
#ifdef _WIN32
    localtime_s(&tm_struct, &t);
#else
    localtime_r(&t, &tm_struct);
#endif
    int micros = ts.tv_nsec / 1000;
    strftime(buf, buflen, "%Y-%m-%d %Hh%Mm%Ss", &tm_struct);
    int len = (int)strlen(buf);
    snprintf(buf+len, buflen-len, ".%06d", micros);
}

static void get_timestamp_nanoseconds(char *buf, size_t buflen) {
    struct timespec ts;
    struct tm tm_struct;
    clock_gettime(CLOCK_REALTIME, &ts);
    time_t t = ts.tv_sec;
#ifdef _WIN32
    localtime_s(&tm_struct, &t);
#else
    localtime_r(&t, &tm_struct);
#endif
    int nanos = ts.tv_nsec;
    strftime(buf, buflen, "%Y-%m-%d %Hh%Mm%Ss", &tm_struct);
    int len = (int)strlen(buf);
    snprintf(buf+len, buflen-len, ".%09d", nanos);
}

// ---- DatePrintf/DatePrintf* ----

void logger_date_printf(const char *format, ...) {
    char ts[64];
    get_timestamp(ts, sizeof(ts));

    logger_lock_acquire();
    printf("[%s] ", ts);
    va_list args;
    va_start(args, format);
    vprintf(format, args);
    va_end(args);
    logger_lock_release();
}

void logger_date_printf_milliseconds(const char *format, ...) {
    char ts[64];
    get_timestamp_milliseconds(ts, sizeof(ts));

    logger_lock_acquire();
    printf("[%s] ", ts);
    va_list args;
    va_start(args, format);
    vprintf(format, args);
    va_end(args);
    logger_lock_release();
}

void logger_date_printf_microseconds(const char *format, ...) {
    char ts[64];
    get_timestamp_microseconds(ts, sizeof(ts));

    logger_lock_acquire();
    printf("[%s] ", ts);
    va_list args;
    va_start(args, format);
    vprintf(format, args);
    va_end(args);
    logger_lock_release();
}

void logger_date_printf_nanoseconds(const char *format, ...) {
    char ts[64];
    get_timestamp_nanoseconds(ts, sizeof(ts));

    logger_lock_acquire();
    printf("[%s] ", ts);
    va_list args;
    va_start(args, format);
    vprintf(format, args);
    va_end(args);
    logger_lock_release();
}

// ---- Logger functions ----

// INFO
void logger_info(const char *message) {
    logger_date_printf("INFO: %s\n", message);
}
void logger_info_ms(const char *message) {
    logger_date_printf_milliseconds("INFO: %s\n", message);
}
void logger_info_us(const char *message) {
    logger_date_printf_microseconds("INFO: %s\n", message);
}
void logger_info_ns(const char *message) {
    logger_date_printf_nanoseconds("INFO: %s\n", message);
}

// WARN
void logger_warn(const char *message) {
    logger_date_printf("WARN: %s\n", message);
}
void logger_warn_ms(const char *message) {
    logger_date_printf_milliseconds("WARN: %s\n", message);
}
void logger_warn_us(const char *message) {
    logger_date_printf_microseconds("WARN: %s\n", message);
}
void logger_warn_ns(const char *message) {
    logger_date_printf_nanoseconds("WARN: %s\n", message);
}

// ERROR
void logger_error(const char *message) {
    logger_date_printf("ERROR: %s\n", message);
}
void logger_error_ms(const char *message) {
    logger_date_printf_milliseconds("ERROR: %s\n", message);
}
void logger_error_us(const char *message) {
    logger_date_printf_microseconds("ERROR: %s\n", message);
}
void logger_error_ns(const char *message) {
    logger_date_printf_nanoseconds("ERROR: %s\n", message);
}

// DEBUG
void logger_debug(const char *message) {
    logger_date_printf_milliseconds("DEBUG: %s\n", message);
}
void logger_debug_ms(const char *message) {
    logger_date_printf_milliseconds("DEBUG: %s\n", message);
}
void logger_debug_us(const char *message) {
    logger_date_printf_microseconds("DEBUG: %s\n", message);
}
void logger_debug_ns(const char *message) {
    logger_date_printf_nanoseconds("DEBUG: %s\n", message);
}

// PRINT
void logger_print(const char *message) {
    logger_date_printf("%s\n", message);
}
void logger_print_ms(const char *message) {
    logger_date_printf_milliseconds("%s\n", message);
}
void logger_print_us(const char *message) {
    logger_date_printf_microseconds("%s\n", message);
}
void logger_print_ns(const char *message) {
    logger_date_printf_nanoseconds("%s\n", message);
}
