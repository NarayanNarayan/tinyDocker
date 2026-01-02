#ifndef PARSER_H
#define PARSER_H

/* Command types */
typedef enum {
    CMD_RUN,
    CMD_PS,
    CMD_STOP,
    CMD_RM,
    CMD_IMAGES,
    CMD_PULL,
    CMD_EXEC,
    CMD_LOGS,
    CMD_VERSION,
    CMD_HELP,
    CMD_UNKNOWN
} command_type_t;

/* Parsed command structure */
typedef struct {
    command_type_t type;
    int argc;
    char **argv;
} parsed_command_t;

/* Parse command line arguments */
parsed_command_t *parser_parse(int argc, char **argv);

/* Free parsed command */
void parser_free(parsed_command_t *cmd);

/* Get command name */
const char *parser_get_command_name(command_type_t type);

#endif /* PARSER_H */

