/**
 * Example benchmark application for RISC-V HPC Monitor
 *
 * This example demonstrates different workload patterns and their
 * impact on performance counters.
 */

#include <stdint.h>
#include "hpc_monitor.h"

/* Example workload functions */

/**
 * CPU-bound workload with good cache locality
 * Expected metrics:
 * - High IPC (1.5+)
 * - Low cache miss rates
 * - Low stalls
 */
void workload_compute_intensive(void) {
    volatile uint64_t result = 0;

    for (int i = 0; i < 10000; i++) {
        result += i * i;
        result = result ^ (result >> 3);
    }
}

/**
 * Memory-bound workload with poor cache locality
 * Expected metrics:
 * - Low IPC (0.5-0.8)
 * - High D-cache miss rate
 * - High cache stalls
 */
#define ARRAY_SIZE (1024 * 1024)  // 1MB > L1 cache
uint8_t large_array[ARRAY_SIZE];

void workload_memory_bound(void) {
    // Random access pattern (cache-unfriendly)
    uint32_t index = 0;

    for (int i = 0; i < 10000; i++) {
        index = (index * 1103515245 + 12345) % ARRAY_SIZE;
        large_array[index] = i & 0xFF;

        // Dependent load (causes stalls)
        uint32_t next = large_array[index];
        large_array[next % ARRAY_SIZE] = next;
    }
}

/**
 * Branch-heavy workload
 * Expected metrics:
 * - High branch miss rate
 * - Pipeline flushes
 * - Moderate IPC
 */
void workload_branch_intensive(void) {
    volatile int sum = 0;

    for (int i = 0; i < 10000; i++) {
        // Unpredictable branches
        if ((i * 1103515245) & 0x100) {
            sum += i;
        } else if ((i * 12345) & 0x200) {
            sum -= i;
        } else {
            sum ^= i;
        }
    }
}

/**
 * I-cache intensive workload
 * Expected metrics:
 * - High I-cache miss rate
 * - Instruction fetch stalls
 */
void workload_code_size_large(void) {
    volatile int result = 0;

    // Large switch statement (lots of code)
    for (int i = 0; i < 1000; i++) {
        switch (i % 100) {
            case 0: result += 1; break;
            case 1: result += 2; break;
            case 2: result += 3; break;
            case 3: result += 4; break;
            case 4: result += 5; break;
            // ... many more cases would be here
            case 95: result += 96; break;
            case 96: result += 97; break;
            case 97: result += 98; break;
            case 98: result += 99; break;
            case 99: result += 100; break;
            default: result += 0; break;
        }
    }
}

/**
 * Mixed workload (realistic application)
 * Expected metrics:
 * - Moderate IPC (1.0-1.3)
 * - Mixed cache behavior
 * - Balanced stalls
 */
void workload_realistic(void) {
    workload_compute_intensive();
    workload_memory_bound();
    workload_branch_intensive();
}

/**
 * Main benchmark loop
 */
int main(void) {
    hpc_monitor_ctx_t monitor;

    // Initialize monitor
    hpc_monitor_init(&monitor);
    hpc_monitor_start(&monitor);

    // Run different workloads in sequence
    while (1) {
        // Compute intensive
        for (int i = 0; i < 10; i++) {
            workload_compute_intensive();
        }

        // Memory bound
        for (int i = 0; i < 5; i++) {
            workload_memory_bound();
        }

        // Branch heavy
        for (int i = 0; i < 10; i++) {
            workload_branch_intensive();
        }

        // Realistic mixed
        for (int i = 0; i < 5; i++) {
            workload_realistic();
        }

        // Idle period
        for (volatile int i = 0; i < 100000; i++);
    }

    return 0;
}

/**
 * Expected visualization:
 *
 * You should see distinct patterns in the performance monitor:
 *
 * 1. Compute Intensive Phase:
 *    - IPC spikes to 1.5+
 *    - Cache miss rates drop
 *    - Low stall rates
 *    - Smooth instruction throughput
 *
 * 2. Memory Bound Phase:
 *    - IPC drops to 0.5-0.8
 *    - D-cache miss rate increases
 *    - High cache stall rate (20-40%)
 *    - Irregular memory operation patterns
 *
 * 3. Branch Intensive Phase:
 *    - Branch miss rate spikes (10-20%)
 *    - Pipeline flushes increase
 *    - Moderate IPC (0.8-1.2)
 *    - Visible in flame graph as "branch prediction" bottleneck
 *
 * 4. Realistic Mixed Phase:
 *    - Balanced metrics
 *    - Multiple bottleneck categories visible
 *    - More representative of real applications
 *
 * 5. Idle Phase:
 *    - All metrics drop to near zero
 *    - Baseline for comparison
 */
