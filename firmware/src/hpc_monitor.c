/**
 * @file hpc_monitor.c
 * @brief Hardware Performance Counter monitoring implementation
 */

#include "hpc_monitor.h"
#include "riscv_csr.h"
#include <string.h>

/* Static helper to get elapsed time (platform specific - implement based on timer) */
static uint64_t get_timestamp_ms(void) {
    /* This should be implemented based on platform-specific timer */
    /* For now, we use cycle counter / estimated frequency */
    static const uint64_t CPU_FREQ_MHZ = 1000; /* Adjust for actual CPU frequency */
    return read_cycle_counter() / (CPU_FREQ_MHZ * 1000);
}

/**
 * @brief Initialize the HPC monitor
 * @param ctx Monitor context
 */
void hpc_monitor_init(hpc_monitor_ctx_t *ctx) {
    memset(ctx, 0, sizeof(hpc_monitor_ctx_t));
    ctx->state = MONITOR_STOPPED;
    ctx->sample_rate_ms = DEFAULT_SAMPLE_RATE_MS;
    ctx->active_counters = 0;
}

/**
 * @brief Configure HPC events
 * @param ctx Monitor context
 */
void hpc_monitor_configure_events(hpc_monitor_ctx_t *ctx) {
    /* Configure event selectors for each counter */
    configure_hpm_event(3, EVENT_L1_ICACHE_MISS);
    configure_hpm_event(4, EVENT_L1_DCACHE_MISS);
    configure_hpm_event(5, EVENT_BRANCH_INST);
    configure_hpm_event(6, EVENT_BRANCH_MISPREDICTED);
    configure_hpm_event(7, EVENT_LOAD_INST);
    configure_hpm_event(8, EVENT_STORE_INST);
    configure_hpm_event(9, EVENT_LOAD_USE_STALL);
    configure_hpm_event(10, EVENT_DCACHE_MISS_STALL);
    configure_hpm_event(11, EVENT_MULTIPLY_INST);
    configure_hpm_event(12, EVENT_DIVIDE_INST);
    configure_hpm_event(13, EVENT_TLB_MISS);
    configure_hpm_event(14, EVENT_EXCEPTION_TAKEN);
    configure_hpm_event(15, EVENT_INTERRUPT_TAKEN);
    configure_hpm_event(16, EVENT_PIPELINE_FLUSH);

    ctx->active_counters = 14; /* 14 event counters configured */
}

/**
 * @brief Start monitoring
 * @param ctx Monitor context
 */
void hpc_monitor_start(hpc_monitor_ctx_t *ctx) {
    if (ctx->state == MONITOR_STOPPED) {
        /* Configure events */
        hpc_monitor_configure_events(ctx);

        /* Reset all counters */
        for (uint32_t i = 3; i <= 16; i++) {
            reset_hpm_counter(i);
        }

        /* Enable counters */
        enable_all_counters();

        /* Take initial snapshot */
        hpc_monitor_sample(ctx);
        ctx->previous = ctx->current;

        ctx->state = MONITOR_RUNNING;
        ctx->sample_count = 0;
    }
}

/**
 * @brief Stop monitoring
 * @param ctx Monitor context
 */
void hpc_monitor_stop(hpc_monitor_ctx_t *ctx) {
    ctx->state = MONITOR_STOPPED;
    disable_all_counters();
}

/**
 * @brief Pause monitoring
 * @param ctx Monitor context
 */
void hpc_monitor_pause(hpc_monitor_ctx_t *ctx) {
    if (ctx->state == MONITOR_RUNNING) {
        ctx->state = MONITOR_PAUSED;
    }
}

/**
 * @brief Resume monitoring
 * @param ctx Monitor context
 */
void hpc_monitor_resume(hpc_monitor_ctx_t *ctx) {
    if (ctx->state == MONITOR_PAUSED) {
        ctx->state = MONITOR_RUNNING;
    }
}

/**
 * @brief Take a performance snapshot
 * @param ctx Monitor context
 */
