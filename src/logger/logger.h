#ifndef LOGGER_H
#define LOGGER_H

void logger_lock_acquire(void);
void logger_lock_release(void);
void logger_date_printf(const char *format, ...);
void logger_date_printf_milliseconds(const char *format, ...);
void logger_date_printf_microseconds(const char *format, ...);
void logger_date_printf_nanoseconds(const char *format, ...);

void logger_info(const char *message);
void logger_info_ms(const char *message);
void logger_info_us(const char *message);
void logger_info_ns(const char *message);
void logger_warn(const char *message);
void logger_warn_ms(const char *message);
void logger_warn_us(const char *message);
void logger_warn_ns(const char *message);
void logger_error(const char *message);
void logger_error_ms(const char *message);
void logger_error_us(const char *message);
void logger_error_ns(const char *message);
void logger_debug(const char *message);
void logger_debug_ms(const char *message);
void logger_debug_us(const char *message);
void logger_debug_ns(const char *message);
void logger_print(const char *message);
void logger_print_ms(const char *message);
void logger_print_us(const char *message);
void logger_print_ns(const char *message);

#endif // LOGGER_H
