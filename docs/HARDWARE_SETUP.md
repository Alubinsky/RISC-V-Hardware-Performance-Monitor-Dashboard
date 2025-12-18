# Hardware Setup Guide

This guide covers hardware setup for the RISC-V HPC Monitor on various platforms.

## Supported Platforms

### Primary Target: VisionFive 2 (SiFive U74)

- CPU: Quad-core SiFive U74 (RV64GC)
- HPCs: 29 programmable counters
- UART: Multiple UARTs available
- Recommended: UART0 for debug, UART1 for HPC data

### Other Supported Platforms

- SiFive HiFive Unmatched (U74)
- SiFive HiFive Unleashed (U54)
- QEMU RISC-V virt machine (limited HPC support)
- Any RISC-V RV64 system with HPCs

## VisionFive 2 Setup

### Hardware Connections

#### UART Connection

1. **Locate UART pins** on 40-pin GPIO header:
   ```
   Pin 8  (GPIO14): UART0 TX
   Pin 10 (GPIO15): UART0 RX
   Pin 6  (GND):    Ground
   ```

2. **USB-to-UART adapter**:
   - Connect TX (board) → RX (adapter)
   - Connect RX (board) → TX (adapter)
   - Connect GND → GND

3. **Recommended adapters**:
   - FTDI FT232RL
   - CP2102
   - CH340G

#### Power

- USB-C power supply: 5V 3A minimum
- Or use GPIO header: 5V pin

### Software Configuration

#### 1. Toolchain Installation

```bash
# Ubuntu/Debian
sudo apt install gcc-riscv64-unknown-elf

# Fedora
sudo dnf install riscv64-gnu-toolchain

# macOS (Homebrew)
brew tap riscv/riscv
brew install riscv-tools

# Build from source
git clone https://github.com/riscv/riscv-gnu-toolchain
cd riscv-gnu-toolchain
./configure --prefix=/opt/riscv --with-arch=rv64gc --with-abi=lp64d
make -j$(nproc)
export PATH=/opt/riscv/bin:$PATH
```

#### 2. Build Firmware

```bash
cd firmware
make clean
make
```

Output:
- `build/hpc_monitor.elf`
- `build/hpc_monitor.bin`

#### 3. Flash Firmware

**Method 1: U-Boot (recommended)**

```bash
# Load via UART/TFTP/SD
# In U-Boot console:
load mmc 0:1 0x80000000 hpc_monitor.bin
go 0x80000000
```

**Method 2: OpenSBI + U-Boot**

```bash
# Chain load after OpenSBI
# Adjust memory addresses for your setup
```

**Method 3: JTAG**

```bash
# Using OpenOCD
openocd -f interface/ftdi/olimex-arm-usb-tiny-h.cfg \
        -f target/riscv64.cfg \
        -c "init" \
        -c "halt" \
        -c "load_image build/hpc_monitor.elf" \
        -c "resume 0x80000000" \
        -c "exit"
```

### UART Configuration

Edit `main.c` for VisionFive 2 UART:

```c
#define UART_BASE 0x10000000  // Adjust for your UART

void uart_putchar(uint8_t ch) {
    volatile uint8_t *uart_tx = (volatile uint8_t*)UART_BASE;
    while ((*uart_tx & 0x20) == 0);  // Wait for TX ready
    *uart_tx = ch;
}

void uart_init(uint32_t baudrate) {
    // Configure UART peripheral
    // Clock division, etc.
    // Platform-specific
}
```

### Memory Map

VisionFive 2 default linker script values:

```ld
MEMORY
{
    RAM (rwx) : ORIGIN = 0x80000000, LENGTH = 8G
}
```

Adjust in `firmware/linker/linker.ld` if needed.

## SiFive HiFive Unmatched

### Hardware Connections

- **UART**: Built-in USB-UART on microUSB port
- **Device**: `/dev/ttyUSB0` (Linux)

### Build Configuration

```bash
cd firmware
# Use same Makefile, no changes needed
make
```

### Flash

```bash
# Via SPI flash
# Or load via U-Boot like VisionFive 2
```

## QEMU Testing

### Setup

```bash
# Build firmware
cd firmware
make

# Run in QEMU
qemu-system-riscv64 \
    -machine virt \
    -cpu rv64 \
    -m 256M \
    -nographic \
    -bios none \
    -kernel build/hpc_monitor.elf \
    -serial stdio \
    -serial pty
```

**Note**: QEMU has limited HPC support. Counters may read zero.

### Simulated Data Mode

For testing without hardware, modify `main.c`:

```c
#ifdef SIMULATE_DATA
// Generate fake data for testing
ctx->current.cycles += 1000000;
ctx->current.instructions += 800000;
// etc.
#endif
```

Build with:
```bash
make CFLAGS="-DSIMULATE_DATA"
```

## Desktop Computer Setup

### Linux

#### Install Python dependencies

```bash
cd desktop
pip install -r requirements.txt
```

#### Serial port permissions

```bash
# Add user to dialout group
sudo usermod -a -G dialout $USER

# Log out and back in, then verify
groups | grep dialout

# Or use udev rules
sudo tee /etc/udev/rules.d/99-serial.rules <<EOF
SUBSYSTEM=="tty", GROUP="dialout", MODE="0660"
EOF
sudo udevadm control --reload-rules
```

#### Find serial port

