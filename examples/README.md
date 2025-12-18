# Examples

This directory contains example code and configurations for the RISC-V HPC Monitor.

## Files

### `benchmark_example.c`

Demonstrates different workload patterns to showcase the monitor's capabilities:

- **Compute-intensive workload**: Shows high IPC, low cache misses
- **Memory-bound workload**: Shows high D-cache miss rate, memory stalls
- **Branch-heavy workload**: Shows high branch misprediction rate
- **I-cache intensive workload**: Shows instruction fetch bottlenecks
- **Realistic mixed workload**: Combination of all patterns

**Usage**:
```bash
# Replace main.c in firmware with this example
cp examples/benchmark_example.c firmware/src/main.c

# Add platform code
cat examples/visionfive2_platform.c >> firmware/src/main.c

# Build
cd firmware
make

# Flash to target and monitor
```

**Expected Output**:
You'll see distinct performance patterns in the visualizer as different workloads execute.

### `visionfive2_platform.c`

Complete platform implementation for VisionFive 2 board:

- UART initialization (16550 compatible)
- Timer setup (CLINT mtime)
- Platform-specific initialization
- Startup code

**Features**:
- Configurable baud rate
- Accurate millisecond timing
- Low-power idle mode (WFI)
- Minimal startup code

**Integration**:
```c
// Include in your main.c or link separately
#include "visionfive2_platform.c"
```

## Creating Your Own Applications

### Basic Template

```c
#include "hpc_monitor.h"
#include "uart_protocol.h"

extern void platform_init(void);
extern void uart_init(uint32_t baudrate);
extern uint64_t get_uptime_ms(void);

int main(void) {
    hpc_monitor_ctx_t monitor;

    // Initialize platform
    platform_init();
    uart_init(115200);

    // Initialize monitor
    hpc_monitor_init(&monitor);
    hpc_monitor_start(&monitor);

    // Your application code here
    while (1) {
        // Do work
        your_application_code();

        // Monitor samples automatically via timer
        // or manually:
        // hpc_monitor_sample(&monitor);
    }

    return 0;
}
```

### Integration with Existing Code

The HPC monitor runs asynchronously and can be integrated into existing applications:

```c
// In your initialization
hpc_monitor_ctx_t g_monitor;
hpc_monitor_init(&g_monitor);
hpc_monitor_start(&g_monitor);

// In your main loop or timer ISR
void system_tick_handler(void) {
    static uint32_t tick_count = 0;

    tick_count++;
    if (tick_count >= 100) {  // Sample every 100ms
        hpc_monitor_sample(&g_monitor);

        perf_metrics_t metrics;
        hpc_calculate_metrics(&g_monitor, &metrics);

        uart_send_perf_data(&g_monitor.current, sequence++);
        uart_send_metrics(&metrics, sequence++);

        tick_count = 0;
    }
}
```

### Custom Event Configuration

To monitor different events:

```c
void configure_custom_events(void) {
    // Configure specific events of interest
    configure_hpm_event(3, EVENT_L1_ICACHE_MISS);
    configure_hpm_event(4, EVENT_L1_DCACHE_MISS);
    configure_hpm_event(5, EVENT_BRANCH_MISPREDICTED);
    configure_hpm_event(6, EVENT_TLB_MISS);
    // ... configure up to 29 counters on U74
}
```

## Platform-Specific Implementations

### For Other Platforms

To port to a new platform, implement these functions:

```c
void platform_init(void);         // Initialize clocks, peripherals
void uart_init(uint32_t baudrate); // Setup UART
void uart_putchar(uint8_t ch);    // Send single byte
void timer_init(void);            // Initialize timer
uint64_t get_uptime_ms(void);     // Get millisecond timestamp
void delay_ms(uint32_t ms);       // Delay function
```

### Memory Map Configuration

Update the linker script for your platform:

```ld
MEMORY
{
    RAM (rwx) : ORIGIN = 0x80000000, LENGTH = 256M
    /* Adjust ORIGIN and LENGTH for your board */
}
```

## Visualization Examples

### Analyzing Different Workloads

1. **CPU-bound code**:
   - Expected: IPC > 1.5, low cache misses
   - If seeing low IPC: Check for dependency chains

2. **Memory-intensive code**:
   - Expected: High D-cache miss rate
   - Optimization: Improve data locality

3. **Branch-heavy code**:
   - Expected: High branch miss rate
   - Optimization: Make branches more predictable

### Interpreting Results

**Good Performance**:
```
IPC: 1.5+
I-Cache Miss: < 1%
D-Cache Miss: < 5%
Branch Miss: < 5%
```

**Memory Bottleneck**:
```
IPC: 0.5-0.8
D-Cache Miss: > 15%
Cache Stalls: > 25%
```

**Branch Bottleneck**:
```
Branch Miss: > 15%
Pipeline Flushes: High
```

## Troubleshooting Examples

### No Performance Data

Check:
1. UART connections (TX/RX not swapped)
2. Baud rate matches (115200)
3. HPC counters supported on your platform
4. Clock frequency correctly configured

### Unexpected Metrics

Verify:
- CPU frequency constant matches actual frequency
- Event IDs correct for your CPU model
- Counters not overflowing (use 64-bit)

### High Overhead

If monitoring affects performance:
- Increase sample rate (reduce frequency)
- Disable unnecessary counters
- Use DMA for UART (if available)

## Contributing Examples

To contribute new examples:

1. Create descriptive filename
2. Add comprehensive comments
3. Include expected output
4. Test on real hardware
5. Submit pull request

## Additional Resources

- [Firmware README](../firmware/README.md)
- [Desktop README](../desktop/README.md)
- [Architecture Documentation](../docs/ARCHITECTURE.md)
- [Hardware Setup Guide](../docs/HARDWARE_SETUP.md)
