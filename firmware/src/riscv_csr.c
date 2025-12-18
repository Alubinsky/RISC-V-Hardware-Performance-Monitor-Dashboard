/**
 * @file riscv_csr.c
 * @brief RISC-V CSR access implementation
 */

#include "riscv_csr.h"

/**
 * @brief Read the cycle counter (MCYCLE CSR)
 * @return Current cycle count
 */
uint64_t read_cycle_counter(void) {
    return CSR_READ(CSR_MCYCLE);
}

/**
 * @brief Read the instructions retired counter (MINSTRET CSR)
 * @return Number of instructions retired
 */
uint64_t read_instret_counter(void) {
    return CSR_READ(CSR_MINSTRET);
}

/**
 * @brief Read a specific hardware performance counter
 * @param counter_num Counter number (3-31)
 * @return Counter value
 */
uint64_t read_hpm_counter(uint32_t counter_num) {
    if (counter_num < 3 || counter_num > 31) {
        return 0;
    }

    uint32_t csr_addr = CSR_MHPMCOUNTER3 + (counter_num - 3);

    switch (counter_num) {
        case 3:  return CSR_READ(CSR_MHPMCOUNTER3);
        case 4:  return CSR_READ(CSR_MHPMCOUNTER4);
        case 5:  return CSR_READ(CSR_MHPMCOUNTER5);
        case 6:  return CSR_READ(CSR_MHPMCOUNTER6);
        case 7:  return CSR_READ(CSR_MHPMCOUNTER7);
        case 8:  return CSR_READ(CSR_MHPMCOUNTER8);
        case 9:  return CSR_READ(CSR_MHPMCOUNTER9);
        case 10: return CSR_READ(CSR_MHPMCOUNTER10);
        case 11: return CSR_READ(CSR_MHPMCOUNTER11);
        case 12: return CSR_READ(CSR_MHPMCOUNTER12);
        case 13: return CSR_READ(CSR_MHPMCOUNTER13);
        case 14: return CSR_READ(CSR_MHPMCOUNTER14);
        case 15: return CSR_READ(CSR_MHPMCOUNTER15);
        case 16: return CSR_READ(CSR_MHPMCOUNTER16);
        case 17: return CSR_READ(CSR_MHPMCOUNTER17);
        case 18: return CSR_READ(CSR_MHPMCOUNTER18);
        case 19: return CSR_READ(CSR_MHPMCOUNTER19);
        case 20: return CSR_READ(CSR_MHPMCOUNTER20);
        case 21: return CSR_READ(CSR_MHPMCOUNTER21);
        case 22: return CSR_READ(CSR_MHPMCOUNTER22);
        case 23: return CSR_READ(CSR_MHPMCOUNTER23);
        case 24: return CSR_READ(CSR_MHPMCOUNTER24);
        case 25: return CSR_READ(CSR_MHPMCOUNTER25);
        case 26: return CSR_READ(CSR_MHPMCOUNTER26);
        case 27: return CSR_READ(CSR_MHPMCOUNTER27);
        case 28: return CSR_READ(CSR_MHPMCOUNTER28);
        case 29: return CSR_READ(CSR_MHPMCOUNTER29);
        case 30: return CSR_READ(CSR_MHPMCOUNTER30);
        case 31: return CSR_READ(CSR_MHPMCOUNTER31);
        default: return 0;
    }
}

/**
 * @brief Configure a performance counter to monitor a specific event
 * @param counter_num Counter number (3-31)
 * @param event_id Event ID to monitor
 */
