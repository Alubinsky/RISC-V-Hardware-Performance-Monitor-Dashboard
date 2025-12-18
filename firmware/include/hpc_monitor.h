/**
 * @file hpc_monitor.h
 * @brief Hardware Performance Counter monitoring interface
 */

#ifndef HPC_MONITOR_H
#define HPC_MONITOR_H

#include <stdint.h>
#include <stdbool.h>

/* Maximum number of HPCs to monitor */
#define MAX_HPC_COUNTERS 16

/* Sampling configuration */
#define DEFAULT_SAMPLE_RATE_MS 100

/* Monitor state */
typedef enum {
    MONITOR_STOPPED = 0,
    MONITOR_RUNNING = 1,
    MONITOR_PAUSED = 2
} monitor_state_t;

/* Performance counter data */
typedef struct {
    uint64_t cycles;
    uint64_t instructions;
    uint64_t l1_icache_misses;
    uint64_t l1_dcache_misses;
    uint64_t branches;
    uint64_t branch_misses;
    uint64_t loads;
    uint64_t stores;
    uint64_t load_stalls;
    uint64_t dcache_stalls;
    uint64_t multiplies;
    uint64_t divides;
    uint64_t tlb_misses;
    uint64_t exceptions;
    uint64_t interrupts;
    uint64_t pipeline_flushes;
    uint64_t timestamp_ms;
} perf_snapshot_t;

/* Monitoring context */
typedef struct {
    monitor_state_t state;
    uint32_t sample_rate_ms;
    uint32_t active_counters;
    perf_snapshot_t current;
    perf_snapshot_t previous;
    uint32_t sample_count;
} hpc_monitor_ctx_t;

/* Derived metrics */
typedef struct {
    float ipc;                    /* Instructions per cycle */
    float l1_icache_miss_rate;    /* I-cache miss rate (%) */
    float l1_dcache_miss_rate;    /* D-cache miss rate (%) */
    float branch_miss_rate;       /* Branch misprediction rate (%) */
    float load_stall_rate;        /* Load stall rate (%) */
    float dcache_stall_rate;      /* D-cache stall rate (%) */
    uint64_t cycles_delta;        /* Cycles since last sample */
    uint64_t instructions_delta;  /* Instructions since last sample */
} perf_metrics_t;

/* Function prototypes */
void hpc_monitor_init(hpc_monitor_ctx_t *ctx);
void hpc_monitor_start(hpc_monitor_ctx_t *ctx);
void hpc_monitor_stop(hpc_monitor_ctx_t *ctx);
void hpc_monitor_pause(hpc_monitor_ctx_t *ctx);
void hpc_monitor_resume(hpc_monitor_ctx_t *ctx);
void hpc_monitor_sample(hpc_monitor_ctx_t *ctx);
void hpc_monitor_reset(hpc_monitor_ctx_t *ctx);
void hpc_calculate_metrics(const hpc_monitor_ctx_t *ctx, perf_metrics_t *metrics);
void hpc_monitor_configure_events(hpc_monitor_ctx_t *ctx);

#endif /* HPC_MONITOR_H */