```bash
# List ports
ls /dev/ttyUSB* /dev/ttyACM*

# Or use dmesg
dmesg | grep tty

# Or use the monitor tool
riscv-hpc-monitor --list-ports
```

### macOS

#### Install dependencies

```bash
cd desktop
pip3 install -r requirements.txt
```

#### Find serial port

```bash
ls /dev/cu.usb*

# Or
riscv-hpc-monitor --list-ports
```

**Typical names**:
- `/dev/cu.usbserial-XXXXXXXX` (FTDI)
- `/dev/cu.SLAB_USBtoUART` (CP2102)

### Windows

#### Install dependencies

```bash
pip install -r requirements.txt
```

#### Install USB drivers

- **FTDI**: https://ftdichip.com/drivers/vcp-drivers/
- **CP2102**: https://www.silabs.com/developers/usb-to-uart-bridge-vcp-drivers
- **CH340**: http://www.wch-ic.com/downloads/CH341SER_EXE.html

#### Find COM port

```
Device Manager → Ports (COM & LPT)
```

Look for "USB Serial Port (COM3)" or similar.

```bash
riscv-hpc-monitor --port COM3
```

## Wiring Diagram

### USB-to-UART Connection

```
VisionFive 2              USB-to-UART Adapter
┌─────────────┐          ┌──────────────┐
│             │          │              │
│  Pin 8 (TX) ├─────────→│ RX           │
│             │          │              │
│  Pin 10(RX) │←─────────┤ TX           │
│             │          │              │
│  Pin 6(GND) ├─────────→│ GND          │
│             │          │              │
└─────────────┘          └──────┬───────┘
                                │
                                │ USB Cable
                                │
                         ┌──────┴───────┐
                         │   Computer   │
                         └──────────────┘
```

### JTAG Connection (Optional)

For development and debugging:

```
VisionFive 2 JTAG Header          JTAG Adapter
┌─────────────┐                  ┌──────────────┐
│ TDI         ├─────────────────→│ TDI          │
│ TDO         │←─────────────────┤ TDO          │
│ TCK         ├─────────────────→│ TCK          │
│ TMS         ├─────────────────→│ TMS          │
│ TRST        ├─────────────────→│ TRST         │
│ GND         ├─────────────────→│ GND          │
└─────────────┘                  └──────────────┘
```

## Troubleshooting

### No data received

**Check**:
1. UART wiring (TX/RX swapped?)
2. Baud rate matches (115200)
3. Ground connection
4. Firmware running (power LED on?)
5. Correct serial port

**Test**:
```bash
# Monitor raw serial data
screen /dev/ttyUSB0 115200

# Or
minicom -D /dev/ttyUSB0 -b 115200
```

You should see binary data (with `0xAA` start bytes).

### Permission denied

```bash
# Linux
sudo chmod 666 /dev/ttyUSB0

# Better: add to group (permanent)
sudo usermod -a -G dialout $USER
```

### Firmware doesn't run

**Check**:
1. Memory addresses in linker script
2. UART base address correct
3. Clock/PLL configuration
4. Boot mode (JTAG/Flash/SD)

**Debug**:
```bash
# Use JTAG debugger
riscv64-unknown-elf-gdb build/hpc_monitor.elf
(gdb) target remote localhost:3333
(gdb) load
(gdb) continue
```

### Garbage data

**Possible causes**:
1. Wrong baud rate
2. Electrical noise
3. Bad cable/connections
4. Flow control mismatch

**Solutions**:
- Use shielded cable
- Add ferrite beads
- Reduce cable length
- Check ground connection

## Performance Validation

### Expected Results

On VisionFive 2 running idle loop:

- **IPC**: ~0.5-1.0
- **I-cache miss**: < 1%
- **D-cache miss**: < 5%
- **Branch miss**: < 5%

On VisionFive 2 running compute workload:

- **IPC**: 1.0-1.5
- **I-cache miss**: 1-3%
- **D-cache miss**: 5-15%
- **Branch miss**: 5-10%

### Calibration

To calibrate timing:

1. Measure CPU frequency:
   ```bash
   # Linux on target
   cat /sys/devices/system/cpu/cpu0/cpufreq/cpuinfo_cur_freq
   ```

2. Update in `main.c`:
   ```c
   static const uint64_t CPU_FREQ_MHZ = 1500; // Set to actual MHz
   ```

3. Rebuild and reflash

## Bill of Materials

### Minimal Setup

| Item | Quantity | Est. Cost |
|------|----------|-----------|
| VisionFive 2 board | 1 | $60 |
| USB-to-UART adapter | 1 | $5 |
| USB-C power supply (5V/3A) | 1 | $10 |
| Jumper wires (F-F) | 3 | $2 |
| **Total** | | **$77** |

### Development Setup

Add:
- JTAG debugger (e.g., Olimex ARM-USB-TINY-H): $60
- Logic analyzer (optional): $10-100
- Oscilloscope (optional): $50-500

## Safety Notes

- **DO NOT** connect 5V to 3.3V pins
- **DO NOT** hot-plug UART while powered
- Use **ESD protection** when handling board
- Check **polarity** before powering
- Avoid **shorting** GPIO pins

## Next Steps

After hardware setup:
1. Build and flash firmware
2. Connect serial cable
3. Run desktop application
4. Verify data reception
5. Start monitoring your application

See [QUICK_START.md](QUICK_START.md) for usage examples.
