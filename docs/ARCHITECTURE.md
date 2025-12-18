# Architecture Overview

This document describes the architecture of the RISC-V Hardware Performance Monitor Dashboard.

## System Architecture

```
┌─────────────────────────────────────────────────────────────┐
│                    RISC-V Target System                     │
│  ┌──────────────────────────────────────────────────────┐   │
│  │              Application Code                        │   │
│  └──────────────────────────────────────────────────────┘   │
│                           │                                  │
│  ┌──────────────────────────────────────────────────────┐   │
│  │          HPC Monitor Firmware (Bare-metal)           │   │
│  │  ┌────────────┐  ┌─────────────┐  ┌──────────────┐  │   │
│  │  │ CSR Access │→ │ HPC Monitor │→ │UART Protocol │  │   │
│  │  └────────────┘  └─────────────┘  └──────────────┘  │   │
│  └──────────────────────────────────────────────────────┘   │
│                           │                                  │
│                      UART (115200)                           │
└─────────────────────────────────────────────────────────────┘
                             │
                    ┌────────┴────────┐
                    │   Serial Cable   │
                    └────────┬────────┘
                             │
┌─────────────────────────────────────────────────────────────┐
│                    Desktop Computer                         │
│  ┌──────────────────────────────────────────────────────┐   │
│  │         Desktop Visualization Application           │   │
│  │  ┌─────────────┐  ┌──────────────┐  ┌────────────┐  │   │
│  │  │Serial Reader│→ │Protocol      │→ │Visualizers │  │   │
│  │  │  (Thread)   │  │Decoder       │  │& Analysis  │  │   │
│  │  └─────────────┘  └──────────────┘  └────────────┘  │   │
│  │                                                       │   │
│  │  ┌─────────────────────────────────────────────────┐ │   │
│  │  │  Terminal UI  │  GUI Plots  │  Flame Graphs    │ │   │
│  │  └─────────────────────────────────────────────────┘ │   │
│  └──────────────────────────────────────────────────────┘   │
└─────────────────────────────────────────────────────────────┘
```

## Firmware Components

### 1. CSR Access Layer (`riscv_csr.c/h`)

**Purpose**: Low-level access to RISC-V Control and Status Registers

**Key Functions**:
- `read_cycle_counter()`: Read MCYCLE CSR
- `read_instret_counter()`: Read MINSTRET CSR
- `read_hpm_counter(n)`: Read MHPMCOUNTER[n]
- `configure_hpm_event(n, event)`: Configure event selector

**Implementation Details**:
- Uses inline assembly for CSR access
- Zero-overhead macros for performance
- Supports counters 3-31 (standard RISC-V)

### 2. HPC Monitor (`hpc_monitor.c/h`)

**Purpose**: High-level performance monitoring interface

**Key Structures**:
```c
typedef struct {
    uint64_t cycles;
    uint64_t instructions;
    uint64_t l1_icache_misses;
    uint64_t l1_dcache_misses;
    // ... 14 more counters
} perf_snapshot_t;

typedef struct {
    float ipc;
    float l1_icache_miss_rate;
    float l1_dcache_miss_rate;
    // ... more derived metrics
} perf_metrics_t;
```

**Key Functions**:
- `hpc_monitor_init()`: Initialize context
- `hpc_monitor_start()`: Start monitoring
- `hpc_monitor_sample()`: Take snapshot
- `hpc_calculate_metrics()`: Compute derived metrics

### 3. UART Protocol (`uart_protocol.c/h`)

**Purpose**: Serialize and transmit performance data

**Protocol Format**:
```
[START:1] [HEADER:9] [PAYLOAD:N] [CRC16:2] [END:1]
```

**Message Types**:
- 0x01: Performance Data (raw counters)
- 0x02: Metrics (calculated values)
- 0x04: Status
- 0x06: Heartbeat

**Features**:
- CRC16-CCITT for integrity
- Byte stuffing for framing
- Versioned protocol

### 4. Main Application (`main.c`)

**Purpose**: Application entry point and control loop

**Flow**:
1. Platform initialization
2. UART setup (115200 baud)
3. Timer initialization
4. HPC monitor start
5. Main loop:
   - Sample at configured rate (default: 100ms)
   - Calculate metrics
   - Transmit via UART
   - Send periodic heartbeats

## Desktop Application Components

### 1. Protocol Decoder (`protocol.py`)

**Purpose**: Parse binary UART protocol

**Classes**:
- `MessageType`: Enum for message types
- `PerfDataMessage`: Performance counter data
- `MetricsMessage`: Calculated metrics
- `ProtocolDecoder`: Main decoder class

**Key Features**:
- Stateful byte stuffing decoder
- CRC16 validation
- Automatic message type dispatch

### 2. Serial Reader (`serial_reader.py`)

**Purpose**: Threaded serial port communication

**Design**:
- Separate thread for I/O (non-blocking)
- Message queue for inter-thread communication
- Callback support for real-time processing

**Thread Safety**:
- Uses Python `queue.Queue` (thread-safe)
- Clean shutdown protocol
- Exception handling in read loop

### 3. Visualizers (`visualizer.py`)

#### PerformanceVisualizer
- Matplotlib-based real-time plotting
- 6 subplots:
  1. IPC over time
  2. Cache miss rates
  3. Branch prediction
  4. Pipeline stalls
  5. Instruction throughput
  6. Memory operations
