#include "../include/tinydocker.h"
#include <assert.h>

/* Test PID namespace */
void test_pid_namespace(void) {
    printf("Testing PID namespace...\n");
    
    ns_config_t config;
    ns_config_init(&config);
    
    assert(config.use_pid_ns == true);
    printf("  ✓ PID namespace configuration initialized\n");
    
    int flags = ns_get_clone_flags(&config);
    assert(flags & CLONE_NEWPID);
    printf("  ✓ PID namespace flag set correctly\n");
}

/* Test mount namespace */
void test_mount_namespace(void) {
    printf("Testing Mount namespace...\n");
    
    ns_config_t config;
    ns_config_init(&config);
    
    assert(config.use_mount_ns == true);
    printf("  ✓ Mount namespace configuration initialized\n");
    
    int flags = ns_get_clone_flags(&config);
    assert(flags & CLONE_NEWNS);
    printf("  ✓ Mount namespace flag set correctly\n");
}

/* Test network namespace */
void test_net_namespace(void) {
    printf("Testing Network namespace...\n");
    
    ns_config_t config;
    ns_config_init(&config);
    
    assert(config.use_net_ns == true);
    printf("  ✓ Network namespace configuration initialized\n");
    
    /* Test loopback setup */
    if (getuid() == 0) {
        int ret = net_ns_setup_loopback();
        if (ret == 0) {
            printf("  ✓ Loopback interface configured\n");
        } else {
            printf("  ⚠ Loopback interface configuration skipped (not in net namespace)\n");
        }
    }
}

/* Test UTS namespace */
void test_uts_namespace(void) {
    printf("Testing UTS namespace...\n");
    
    const char *test_hostname = "test-container";
    
    if (getuid() == 0) {
        /* This would actually change the hostname in current namespace
         * In a real test, we'd fork with CLONE_NEWUTS first */
        printf("  ⚠ UTS namespace test skipped (would change system hostname)\n");
    } else {
        printf("  ⚠ UTS namespace test skipped (requires root)\n");
    }
    
    char hostname[256];
    if (uts_get_hostname(hostname, sizeof(hostname)) == 0) {
        printf("  ✓ Current hostname: %s\n", hostname);
    }
}

/* Test IPC namespace */
void test_ipc_namespace(void) {
    printf("Testing IPC namespace...\n");
    
    ns_config_t config;
    ns_config_init(&config);
    
    assert(config.use_ipc_ns == true);
    printf("  ✓ IPC namespace configuration initialized\n");
    
    int flags = ns_get_clone_flags(&config);
    assert(flags & CLONE_NEWIPC);
    printf("  ✓ IPC namespace flag set correctly\n");
}

/* Test user namespace */
void test_user_namespace(void) {
    printf("Testing User namespace...\n");
    
    if (user_ns_supported()) {
        printf("  ✓ User namespaces supported\n");
    } else {
        printf("  ⚠ User namespaces not supported on this system\n");
    }
}

int main(void) {
    printf("\n=== TinyDocker Namespace Tests ===\n\n");
    
    /* Initialize logger */
    logger_init(LOG_WARN, stderr);
    
    test_pid_namespace();
    test_mount_namespace();
    test_net_namespace();
    test_uts_namespace();
    test_ipc_namespace();
    test_user_namespace();
    
    printf("\n✓ All namespace tests completed\n\n");
    return 0;
}

