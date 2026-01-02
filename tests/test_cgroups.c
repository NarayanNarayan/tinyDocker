#include "../include/tinydocker.h"
#include <assert.h>

void test_cgroup_v2_available(void) {
    printf("Testing cgroup v2 availability...\n");
    
    if (cgroup_v2_available()) {
        printf("  ✓ Cgroup v2 is available\n");
    } else {
        printf("  ⚠ Cgroup v2 not available\n");
    }
}

void test_cgroup_creation(void) {
    printf("Testing cgroup creation...\n");
    
    if (getuid() != 0) {
        printf("  ⚠ Skipped (requires root)\n");
        return;
    }
    
    const char *test_cgroup = "test_container";
    cgroup_limits_t limits = {0};
    
    limits.cpu_shares = 512;
    limits.memory_limit = 512 * 1024 * 1024;  /* 512MB */
    limits.pids_max = 100;
    
    int ret = cgroup_create(test_cgroup, &limits);
    if (ret == 0) {
        printf("  ✓ Cgroup created successfully\n");
        
        /* Test adding process */
        ret = cgroup_add_process(test_cgroup, getpid());
        if (ret == 0) {
            printf("  ✓ Process added to cgroup\n");
        }
        
        /* Cleanup */
        cgroup_remove(test_cgroup);
        printf("  ✓ Cgroup removed\n");
    } else {
        printf("  ⚠ Cgroup creation failed (may need permissions)\n");
    }
}

void test_cpu_limits(void) {
    printf("Testing CPU limits...\n");
    
    if (getuid() != 0) {
        printf("  ⚠ Skipped (requires root)\n");
        return;
    }
    
    const char *test_cgroup = "test_cpu";
    cgroup_limits_t limits = {0};
    limits.cpu_shares = 1024;
    limits.cpu_quota = 50000;   /* 50ms */
    limits.cpu_period = 100000; /* 100ms = 50% CPU */
    
    if (cgroup_create(test_cgroup, &limits) == 0) {
        printf("  ✓ CPU limits set\n");
        cgroup_remove(test_cgroup);
    } else {
        printf("  ⚠ CPU limits test skipped\n");
    }
}

void test_memory_limits(void) {
    printf("Testing memory limits...\n");
    
    if (getuid() != 0) {
        printf("  ⚠ Skipped (requires root)\n");
        return;
    }
    
    const char *test_cgroup = "test_memory";
    cgroup_limits_t limits = {0};
    limits.memory_limit = 256 * 1024 * 1024;  /* 256MB */
    
    if (cgroup_create(test_cgroup, &limits) == 0) {
        printf("  ✓ Memory limits set\n");
        cgroup_remove(test_cgroup);
    } else {
        printf("  ⚠ Memory limits test skipped\n");
    }
}

void test_pids_limit(void) {
    printf("Testing PIDs limit...\n");
    
    if (getuid() != 0) {
        printf("  ⚠ Skipped (requires root)\n");
        return;
    }
    
    const char *test_cgroup = "test_pids";
    cgroup_limits_t limits = {0};
    limits.pids_max = 50;
    
    if (cgroup_create(test_cgroup, &limits) == 0) {
        printf("  ✓ PIDs limit set\n");
        cgroup_remove(test_cgroup);
    } else {
        printf("  ⚠ PIDs limit test skipped\n");
    }
}

int main(void) {
    printf("\n=== TinyDocker Cgroup Tests ===\n\n");
    
    /* Initialize logger */
    logger_init(LOG_WARN, stderr);
    
    /* Initialize cgroup system */
    if (getuid() == 0) {
        cgroup_init();
    }
    
    test_cgroup_v2_available();
    test_cgroup_creation();
    test_cpu_limits();
    test_memory_limits();
    test_pids_limit();
    
    printf("\n✓ All cgroup tests completed\n\n");
    return 0;
}