void hpc_monitor_sample(hpc_monitor_ctx_t *ctx) {
    /* Save previous snapshot */
    ctx->previous = ctx->current;

    /* Read all counters atomically (as much as possible) */
    ctx->current.timestamp_ms = get_timestamp_ms();
    ctx->current.cycles = read_cycle_counter();
    ctx->current.instructions = read_instret_counter();
    ctx->current.l1_icache_misses = read_hpm_counter(3);
    ctx->current.l1_dcache_misses = read_hpm_counter(4);
    ctx->current.branches = read_hpm_counter(5);
    ctx->current.branch_misses = read_hpm_counter(6);
    ctx->current.loads = read_hpm_counter(7);
    ctx->current.stores = read_hpm_counter(8);
    ctx->current.load_stalls = read_hpm_counter(9);
    ctx->current.dcache_stalls = read_hpm_counter(10);
    ctx->current.multiplies = read_hpm_counter(11);
    ctx->current.divides = read_hpm_counter(12);
    ctx->current.tlb_misses = read_hpm_counter(13);
    ctx->current.exceptions = read_hpm_counter(14);
    ctx->current.interrupts = read_hpm_counter(15);
    ctx->current.pipeline_flushes = read_hpm_counter(16);

    ctx->sample_count++;
}

/**
 * @brief Reset monitoring counters
 * @param ctx Monitor context
 */
void hpc_monitor_reset(hpc_monitor_ctx_t *ctx) {
    for (uint32_t i = 3; i <= 16; i++) {
        reset_hpm_counter(i);
    }

    memset(&ctx->current, 0, sizeof(perf_snapshot_t));
    memset(&ctx->previous, 0, sizeof(perf_snapshot_t));
    ctx->sample_count = 0;
}

/**
 * @brief Calculate derived performance metrics
 * @param ctx Monitor context
 * @param metrics Output metrics structure
 */
void hpc_calculate_metrics(const hpc_monitor_ctx_t *ctx, perf_metrics_t *metrics) {
    /* Calculate deltas */
    metrics->cycles_delta = ctx->current.cycles - ctx->previous.cycles;
    metrics->instructions_delta = ctx->current.instructions - ctx->previous.instructions;

    /* Instructions per cycle */
    if (metrics->cycles_delta > 0) {
        metrics->ipc = (float)metrics->instructions_delta / (float)metrics->cycles_delta;
    } else {
        metrics->ipc = 0.0f;
    }

    /* I-cache miss rate */
    uint64_t icache_accesses = metrics->instructions_delta;
    uint64_t icache_misses = ctx->current.l1_icache_misses - ctx->previous.l1_icache_misses;
    if (icache_accesses > 0) {
        metrics->l1_icache_miss_rate = (float)icache_misses / (float)icache_accesses * 100.0f;
    } else {
        metrics->l1_icache_miss_rate = 0.0f;
    }

    /* D-cache miss rate */
    uint64_t dcache_accesses = (ctx->current.loads - ctx->previous.loads) +
                                (ctx->current.stores - ctx->previous.stores);
    uint64_t dcache_misses = ctx->current.l1_dcache_misses - ctx->previous.l1_dcache_misses;
    if (dcache_accesses > 0) {
        metrics->l1_dcache_miss_rate = (float)dcache_misses / (float)dcache_accesses * 100.0f;
    } else {
        metrics->l1_dcache_miss_rate = 0.0f;
    }

    /* Branch misprediction rate */
    uint64_t branches = ctx->current.branches - ctx->previous.branches;
    uint64_t branch_misses = ctx->current.branch_misses - ctx->previous.branch_misses;
    if (branches > 0) {
        metrics->branch_miss_rate = (float)branch_misses / (float)branches * 100.0f;
    } else {
        metrics->branch_miss_rate = 0.0f;
    }

    /* Load stall rate */
    uint64_t load_stalls = ctx->current.load_stalls - ctx->previous.load_stalls;
    if (metrics->cycles_delta > 0) {
        metrics->load_stall_rate = (float)load_stalls / (float)metrics->cycles_delta * 100.0f;
    } else {
        metrics->load_stall_rate = 0.0f;
    }

    /* D-cache stall rate */
    uint64_t dcache_stalls = ctx->current.dcache_stalls - ctx->previous.dcache_stalls;
    if (metrics->cycles_delta > 0) {
        metrics->dcache_stall_rate = (float)dcache_stalls / (float)metrics->cycles_delta * 100.0f;
    } else {
        metrics->dcache_stall_rate = 0.0f;
    }
}