- Circular buffers for history (default: 500 samples)

#### HeatmapVisualizer
- Plotly-based interactive heatmap
- Normalized visualization
- Time-series of all metrics
- Export to HTML

### 4. Bottleneck Analysis (`flamegraph.py`)

#### BottleneckAnalyzer
**Algorithm**:
1. Calculate cycle impact per bottleneck category
2. Weight by architectural assumptions:
   - I-cache miss: ~100 cycle penalty
   - Branch mispredict: ~10 cycle penalty
   - D-cache stall: direct from counter
3. Normalize to percentage of total cycles

**Categories**:
- Instruction fetch (I-cache)
- Data cache (D-cache)
- Branch prediction
- Load stalls
- Execution efficiency
- Memory subsystem

#### FlameGraphGenerator
**Visualizations**:
1. Sunburst chart (hierarchical flame graph)
2. Waterfall chart (cumulative impact)
3. Horizontal bar chart (comparative view)

### 5. Main Application (`main.py`)

**Modes**:

1. **Terminal Mode**:
   - Rich text UI
   - Live updating tables
   - Color-coded status
   - Minimal CPU usage

2. **GUI Mode**:
   - Matplotlib plots
   - Real-time updates
   - Visual analytics
   - Higher resource usage

**Data Flow**:
```
Serial → Decoder → Callback → {Visualizer, Analyzer} → Display
```

## Performance Considerations

### Firmware Overhead

**Per Sample**:
- CSR reads: 17 counters × 2 cycles = ~34 cycles
- Data structure updates: ~50 cycles
- UART transmission: Asynchronous (no blocking)
- **Total overhead**: < 100 cycles per sample

**At 100ms sample rate on 1GHz CPU**:
- 100M cycles per sample
- Overhead: 100 / 100M = 0.0001% (negligible)

### Desktop Application

**CPU Usage**:
- Terminal mode: ~5% (periodic updates)
- GUI mode: ~15% (matplotlib rendering)

**Memory Usage**:
- Buffers: ~500 samples × 17 counters × 8 bytes = ~68KB
- Matplotlib: ~50-100MB (GUI mode)
- Total: < 150MB

## Communication Protocol

### Frame Structure

```
┌──────┬─────────┬────────┬──────────┬────────┬────────┬─────┐
│START │ VERSION │MSG_TYPE│  LENGTH  │SEQUENCE│PAYLOAD │ CRC │END│
│ 0xAA │   0x01  │  0x01  │  2 bytes │4 bytes │N bytes │2 by│0x55│
└──────┴─────────┴────────┴──────────┴────────┴────────┴─────┘
```

### Byte Stuffing

Special bytes in payload/CRC are escaped:
- `0xAA` → `0x5C 0x8A`
- `0x55` → `0x5C 0x75`
- `0x5C` → `0x5C 0x7C`

### Bandwidth

**Per sample** (at 100ms rate):
- Performance data: ~145 bytes
- Metrics: ~65 bytes
- Total: ~210 bytes/sample

**Throughput**:
- 210 bytes/sample × 10 samples/sec = 2.1 KB/s
- At 115200 baud: ~11.5 KB/s available
- **Utilization**: ~18% (comfortable margin)

## Extensibility

### Adding New Events

1. **Firmware**:
   - Add event ID to `riscv_csr.h`
   - Configure in `hpc_monitor_configure_events()`
   - Add field to `perf_snapshot_t`
   - Update `hpc_monitor_sample()`

2. **Desktop**:
   - Add field to `PerfDataMessage`
   - Update struct format in `_decode_perf_data()`
   - Add visualization if needed

### Adding New Visualizations

1. Create new class inheriting visualization base
2. Implement `add_data()` method
3. Implement rendering method
4. Add to main application callback

### Supporting New Platforms

1. **Firmware**:
   - Implement platform-specific functions in `main.c`
   - Adjust linker script for memory map
   - Configure UART peripheral
   - Set CPU frequency constant

2. **No desktop changes needed** (platform-agnostic)

## Future Enhancements

### Planned Features

1. **Per-function profiling**: PC sampling support
2. **Multi-core monitoring**: Track all cores simultaneously
3. **Energy profiling**: Integrate power measurements
4. **ML-based bottleneck prediction**: Predict performance issues
5. **Web-based dashboard**: Browser UI with WebSocket
6. **Historical comparison**: Compare runs side-by-side

### Optimization Opportunities

1. **Compression**: Compress data before UART transmission
2. **Adaptive sampling**: Variable rate based on activity
3. **Binary protocol v2**: More efficient encoding
4. **DMA**: Use DMA for UART (reduce CPU overhead further)

## Security Considerations

### Current Implementation
- No authentication (bare-metal, local connection)
- No encryption (serial cable assumed secure)
- CRC for integrity only (not security)

### Production Deployment
Consider adding:
- HMAC for authentication
- AES for encryption
- Secure boot for firmware integrity
- Access control on desktop side

## Testing Strategy

### Firmware Testing
- Unit tests for CSR access (on simulator)
- Integration tests on real hardware
- Stress testing with high sample rates
- Validation against known workloads

### Desktop Testing
- Unit tests for protocol decoder
- Mock serial data for UI testing
- Performance testing with large datasets
- Cross-platform validation

## License

See LICENSE file in repository root.
