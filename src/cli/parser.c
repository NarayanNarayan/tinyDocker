#include "tinydocker.h"

static const struct {
    const char *name;
    command_type_t type;
} command_table[] = {
    {"run", CMD_RUN},
    {"ps", CMD_PS},
    {"stop", CMD_STOP},
    {"rm", CMD_RM},
    {"images", CMD_IMAGES},
    {"pull", CMD_PULL},
    {"exec", CMD_EXEC},
    {"logs", CMD_LOGS},
    {"version", CMD_VERSION},
    {"help", CMD_HELP},
    {NULL, CMD_UNKNOWN}
};

parsed_command_t *parser_parse(int argc, char **argv) {
    if (argc < 2) {
        return NULL;
    }
    
    parsed_command_t *cmd = calloc(1, sizeof(parsed_command_t));
    if (!cmd) {
        return NULL;
    }
    
    /* Find command type */
    cmd->type = CMD_UNKNOWN;
    for (int i = 0; command_table[i].name != NULL; i++) {
        if (strcmp(argv[1], command_table[i].name) == 0) {
            cmd->type = command_table[i].type;
            break;
        }
    }
    
    /* Copy remaining arguments */
    cmd->argc = argc - 2;
    if (cmd->argc > 0) {
        cmd->argv = calloc(cmd->argc + 1, sizeof(char *));
        for (int i = 0; i < cmd->argc; i++) {
            cmd->argv[i] = strdup(argv[i + 2]);
        }
        cmd->argv[cmd->argc] = NULL;
    }
    
    return cmd;
}

void parser_free(parsed_command_t *cmd) {
    if (cmd) {
        if (cmd->argv) {
            for (int i = 0; i < cmd->argc; i++) {
                free(cmd->argv[i]);
            }
            free(cmd->argv);
        }
        free(cmd);
    }
}

const char *parser_get_command_name(command_type_t type) {
    for (int i = 0; command_table[i].name != NULL; i++) {
        if (command_table[i].type == type) {
            return command_table[i].name;
        }
    }
    return "unknown";
}

