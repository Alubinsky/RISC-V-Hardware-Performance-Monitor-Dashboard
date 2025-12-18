/**
 * VisionFive 2 platform-specific implementation
 * SiFive U74 quad-core RISC-V processor
 */

#include <stdint.h>

/* VisionFive 2 memory map */
#define UART0_BASE      0x10000000
#define UART1_BASE      0x10010000
#define CLINT_BASE      0x02000000
#define PLIC_BASE       0x0C000000

/* UART registers (16550 compatible) */
#define UART_THR        0x00  /* Transmit Holding Register */
#define UART_RBR        0x00  /* Receive Buffer Register */
#define UART_DLL        0x00  /* Divisor Latch LSB */
#define UART_DLM        0x01  /* Divisor Latch MSB */
#define UART_IER        0x01  /* Interrupt Enable Register */
#define UART_FCR        0x02  /* FIFO Control Register */
#define UART_LCR        0x03  /* Line Control Register */
#define UART_LSR        0x05  /* Line Status Register */

/* CLINT (Core Local Interruptor) */
#define CLINT_MTIME     (CLINT_BASE + 0xBFF8)
#define CLINT_MTIMECMP  (CLINT_BASE + 0x4000)

/* Clock configuration */
#define CPU_FREQ_HZ     1500000000ULL  /* 1.5 GHz */
#define UART_FREQ_HZ    100000000ULL   /* 100 MHz */

static volatile uint64_t uptime_ms = 0;

/**
 * UART access functions
 */
static inline void uart_write_reg(uintptr_t base, uint32_t reg, uint8_t val) {
    volatile uint8_t *addr = (volatile uint8_t*)(base + reg);
    *addr = val;
}

static inline uint8_t uart_read_reg(uintptr_t base, uint32_t reg) {
    volatile uint8_t *addr = (volatile uint8_t*)(base + reg);
    return *addr;
}

/**
 * Initialize UART peripheral
 */
void uart_init(uint32_t baudrate) {
    uintptr_t uart_base = UART1_BASE;  /* Use UART1 for HPC data */

    /* Calculate divisor for baud rate */
    uint32_t divisor = UART_FREQ_HZ / (16 * baudrate);

    /* Disable interrupts */
    uart_write_reg(uart_base, UART_IER, 0x00);

    /* Enable DLAB (Divisor Latch Access Bit) */
    uart_write_reg(uart_base, UART_LCR, 0x80);

    /* Set divisor */
    uart_write_reg(uart_base, UART_DLL, divisor & 0xFF);
    uart_write_reg(uart_base, UART_DLM, (divisor >> 8) & 0xFF);

    /* 8 bits, no parity, one stop bit */
    uart_write_reg(uart_base, UART_LCR, 0x03);

    /* Enable FIFO, clear them, 14-byte threshold */
    uart_write_reg(uart_base, UART_FCR, 0xC7);
}

/**
 * Send single character via UART
 */
void uart_putchar(uint8_t ch) {
    uintptr_t uart_base = UART1_BASE;

    /* Wait for transmit holding register to be empty */
    while ((uart_read_reg(uart_base, UART_LSR) & 0x20) == 0);

    /* Write character */
    uart_write_reg(uart_base, UART_THR, ch);
}

/**
 * Send multiple bytes via UART
 */
void uart_write(const uint8_t *data, uint16_t length) {
    for (uint16_t i = 0; i < length; i++) {
        uart_putchar(data[i]);
    }
}

/**
 * Initialize system timer
 */
void timer_init(void) {
    /* CLINT mtime is always running on VisionFive 2 */
    /* Set up periodic interrupt if needed */

    volatile uint64_t *mtime = (volatile uint64_t*)CLINT_MTIME;
    volatile uint64_t *mtimecmp = (volatile uint64_t*)CLINT_MTIMECMP;

    /* Set compare to never match (disable timer interrupt) */
    *mtimecmp = -1ULL;

    /* We'll poll mtime for uptime calculation */
}

/**
 * Get system uptime in milliseconds
 */
uint64_t get_uptime_ms(void) {
    volatile uint64_t *mtime = (volatile uint64_t*)CLINT_MTIME;

    /* CLINT mtime increments at a fixed rate */
    /* Typically at 1MHz on VisionFive 2 */
    const uint64_t MTIME_FREQ_HZ = 1000000;  /* 1 MHz */

    return (*mtime * 1000) / MTIME_FREQ_HZ;
}

/**
 * Delay for specified milliseconds
 */
void delay_ms(uint32_t ms) {
    uint64_t start = get_uptime_ms();
    while ((get_uptime_ms() - start) < ms) {
        asm volatile("wfi");  /* Wait for interrupt (low power) */
    }
}

/**
 * Platform-specific initialization
 */
void platform_init(void) {
    /* Initialize clocks */
    /* On VisionFive 2, this is typically done by OpenSBI/U-Boot */

    /* Configure GPIO if needed */
    /* ... */

    /* Enable caches */
    /* U74 has L1 I-cache and D-cache enabled by default */

    /* Initialize any other peripherals */
    /* ... */
}

/**
 * Optional: Read core temperature (if available)
 */
uint32_t platform_get_temperature(void) {
    /* VisionFive 2 has thermal sensor */
    /* Implementation depends on driver availability */
    return 0;  /* Placeholder */
}

/**
 * Optional: Read CPU frequency
 */
uint64_t platform_get_cpu_freq(void) {
    return CPU_FREQ_HZ;
}

/**
 * Optional: Performance level control
 */
void platform_set_perf_level(uint32_t level) {
    /* Could adjust CPU frequency via clock controller */
    /* For now, always run at max performance */
    (void)level;
}

/**
 * Startup code (minimal)
 */
void _start(void) {
    /* Clear BSS */
    extern uint8_t __bss_start, __bss_end;
    for (uint8_t *p = &__bss_start; p < &__bss_end; p++) {
        *p = 0;
    }

    /* Initialize platform */
    platform_init();

    /* Call main */
    extern int main(void);
    main();

    /* Halt if main returns */
    while (1) {
        asm volatile("wfi");
    }
}
