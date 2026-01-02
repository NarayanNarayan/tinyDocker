#include "tinydocker.h"

int main(int argc, char **argv) {
    /* Initialize logger */
    logger_init(LOG_INFO, stderr);
    
    /* Check if running as root */
    if (getuid() != 0) {
        fprintf(stderr, "Error: TinyDocker must be run as root\n");
        return 1;
    }
    
    /* Show help if no arguments */
    if (argc < 2) {
        cmd_help(0, NULL);
        return 1;
    }
    
    /* Initialize subsystems */
    if (cgroup_init() < 0) {
        LOG_WARN("Cgroup initialization failed");
    }
    
    if (image_init() < 0) {
        LOG_ERROR("Failed to initialize image system");
        return 1;
    }
    
    if (volume_init() < 0) {
        LOG_ERROR("Failed to initialize volume system");
        return 1;
    }
    
    /* Create containers directory */
    if (mkdir_p(CONTAINERS_DIR, 0755) < 0 && errno != EEXIST) {
        LOG_ERROR("Failed to create containers directory");
        return 1;
    }
    
    /* Initialize bridge network */
    if (bridge_init_default() < 0) {
        LOG_WARN("Failed to initialize default bridge network");
    }
    
    if (iptables_init() < 0) {
        LOG_WARN("Failed to initialize iptables rules");
    }
    
    /* Parse command */
    parsed_command_t *cmd = parser_parse(argc, argv);
    if (!cmd) {
        cmd_help(0, NULL);
        return 1;
    }
    
    /* Execute command */
    int ret = commands_execute(cmd);
    
    /* Cleanup */
    parser_free(cmd);
    
    return ret;
}

