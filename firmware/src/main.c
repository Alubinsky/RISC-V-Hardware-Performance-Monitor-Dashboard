/**
 * @file main.c
 * @brief Main application for RISC-V HPC monitoring
 *
 * This is a reference implementation for bare-metal or RTOS environments.
 * Platform-specific UART and timer functions need to be implemented.
 */

#include "hpc_monitor.h"
#include "uart_protocol.h"
#include "riscv_csr.h"
#include <stdint.h>

/* Platform-specific functions that need to be implemented */
extern void platform_init(void);
extern void uart_init(uint32_t baudrate);
extern void timer_init(void);
extern void delay_ms(uint32_t ms);
extern uint64_t get_uptime_ms(void);

/* UART functions for protocol layer */
void uart_putchar(uint8_t ch) {
    /* Platform-specific UART transmit */
    /* Example for memory-mapped UART: */
    /* volatile uint8_t *uart_tx = (volatile uint8_t*)0x10000000; */
    /* *uart_tx = ch; */

    /* Placeholder - implement based on your platform */
    (void)ch;
}

void uart_write(const uint8_t *data, uint16_t length) {
    for (uint16_t i = 0; i < length; i++) {
        uart_putchar(data[i]);
    }
}

/* Global monitor context */
static hpc_monitor_ctx_t g_monitor;
static uint32_t g_message_sequence = 0;

/**
 * @brief Main monitoring loop
 */
void monitor_loop(void) {
    uint64_t last_sample_time = 0;
    uint64_t last_heartbeat_time = 0;

    while (1) {
        uint64_t current_time = get_uptime_ms();

        /* Sample performance counters at configured rate */
        if (g_monitor.state == MONITOR_RUNNING) {
            if (current_time - last_sample_time >= g_monitor.sample_rate_ms) {
                /* Take snapshot */
                hpc_monitor_sample(&g_monitor);

                /* Send performance data */
                uart_send_perf_data(&g_monitor.current, g_message_sequence++);

                /* Calculate and send metrics */
                perf_metrics_t metrics;
                hpc_calculate_metrics(&g_monitor, &metrics);
                uart_send_metrics(&metrics, g_message_sequence++);

                last_sample_time = current_time;
            }
        }

        /* Send heartbeat every second */
        if (current_time - last_heartbeat_time >= 1000) {
            uart_send_heartbeat();
            last_heartbeat_time = current_time;
        }

        /* Small delay to prevent busy-waiting */
        delay_ms(1);
    }
}

/**
 * @brief Application entry point
 */
int main(void) {
    /* Initialize platform */
    platform_init();

    /* Initialize UART (115200 baud is typical for data transfer) */
    uart_init(115200);

    /* Initialize timer */
    timer_init();

    /* Initialize UART protocol */
    uart_protocol_init();

    /* Initialize HPC monitor */
    hpc_monitor_init(&g_monitor);

    /* Start monitoring */
    hpc_monitor_start(&g_monitor);

    /* Send initial status */
    uart_send_status(g_monitor.state, g_monitor.sample_count, (uint32_t)get_uptime_ms());

    /* Enter main monitoring loop */
    monitor_loop();

    /* Never reached */
    return 0;
}

/**
 * @brief Example platform init for VisionFive 2 / SiFive U74
 */
void platform_init(void) {
    /* Configure clocks, memory, peripherals, etc. */
    /* This is highly platform-specific */
}

void timer_init(void) {
    /* Initialize system timer for millisecond timekeeping */
    /* Could use RISC-V mtime/mtimecmp or platform-specific timer */
}

uint64_t get_uptime_ms(void) {
    /* Return milliseconds since boot */
    /* Example using cycle counter (adjust for actual frequency): */
    static const uint64_t CPU_FREQ_MHZ = 1000; /* 1 GHz - adjust for your platform */
    return read_cycle_counter() / (CPU_FREQ_MHZ * 1000);
}

void delay_ms(uint32_t ms) {
    uint64_t start = get_uptime_ms();
    while (get_uptime_ms() - start < ms) {
        /* Busy wait */
        asm volatile("nop");
    }
}
