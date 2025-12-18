/**
 * @file uart_protocol.c
 * @brief UART communication protocol implementation
 */

#include "uart_protocol.h"
#include <string.h>

/* Global sequence counter */
static uint32_t g_sequence = 0;

/* Forward declarations for platform-specific UART functions */
extern void uart_putchar(uint8_t ch);
extern void uart_write(const uint8_t *data, uint16_t length);

/**
 * @brief Initialize UART protocol
 */
void uart_protocol_init(void) {
    g_sequence = 0;
}

/**
 * @brief Calculate CRC16-CCITT
 * @param data Data buffer
 * @param length Data length
 * @return CRC16 value
 */
uint16_t calculate_crc16(const uint8_t *data, uint16_t length) {
    uint16_t crc = 0xFFFF;

    for (uint16_t i = 0; i < length; i++) {
        crc ^= (uint16_t)data[i] << 8;

        for (uint8_t j = 0; j < 8; j++) {
            if (crc & 0x8000) {
                crc = (crc << 1) ^ 0x1021;
            } else {
                crc <<= 1;
            }
        }
    }

    return crc;
}

/**
 * @brief Encode and send data with byte stuffing
 * @param data Data to send
 * @param length Data length
 */
void uart_encode_and_send(const uint8_t *data, uint16_t length) {
    for (uint16_t i = 0; i < length; i++) {
        uint8_t byte = data[i];

        /* Escape special bytes */
        if (byte == FRAME_START_BYTE || byte == FRAME_END_BYTE || byte == FRAME_ESCAPE_BYTE) {
            uart_putchar(FRAME_ESCAPE_BYTE);
            uart_putchar(byte ^ 0x20);
        } else {
            uart_putchar(byte);
        }
    }
}

/**
 * @brief Send performance data message
 * @param snapshot Performance snapshot
 * @param sequence Sequence number
 */
void uart_send_perf_data(const perf_snapshot_t *snapshot, uint32_t sequence) {
    msg_header_t header;
    perf_data_msg_t payload;

    /* Build header */
    header.start_byte = FRAME_START_BYTE;
    header.version = PROTOCOL_VERSION;
    header.msg_type = MSG_TYPE_PERF_DATA;
    header.length = sizeof(perf_data_msg_t);
    header.sequence = sequence;

    /* Build payload */
    payload.timestamp_ms = snapshot->timestamp_ms;
    payload.cycles = snapshot->cycles;
    payload.instructions = snapshot->instructions;
    payload.l1_icache_misses = snapshot->l1_icache_misses;
    payload.l1_dcache_misses = snapshot->l1_dcache_misses;
    payload.branches = snapshot->branches;
    payload.branch_misses = snapshot->branch_misses;
    payload.loads = snapshot->loads;
    payload.stores = snapshot->stores;
    payload.load_stalls = snapshot->load_stalls;
    payload.dcache_stalls = snapshot->dcache_stalls;
    payload.multiplies = snapshot->multiplies;
    payload.divides = snapshot->divides;
    payload.tlb_misses = snapshot->tlb_misses;
    payload.exceptions = snapshot->exceptions;
    payload.interrupts = snapshot->interrupts;
    payload.pipeline_flushes = snapshot->pipeline_flushes;

    /* Calculate CRC over header + payload */
    uint8_t temp_buffer[sizeof(msg_header_t) + sizeof(perf_data_msg_t)];
    memcpy(temp_buffer, &header, sizeof(msg_header_t));
    memcpy(temp_buffer + sizeof(msg_header_t), &payload, sizeof(perf_data_msg_t));

    uint16_t crc = calculate_crc16(temp_buffer, sizeof(temp_buffer));

    /* Send frame */
    uart_putchar(FRAME_START_BYTE);
    uart_encode_and_send((uint8_t*)&header + 1, sizeof(msg_header_t) - 1); /* Skip start byte */
    uart_encode_and_send((uint8_t*)&payload, sizeof(perf_data_msg_t));
    uart_encode_and_send((uint8_t*)&crc, sizeof(uint16_t));
    uart_putchar(FRAME_END_BYTE);
}

/**
 * @brief Send metrics message
 * @param metrics Performance metrics
 * @param sequence Sequence number
 */
