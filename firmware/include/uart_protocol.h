/**
 * @file uart_protocol.h
 * @brief UART communication protocol for performance data transmission
 */

#ifndef UART_PROTOCOL_H
#define UART_PROTOCOL_H

#include <stdint.h>
#include "hpc_monitor.h"

/* Protocol version */
#define PROTOCOL_VERSION 1

/* Message types */
#define MSG_TYPE_PERF_DATA      0x01
#define MSG_TYPE_METRICS        0x02
#define MSG_TYPE_CONFIG         0x03
#define MSG_TYPE_STATUS         0x04
#define MSG_TYPE_ERROR          0x05
#define MSG_TYPE_HEARTBEAT      0x06

/* Frame format */
#define FRAME_START_BYTE        0xAA
#define FRAME_END_BYTE          0x55
#define FRAME_ESCAPE_BYTE       0x5C

/* Maximum payload size */
#define MAX_PAYLOAD_SIZE 256

/* Message header */
typedef struct __attribute__((packed)) {
    uint8_t start_byte;
    uint8_t version;
    uint8_t msg_type;
    uint16_t length;
    uint32_t sequence;
} msg_header_t;

/* Performance data message payload */
typedef struct __attribute__((packed)) {
    uint64_t timestamp_ms;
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
} perf_data_msg_t;

/* Metrics message payload */
typedef struct __attribute__((packed)) {
    uint64_t timestamp_ms;
    float ipc;
    float l1_icache_miss_rate;
    float l1_dcache_miss_rate;
    float branch_miss_rate;
    float load_stall_rate;
    float dcache_stall_rate;
    uint64_t cycles_delta;
    uint64_t instructions_delta;
} metrics_msg_t;

/* Configuration message payload */
typedef struct __attribute__((packed)) {
    uint32_t sample_rate_ms;
    uint32_t enabled_counters_mask;
} config_msg_t;

/* Status message payload */
typedef struct __attribute__((packed)) {
    uint8_t monitor_state;
    uint32_t sample_count;
    uint32_t uptime_ms;
} status_msg_t;

/* Message frame */
typedef struct {
    msg_header_t header;
    uint8_t payload[MAX_PAYLOAD_SIZE];
    uint16_t crc16;
    uint8_t end_byte;
} msg_frame_t;

/* Function prototypes */
void uart_protocol_init(void);
void uart_send_perf_data(const perf_snapshot_t *snapshot, uint32_t sequence);
void uart_send_metrics(const perf_metrics_t *metrics, uint32_t sequence);
void uart_send_status(monitor_state_t state, uint32_t sample_count, uint32_t uptime_ms);
void uart_send_heartbeat(void);
uint16_t calculate_crc16(const uint8_t *data, uint16_t length);
void uart_encode_and_send(const uint8_t *data, uint16_t length);

#endif /* UART_PROTOCOL_H */
