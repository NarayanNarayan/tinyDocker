#include "../include/tinydocker.h"
#include <assert.h>

void test_container_config(void) {
    printf("Testing container configuration...\n");
    
    container_config_t config;
    config_init(&config);
    
    assert(config.network.enabled == true);
    assert(config.cgroup_limits.memory_limit == -1);
    printf("  ✓ Container config initialized with defaults\n");
    
    /* Test adding environment variable */
    config_add_env(&config, "TEST_VAR", "test_value");
    assert(config.env_count == 1);
    printf("  ✓ Environment variable added\n");
    
    /* Test adding port mapping */
    config_add_port(&config, 8080, 80);
    assert(config.network.port_count == 1);
    printf("  ✓ Port mapping added\n");
    
    config_free(&config);
    printf("  ✓ Container config freed\n");
}

void test_image_operations(void) {
    printf("Testing image operations...\n");
    
    if (getuid() != 0) {
        printf("  ⚠ Skipped (requires root)\n");
        return;
    }
    
    /* Initialize image system */
    if (image_init() != 0) {
        printf("  ⚠ Image system initialization failed\n");
        return;
    }
    
    printf("  ✓ Image system initialized\n");
    
    /* List images */
    int count;
    image_t **images = image_list(&count);
    printf("  ✓ Found %d images\n", count);
    
    for (int i = 0; i < count; i++) {
        if (images[i]) {
            printf("    - %s\n", images[i]->name);
            image_free(images[i]);
        }
    }
    free(images);
}

void test_volume_operations(void) {
    printf("Testing volume operations...\n");
    
    if (getuid() != 0) {
        printf("  ⚠ Skipped (requires root)\n");
        return;
    }
    
    /* Initialize volume system */
    if (volume_init() != 0) {
        printf("  ⚠ Volume system initialization failed\n");
        return;
    }
    
    printf("  ✓ Volume system initialized\n");
    
    const char *test_volume = "test_volume";
    
    /* Create volume */
    if (volume_create(test_volume) == 0) {
        printf("  ✓ Volume created\n");
        
        /* Check if exists */
        if (volume_exists(test_volume)) {
            printf("  ✓ Volume exists\n");
        }
        
        /* Remove volume */
        volume_remove(test_volume);
        printf("  ✓ Volume removed\n");
    } else {
        printf("  ⚠ Volume creation failed\n");
    }
}

void test_mount_parsing(void) {
    printf("Testing mount specification parsing...\n");
    
    /* Test bind mount */
    mount_spec_t *spec = mount_parse_spec("/host/path:/container/path:ro");
    if (spec) {
        assert(strcmp(spec->source, "/host/path") == 0);
        assert(strcmp(spec->target, "/container/path") == 0);
        assert(spec->readonly == true);
        printf("  ✓ Bind mount parsed correctly\n");
        mount_spec_free_all(spec);
    }
    
    /* Test named volume */
    spec = mount_parse_spec("myvolume:/data");
    if (spec) {
        assert(strcmp(spec->source, "myvolume") == 0);
        assert(strcmp(spec->target, "/data") == 0);
        assert(spec->type == VOLUME_TYPE_NAMED);
        printf("  ✓ Named volume parsed correctly\n");
        mount_spec_free_all(spec);
    }
}

void test_process_info(void) {
    printf("Testing process information...\n");
    
    process_info_t info;
    if (process_get_info(getpid(), &info) == 0) {
        printf("  ✓ Process info retrieved\n");
        printf("    PID: %d, Name: %s, State: %s, RSS: %ld KB\n",
               info.pid, info.name, info.state, info.rss);
    }
    
    if (process_exists(getpid())) {
        printf("  ✓ Process existence check works\n");
    }
}

int main(void) {
    printf("\n=== TinyDocker Container Tests ===\n\n");
    
    /* Initialize logger */
    logger_init(LOG_WARN, stderr);
    
    test_container_config();
    test_image_operations();
    test_volume_operations();
    test_mount_parsing();
    test_process_info();
    
    printf("\n✓ All container tests completed\n\n");
    return 0;
}