void uart_send_metrics(const perf_metrics_t *metrics, uint32_t sequence) {
    msg_header_t header;
    metrics_msg_t payload;

    /* Build header */
    header.start_byte = FRAME_START_BYTE;
    header.version = PROTOCOL_VERSION;
    header.msg_type = MSG_TYPE_METRICS;
    header.length = sizeof(metrics_msg_t);
    header.sequence = sequence;

    /* Build payload - get timestamp from somewhere */
    payload.timestamp_ms = 0; /* Should be filled with actual timestamp */
    payload.ipc = metrics->ipc;
    payload.l1_icache_miss_rate = metrics->l1_icache_miss_rate;
    payload.l1_dcache_miss_rate = metrics->l1_dcache_miss_rate;
    payload.branch_miss_rate = metrics->branch_miss_rate;
    payload.load_stall_rate = metrics->load_stall_rate;
    payload.dcache_stall_rate = metrics->dcache_stall_rate;
    payload.cycles_delta = metrics->cycles_delta;
    payload.instructions_delta = metrics->instructions_delta;

    /* Calculate CRC */
    uint8_t temp_buffer[sizeof(msg_header_t) + sizeof(metrics_msg_t)];
    memcpy(temp_buffer, &header, sizeof(msg_header_t));
    memcpy(temp_buffer + sizeof(msg_header_t), &payload, sizeof(metrics_msg_t));

    uint16_t crc = calculate_crc16(temp_buffer, sizeof(temp_buffer));

    /* Send frame */
    uart_putchar(FRAME_START_BYTE);
    uart_encode_and_send((uint8_t*)&header + 1, sizeof(msg_header_t) - 1);
    uart_encode_and_send((uint8_t*)&payload, sizeof(metrics_msg_t));
    uart_encode_and_send((uint8_t*)&crc, sizeof(uint16_t));
    uart_putchar(FRAME_END_BYTE);
}

/**
 * @brief Send status message
 * @param state Monitor state
 * @param sample_count Sample count
 * @param uptime_ms Uptime in milliseconds
 */
void uart_send_status(monitor_state_t state, uint32_t sample_count, uint32_t uptime_ms) {
    msg_header_t header;
    status_msg_t payload;

    /* Build header */
    header.start_byte = FRAME_START_BYTE;
    header.version = PROTOCOL_VERSION;
    header.msg_type = MSG_TYPE_STATUS;
    header.length = sizeof(status_msg_t);
    header.sequence = g_sequence++;

    /* Build payload */
    payload.monitor_state = (uint8_t)state;
    payload.sample_count = sample_count;
    payload.uptime_ms = uptime_ms;

    /* Calculate CRC */
    uint8_t temp_buffer[sizeof(msg_header_t) + sizeof(status_msg_t)];
    memcpy(temp_buffer, &header, sizeof(msg_header_t));
    memcpy(temp_buffer + sizeof(msg_header_t), &payload, sizeof(status_msg_t));

    uint16_t crc = calculate_crc16(temp_buffer, sizeof(temp_buffer));

    /* Send frame */
    uart_putchar(FRAME_START_BYTE);
    uart_encode_and_send((uint8_t*)&header + 1, sizeof(msg_header_t) - 1);
    uart_encode_and_send((uint8_t*)&payload, sizeof(status_msg_t));
    uart_encode_and_send((uint8_t*)&crc, sizeof(uint16_t));
    uart_putchar(FRAME_END_BYTE);
}

/**
 * @brief Send heartbeat message
 */
void uart_send_heartbeat(void) {
    msg_header_t header;

    /* Build header */
    header.start_byte = FRAME_START_BYTE;
    header.version = PROTOCOL_VERSION;
    header.msg_type = MSG_TYPE_HEARTBEAT;
    header.length = 0;
    header.sequence = g_sequence++;

    /* Calculate CRC */
    uint16_t crc = calculate_crc16((uint8_t*)&header, sizeof(msg_header_t));

    /* Send frame */
    uart_putchar(FRAME_START_BYTE);
    uart_encode_and_send((uint8_t*)&header + 1, sizeof(msg_header_t) - 1);
    uart_encode_and_send((uint8_t*)&crc, sizeof(uint16_t));
    uart_putchar(FRAME_END_BYTE);
}
