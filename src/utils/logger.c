#include "tinydocker.h"

static logger_config_t logger_config = {
    .min_level = LOG_INFO,
    .output = NULL,
    .use_color = true,
    .show_timestamp = true
};

/* ANSI color codes */
static const char *level_colors[] = {
    [LOG_DEBUG] = "\x1b[36m",  /* Cyan */
    [LOG_INFO]  = "\x1b[32m",  /* Green */
    [LOG_WARN]  = "\x1b[33m",  /* Yellow */
    [LOG_ERROR] = "\x1b[31m",  /* Red */
    [LOG_FATAL] = "\x1b[35m"   /* Magenta */
};

static const char *level_strings[] = {
    [LOG_DEBUG] = "DEBUG",
    [LOG_INFO]  = "INFO ",
    [LOG_WARN]  = "WARN ",
    [LOG_ERROR] = "ERROR",
    [LOG_FATAL] = "FATAL"
};

void logger_init(log_level_t level, FILE *output) {
    logger_config.min_level = level;
    logger_config.output = output ? output : stderr;
    logger_config.use_color = isatty(fileno(logger_config.output));
}

void logger_set_level(log_level_t level) {
    logger_config.min_level = level;
}

const char *logger_level_string(log_level_t level) {
    if (level >= LOG_DEBUG && level <= LOG_FATAL) {
        return level_strings[level];
    }
    return "UNKNOWN";
}

void logger_log(log_level_t level, const char *file, int line, const char *fmt, ...) {
    if (level < logger_config.min_level) {
        return;
    }

    if (!logger_config.output) {
        logger_config.output = stderr;
    }

    /* Timestamp */
    if (logger_config.show_timestamp) {
        time_t now = time(NULL);
        char timestamp[64];
        strftime(timestamp, sizeof(timestamp), "%Y-%m-%d %H:%M:%S", localtime(&now));
        fprintf(logger_config.output, "[%s] ", timestamp);
    }

    /* Level with color */
    if (logger_config.use_color) {
        fprintf(logger_config.output, "%s[%s]\x1b[0m ", 
                level_colors[level], level_strings[level]);
    } else {
        fprintf(logger_config.output, "[%s] ", level_strings[level]);
    }

    /* File and line in debug mode */
    #ifdef DEBUG
    fprintf(logger_config.output, "(%s:%d) ", file, line);
    #endif

    /* Message */
    va_list args;
    va_start(args, fmt);
    vfprintf(logger_config.output, fmt, args);
    va_end(args);

    fprintf(logger_config.output, "\n");
    fflush(logger_config.output);

    /* Exit on fatal */
    if (level == LOG_FATAL) {
        exit(EXIT_FAILURE);
    }
}

