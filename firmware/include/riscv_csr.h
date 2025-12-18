/**
 * @file riscv_csr.h
 * @brief RISC-V Control and Status Register definitions for performance monitoring
 *
 * Supports SiFive U74 cores (VisionFive 2) and standard RISC-V performance counters
 */

#ifndef RISCV_CSR_H
#define RISCV_CSR_H

#include <stdint.h>

/* Machine-mode CSRs */
#define CSR_MCYCLE          0xB00  /* Machine cycle counter */
#define CSR_MINSTRET        0xB02  /* Machine instructions retired */
#define CSR_MHPMCOUNTER3    0xB03  /* Hardware performance counter 3 */
#define CSR_MHPMCOUNTER4    0xB04  /* Hardware performance counter 4 */
#define CSR_MHPMCOUNTER5    0xB05  /* Hardware performance counter 5 */
#define CSR_MHPMCOUNTER6    0xB06  /* Hardware performance counter 6 */
#define CSR_MHPMCOUNTER7    0xB07  /* Hardware performance counter 7 */
#define CSR_MHPMCOUNTER8    0xB08  /* Hardware performance counter 8 */
#define CSR_MHPMCOUNTER9    0xB09  /* Hardware performance counter 9 */
#define CSR_MHPMCOUNTER10   0xB0A  /* Hardware performance counter 10 */
#define CSR_MHPMCOUNTER11   0xB0B  /* Hardware performance counter 11 */
#define CSR_MHPMCOUNTER12   0xB0C  /* Hardware performance counter 12 */
#define CSR_MHPMCOUNTER13   0xB0D  /* Hardware performance counter 13 */
#define CSR_MHPMCOUNTER14   0xB0E  /* Hardware performance counter 14 */
#define CSR_MHPMCOUNTER15   0xB0F  /* Hardware performance counter 15 */
#define CSR_MHPMCOUNTER16   0xB10  /* Hardware performance counter 16 */
#define CSR_MHPMCOUNTER17   0xB11  /* Hardware performance counter 17 */
#define CSR_MHPMCOUNTER18   0xB12  /* Hardware performance counter 18 */
#define CSR_MHPMCOUNTER19   0xB13  /* Hardware performance counter 19 */
#define CSR_MHPMCOUNTER20   0xB14  /* Hardware performance counter 20 */
#define CSR_MHPMCOUNTER21   0xB15  /* Hardware performance counter 21 */
#define CSR_MHPMCOUNTER22   0xB16  /* Hardware performance counter 22 */
#define CSR_MHPMCOUNTER23   0xB17  /* Hardware performance counter 23 */
#define CSR_MHPMCOUNTER24   0xB18  /* Hardware performance counter 24 */
#define CSR_MHPMCOUNTER25   0xB19  /* Hardware performance counter 25 */
#define CSR_MHPMCOUNTER26   0xB1A  /* Hardware performance counter 26 */
#define CSR_MHPMCOUNTER27   0xB1B  /* Hardware performance counter 27 */
#define CSR_MHPMCOUNTER28   0xB1C  /* Hardware performance counter 28 */
#define CSR_MHPMCOUNTER29   0xB1D  /* Hardware performance counter 29 */
#define CSR_MHPMCOUNTER30   0xB1E  /* Hardware performance counter 30 */
#define CSR_MHPMCOUNTER31   0xB1F  /* Hardware performance counter 31 */

/* Event selectors */
#define CSR_MHPMEVENT3      0x323
#define CSR_MHPMEVENT4      0x324
#define CSR_MHPMEVENT5      0x325
#define CSR_MHPMEVENT6      0x326
#define CSR_MHPMEVENT7      0x327
#define CSR_MHPMEVENT8      0x328
#define CSR_MHPMEVENT9      0x329
#define CSR_MHPMEVENT10     0x32A
#define CSR_MHPMEVENT11     0x32B
#define CSR_MHPMEVENT12     0x32C
#define CSR_MHPMEVENT13     0x32D
#define CSR_MHPMEVENT14     0x32E
#define CSR_MHPMEVENT15     0x32F
#define CSR_MHPMEVENT16     0x330
#define CSR_MHPMEVENT17     0x331
#define CSR_MHPMEVENT18     0x332
#define CSR_MHPMEVENT19     0x333
#define CSR_MHPMEVENT20     0x334
#define CSR_MHPMEVENT21     0x335
#define CSR_MHPMEVENT22     0x336
#define CSR_MHPMEVENT23     0x337
#define CSR_MHPMEVENT24     0x338
#define CSR_MHPMEVENT25     0x339
#define CSR_MHPMEVENT26     0x33A
#define CSR_MHPMEVENT27     0x33B
#define CSR_MHPMEVENT28     0x33C
#define CSR_MHPMEVENT29     0x33D
#define CSR_MHPMEVENT30     0x33E
#define CSR_MHPMEVENT31     0x33F

/* SiFive U74 Performance Event IDs */
#define EVENT_L1_ICACHE_MISS           0x0001
#define EVENT_L1_DCACHE_MISS           0x0002
#define EVENT_L1_DCACHE_WRITEBACK      0x0003
#define EVENT_INST_RETIRED             0x0004
#define EVENT_BRANCH_INST              0x0005
#define EVENT_BRANCH_MISPREDICTED      0x0006
#define EVENT_LOAD_INST                0x0007
#define EVENT_STORE_INST               0x0008
#define EVENT_LOAD_USE_STALL           0x0009
#define EVENT_DCACHE_MISS_STALL        0x000A
#define EVENT_MULTIPLY_INST            0x000B
#define EVENT_DIVIDE_INST              0x000C
#define EVENT_FENCE_INST               0x000D
#define EVENT_SYSTEM_INST              0x000E
#define EVENT_INTEGER_LOAD_INST        0x000F
#define EVENT_INTEGER_STORE_INST       0x0010
#define EVENT_FP_LOAD_INST             0x0011
#define EVENT_FP_STORE_INST            0x0012
#define EVENT_ATOMIC_INST              0x0013
#define EVENT_INTERRUPT_TAKEN          0x0014
#define EVENT_EXCEPTION_TAKEN          0x0015
#define EVENT_PIPELINE_FLUSH           0x0016
#define EVENT_TLB_MISS                 0x0017

/* CSR read/write macros */
#define CSR_READ(csr) ({ \
    uint64_t __val; \
    asm volatile("csrr %0, %1" : "=r"(__val) : "i"(csr)); \
    __val; \
})

#define CSR_WRITE(csr, val) ({ \
    asm volatile("csrw %0, %1" :: "i"(csr), "r"(val)); \
})

#define CSR_SET(csr, val) ({ \
    asm volatile("csrs %0, %1" :: "i"(csr), "r"(val)); \
})

#define CSR_CLEAR(csr, val) ({ \
    asm volatile("csrc %0, %1" :: "i"(csr), "r"(val)); \
})

/* Performance counter configuration */
typedef struct {
    uint32_t event_id;
    const char *name;
    const char *description;
} hpc_event_t;

/* Function prototypes */
uint64_t read_cycle_counter(void);
uint64_t read_instret_counter(void);
uint64_t read_hpm_counter(uint32_t counter_num);
void configure_hpm_event(uint32_t counter_num, uint32_t event_id);
void reset_hpm_counter(uint32_t counter_num);
void enable_all_counters(void);
void disable_all_counters(void);

#endif /* RISCV_CSR_H */
