# RISC-V HPC Monitor - Desktop Application

Real-time performance visualization for RISC-V hardware performance counters.

## Features

- **Real-time Monitoring**: Live performance metrics from RISC-V systems
- **Multiple Visualization Modes**:
  - Terminal UI with rich text display
  - GUI mode with matplotlib plots
  - Interactive heatmaps (Plotly)
  - Flame graphs for bottleneck analysis
- **Comprehensive Metrics**:
  - Instructions per cycle (IPC)
  - Cache miss rates (I-cache, D-cache)
  - Branch prediction accuracy
  - Pipeline stall analysis
  - Memory operation throughput
- **Bottleneck Detection**: Automatic identification of performance bottlenecks
- **Data Export**: Save visualizations as PNG/HTML files

## Installation

### Prerequisites

- Python 3.8 or higher
- pip package manager

### Install from source

```bash
cd desktop
pip install -e .
```

### Install dependencies only

```bash
pip install -r requirements.txt
```

## Usage

### List available serial ports

```bash
riscv-hpc-monitor --list-ports
```

### Terminal mode (default)

```bash
riscv-hpc-monitor --port /dev/ttyUSB0
```

Features:
- Live updating metrics table
- Bottleneck analysis
- Color-coded status indicators
- Minimal resource usage

### GUI mode

```bash
riscv-hpc-monitor --port /dev/ttyUSB0 --gui
```

Features:
- Real-time plots (6 charts)
- IPC trends
- Cache miss rates
- Branch prediction accuracy
- Pipeline stalls
- Instruction throughput
- Memory operations

### Custom baud rate

```bash
riscv-hpc-monitor --port /dev/ttyUSB0 --baudrate 230400
```

### Example: Monitor VisionFive 2

```bash
# Linux
riscv-hpc-monitor --port /dev/ttyUSB0 --gui

# macOS
riscv-hpc-monitor --port /dev/cu.usbserial-0001 --gui

# Windows
riscv-hpc-monitor --port COM3 --gui
```

## Output Files

When you stop the monitor (Ctrl+C), it automatically saves:

1. **Heatmap**: `heatmap_YYYYMMDD_HHMMSS.html`
   - Interactive performance metrics over time
   - Normalized visualization
   - Hover for details

2. **Flame Graph**: `analysis_YYYYMMDD_HHMMSS_flamegraph.html`
   - Sunburst chart of bottlenecks
   - Hierarchical performance impact

3. **Waterfall Chart**: `analysis_YYYYMMDD_HHMMSS_waterfall.html`
   - Cumulative bottleneck impact
   - Sequential analysis

4. **Bar Chart**: `analysis_YYYYMMDD_HHMMSS_bars.html`
   - Comparative bottleneck breakdown
   - Color-coded severity

5. **Performance Plots** (GUI mode): `performance_YYYYMMDD_HHMMSS.png`
   - All 6 charts saved as high-res image

## Performance Metrics Explained

### Instructions Per Cycle (IPC)
- Measures execution efficiency
- **Excellent**: > 1.5
- **Good**: 1.0 - 1.5
- **Fair**: 0.5 - 1.0
- **Poor**: < 0.5

### Cache Miss Rates
- **I-Cache**: Instruction fetch misses
  - **Good**: < 1%
  - **Fair**: 1-5%
  - **Poor**: > 5%
- **D-Cache**: Data access misses
  - **Good**: < 5%
  - **Fair**: 5-15%
  - **Poor**: > 15%

### Branch Prediction
- Measures branch misprediction rate
- **Good**: < 5%
- **Fair**: 5-15%
- **Poor**: > 15%

### Pipeline Stalls
- **Load Stalls**: Pipeline waits for loads
- **Cache Stalls**: Pipeline waits for cache
- **Good**: < 10%
- **Fair**: 10-25%
- **Poor**: > 25%

## Bottleneck Categories

The analyzer identifies six main bottleneck categories:

1. **Instruction Fetch**: I-cache misses impacting fetch
2. **Data Cache**: D-cache misses and stalls
3. **Branch Prediction**: Mispredictions causing flushes
4. **Load Stalls**: Load-use hazards
5. **Execution**: Sub-optimal IPC
6. **Memory**: Combined memory subsystem issues

## Architecture

```
riscv_hpc_monitor/
├── protocol.py         # UART protocol decoder
├── serial_reader.py    # Threaded serial communication
├── visualizer.py       # Real-time matplotlib plots
├── flamegraph.py       # Bottleneck analysis & flame graphs
└── main.py            # Main application
```

## Troubleshooting

### Serial port permission denied (Linux)

```bash
sudo usermod -a -G dialout $USER
# Log out and back in
```

Or run with sudo (not recommended):
```bash
sudo riscv-hpc-monitor --port /dev/ttyUSB0
```

### No data received

1. Check baud rate matches firmware (default: 115200)
2. Verify correct serial port
3. Check UART connections (TX, RX, GND)
4. Ensure firmware is running on target

### Import errors

```bash
pip install --upgrade -r requirements.txt
```

### GUI not working

Try terminal mode instead:
```bash
riscv-hpc-monitor --port /dev/ttyUSB0
# Without --gui flag
```

## Development

### Running tests

```bash
python -m pytest tests/
```

### Code structure

- **protocol.py**: Binary protocol parsing with CRC16 validation
- **serial_reader.py**: Non-blocking serial I/O with threading
- **visualizer.py**: Matplotlib-based real-time plotting
- **flamegraph.py**: Plotly-based interactive visualizations
- **main.py**: Application logic and CLI

## Performance Tips

- Terminal mode uses less CPU than GUI mode
- Increase sample rate on firmware for more detailed analysis
- Use GUI mode for development, terminal for production
- Export visualizations for offline analysis

## License

See LICENSE file in repository root.
