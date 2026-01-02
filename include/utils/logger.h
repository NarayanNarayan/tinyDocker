#ifndef LOGGER_H
#define LOGGER_H

#include <stdio.h>
#include <stdarg.h>
#include <time.h>

/* Log levels */
typedef enum {
    LOG_DEBUG,
    LOG_INFO,
    LOG_WARN,
    LOG_ERROR,
    LOG_FATAL
} log_level_t;

/* Logger configuration */
typedef struct {
    log_level_t min_level;
    FILE *output;
    bool use_color;
    bool show_timestamp;
} logger_config_t;

/* Function declarations */
void logger_init(log_level_t level, FILE *output);
void logger_set_level(log_level_t level);
void logger_log(log_level_t level, const char *file, int line, const char *fmt, ...);
const char *logger_level_string(log_level_t level);

/* Convenience macros */
#define LOG_DEBUG(...) logger_log(LOG_DEBUG, __FILE__, __LINE__, __VA_ARGS__)
#define LOG_INFO(...)  logger_log(LOG_INFO,  __FILE__, __LINE__, __VA_ARGS__)
#define LOG_WARN(...)  logger_log(LOG_WARN,  __FILE__, __LINE__, __VA_ARGS__)
#define LOG_ERROR(...) logger_log(LOG_ERROR, __FILE__, __LINE__, __VA_ARGS__)
#define LOG_FATAL(...) logger_log(LOG_FATAL, __FILE__, __LINE__, __VA_ARGS__)

#endif /* LOGGER_H */