void configure_hpm_event(uint32_t counter_num, uint32_t event_id) {
    if (counter_num < 3 || counter_num > 31) {
        return;
    }

    uint32_t event_csr = CSR_MHPMEVENT3 + (counter_num - 3);

    switch (counter_num) {
        case 3:  CSR_WRITE(CSR_MHPMEVENT3, event_id); break;
        case 4:  CSR_WRITE(CSR_MHPMEVENT4, event_id); break;
        case 5:  CSR_WRITE(CSR_MHPMEVENT5, event_id); break;
        case 6:  CSR_WRITE(CSR_MHPMEVENT6, event_id); break;
        case 7:  CSR_WRITE(CSR_MHPMEVENT7, event_id); break;
        case 8:  CSR_WRITE(CSR_MHPMEVENT8, event_id); break;
        case 9:  CSR_WRITE(CSR_MHPMEVENT9, event_id); break;
        case 10: CSR_WRITE(CSR_MHPMEVENT10, event_id); break;
        case 11: CSR_WRITE(CSR_MHPMEVENT11, event_id); break;
        case 12: CSR_WRITE(CSR_MHPMEVENT12, event_id); break;
        case 13: CSR_WRITE(CSR_MHPMEVENT13, event_id); break;
        case 14: CSR_WRITE(CSR_MHPMEVENT14, event_id); break;
        case 15: CSR_WRITE(CSR_MHPMEVENT15, event_id); break;
        case 16: CSR_WRITE(CSR_MHPMEVENT16, event_id); break;
        case 17: CSR_WRITE(CSR_MHPMEVENT17, event_id); break;
        case 18: CSR_WRITE(CSR_MHPMEVENT18, event_id); break;
        case 19: CSR_WRITE(CSR_MHPMEVENT19, event_id); break;
        case 20: CSR_WRITE(CSR_MHPMEVENT20, event_id); break;
        case 21: CSR_WRITE(CSR_MHPMEVENT21, event_id); break;
        case 22: CSR_WRITE(CSR_MHPMEVENT22, event_id); break;
        case 23: CSR_WRITE(CSR_MHPMEVENT23, event_id); break;
        case 24: CSR_WRITE(CSR_MHPMEVENT24, event_id); break;
        case 25: CSR_WRITE(CSR_MHPMEVENT25, event_id); break;
        case 26: CSR_WRITE(CSR_MHPMEVENT26, event_id); break;
        case 27: CSR_WRITE(CSR_MHPMEVENT27, event_id); break;
        case 28: CSR_WRITE(CSR_MHPMEVENT28, event_id); break;
        case 29: CSR_WRITE(CSR_MHPMEVENT29, event_id); break;
        case 30: CSR_WRITE(CSR_MHPMEVENT30, event_id); break;
        case 31: CSR_WRITE(CSR_MHPMEVENT31, event_id); break;
    }
}

/**
 * @brief Reset a performance counter to zero
 * @param counter_num Counter number (3-31)
 */
void reset_hpm_counter(uint32_t counter_num) {
    if (counter_num < 3 || counter_num > 31) {
        return;
    }

    switch (counter_num) {
        case 3:  CSR_WRITE(CSR_MHPMCOUNTER3, 0); break;
        case 4:  CSR_WRITE(CSR_MHPMCOUNTER4, 0); break;
        case 5:  CSR_WRITE(CSR_MHPMCOUNTER5, 0); break;
        case 6:  CSR_WRITE(CSR_MHPMCOUNTER6, 0); break;
        case 7:  CSR_WRITE(CSR_MHPMCOUNTER7, 0); break;
        case 8:  CSR_WRITE(CSR_MHPMCOUNTER8, 0); break;
        case 9:  CSR_WRITE(CSR_MHPMCOUNTER9, 0); break;
        case 10: CSR_WRITE(CSR_MHPMCOUNTER10, 0); break;
        case 11: CSR_WRITE(CSR_MHPMCOUNTER11, 0); break;
        case 12: CSR_WRITE(CSR_MHPMCOUNTER12, 0); break;
        case 13: CSR_WRITE(CSR_MHPMCOUNTER13, 0); break;
        case 14: CSR_WRITE(CSR_MHPMCOUNTER14, 0); break;
        case 15: CSR_WRITE(CSR_MHPMCOUNTER15, 0); break;
        case 16: CSR_WRITE(CSR_MHPMCOUNTER16, 0); break;
        case 17: CSR_WRITE(CSR_MHPMCOUNTER17, 0); break;
        case 18: CSR_WRITE(CSR_MHPMCOUNTER18, 0); break;
        case 19: CSR_WRITE(CSR_MHPMCOUNTER19, 0); break;
        case 20: CSR_WRITE(CSR_MHPMCOUNTER20, 0); break;
        case 21: CSR_WRITE(CSR_MHPMCOUNTER21, 0); break;
        case 22: CSR_WRITE(CSR_MHPMCOUNTER22, 0); break;
        case 23: CSR_WRITE(CSR_MHPMCOUNTER23, 0); break;
        case 24: CSR_WRITE(CSR_MHPMCOUNTER24, 0); break;
        case 25: CSR_WRITE(CSR_MHPMCOUNTER25, 0); break;
        case 26: CSR_WRITE(CSR_MHPMCOUNTER26, 0); break;
        case 27: CSR_WRITE(CSR_MHPMCOUNTER27, 0); break;
        case 28: CSR_WRITE(CSR_MHPMCOUNTER28, 0); break;
        case 29: CSR_WRITE(CSR_MHPMCOUNTER29, 0); break;
        case 30: CSR_WRITE(CSR_MHPMCOUNTER30, 0); break;
        case 31: CSR_WRITE(CSR_MHPMCOUNTER31, 0); break;
    }
}

/**
 * @brief Enable all performance counters (placeholder for system-specific implementation)
 */
void enable_all_counters(void) {
    /* This is platform-specific and may require writing to additional CSRs */
    /* For SiFive U74, counters are typically enabled by default in M-mode */
}

/**
 * @brief Disable all performance counters (placeholder for system-specific implementation)
 */
void disable_all_counters(void) {
    /* This is platform-specific and may require writing to additional CSRs */
}
