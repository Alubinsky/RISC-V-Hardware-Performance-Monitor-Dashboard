# RISC-V HPC Monitor Firmware

This directory contains the bare-metal firmware for the RISC-V Hardware Performance Monitor.

## Overview

The firmware reads RISC-V Hardware Performance Counters (HPCs) and transmits performance data over UART. It's designed for RISC-V RV64 systems, specifically optimized for SiFive U74 cores (VisionFive 2).

## Architecture

### Components

1. **CSR Access Layer** (`riscv_csr.c/h`)
   - Low-level CSR read/write operations
   - Performance counter configuration
   - Event selector programming

2. **HPC Monitor** (`hpc_monitor.c/h`)
   - High-level monitoring interface
   - Performance snapshot collection
   - Metrics calculation (IPC, cache miss rates, etc.)

3. **UART Protocol** (`uart_protocol.c/h`)
   - Binary protocol with CRC16
   - Byte stuffing for framing
   - Multiple message types (data, metrics, status)

4. **Main Application** (`main.c`)
   - Initialization and main loop
   - Periodic sampling
   - Platform integration points

## Monitored Events

- **Cycle Counter**: Total CPU cycles
- **Instruction Retired**: Executed instructions
- **L1 I-Cache Misses**: Instruction cache misses
- **L1 D-Cache Misses**: Data cache misses
- **Branch Instructions**: Total branches
- **Branch Mispredictions**: Wrong predictions
- **Load/Store Instructions**: Memory operations
- **Load Stalls**: Pipeline stalls on loads
- **D-Cache Stalls**: Cache miss stalls
- **Multiply/Divide**: Arithmetic operations
- **TLB Misses**: Translation misses
- **Exceptions/Interrupts**: Trap events
- **Pipeline Flushes**: Control flow changes

## Building

### Prerequisites

- RISC-V GCC toolchain (`riscv64-unknown-elf-gcc`)
- Make

### Compilation

```bash
cd firmware
make
```

This produces:
- `build/hpc_monitor.elf` - ELF executable
- `build/hpc_monitor.bin` - Raw binary
- `build/hpc_monitor.hex` - Intel HEX format

### Platform Integration

The firmware requires platform-specific implementations:

1. **UART Driver** (in `main.c`):
   ```c
   void uart_init(uint32_t baudrate);
   void uart_putchar(uint8_t ch);
   ```

2. **Timer Driver**:
   ```c
   void timer_init(void);
   uint64_t get_uptime_ms(void);
   void delay_ms(uint32_t ms);
   ```

3. **Platform Init**:
   ```c
   void platform_init(void); // Clock, memory, peripheral setup
   ```

### Example for VisionFive 2

For VisionFive 2, you'll need to:
1. Configure U74 UART peripheral
2. Set up platform timer (CLINT mtime)
3. Adjust memory map in `linker/linker.ld`
4. Set correct CPU frequency in `get_uptime_ms()`

## UART Protocol

### Frame Format

```
[START] [HEADER] [PAYLOAD] [CRC16] [END]
```

- **START**: 0xAA
- **END**: 0x55
- **ESCAPE**: 0x5C (for byte stuffing)
- **Baud Rate**: 115200 (configurable)

### Message Types

1. **Performance Data** (0x01): Raw counter values
2. **Metrics** (0x02): Calculated metrics (IPC, miss rates)
3. **Status** (0x04): Monitor state and uptime
4. **Heartbeat** (0x06): Keep-alive

## Configuration

Edit `hpc_monitor.h`:
- `DEFAULT_SAMPLE_RATE_MS`: Sampling interval (default: 100ms)
- `MAX_HPC_COUNTERS`: Number of counters (default: 16)

## Memory Requirements

- **Code**: ~8KB
- **Data/BSS**: ~1KB
- **Stack**: 64KB (configurable in linker script)
- **Total**: ~73KB minimal footprint

## Zero-Overhead Profiling

The monitoring has minimal overhead:
- CSR reads: 1-2 cycles each
- No instrumentation required
- No function call overhead
- Sampling controlled by timer

## License

See LICENSE file in repository root.
