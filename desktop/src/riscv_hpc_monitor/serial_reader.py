"""
Serial port reader for RISC-V HPC Monitor
"""

import serial
import threading
import queue
from typing import Callable, Optional
from .protocol import ProtocolDecoder


class SerialReader:
    """Threaded serial port reader"""

    def __init__(self, port: str, baudrate: int = 115200, callback: Optional[Callable] = None):
        """
        Initialize serial reader

        Args:
            port: Serial port device (e.g., '/dev/ttyUSB0' or 'COM3')
            baudrate: Baud rate (default: 115200)
            callback: Callback function for received messages
        """
        self.port = port
        self.baudrate = baudrate
        self.callback = callback
        self.decoder = ProtocolDecoder()
        self.serial_port = None
        self.running = False
        self.thread = None
        self.message_queue = queue.Queue()

    def connect(self) -> bool:
        """Connect to serial port"""
        try:
            self.serial_port = serial.Serial(
                port=self.port,
                baudrate=self.baudrate,
                bytesize=serial.EIGHTBITS,
                parity=serial.PARITY_NONE,
                stopbits=serial.STOPBITS_ONE,
                timeout=1.0
            )
            return True
        except serial.SerialException as e:
            print(f"Failed to connect to {self.port}: {e}")
            return False

    def disconnect(self):
        """Disconnect from serial port"""
        self.stop()
        if self.serial_port and self.serial_port.is_open:
            self.serial_port.close()
            self.serial_port = None

    def start(self):
        """Start reading thread"""
        if not self.serial_port or not self.serial_port.is_open:
            raise RuntimeError("Serial port not connected")

        self.running = True
        self.thread = threading.Thread(target=self._read_loop, daemon=True)
        self.thread.start()

    def stop(self):
        """Stop reading thread"""
        self.running = False
        if self.thread:
            self.thread.join(timeout=2.0)
            self.thread = None

    def _read_loop(self):
        """Main read loop (runs in thread)"""
        while self.running:
            try:
                if self.serial_port.in_waiting > 0:
                    data = self.serial_port.read(self.serial_port.in_waiting)
                    messages = self.decoder.feed_data(data)

                    for msg in messages:
                        self.message_queue.put(msg)
                        if self.callback:
                            self.callback(msg)
            except serial.SerialException as e:
                print(f"Serial read error: {e}")
                break
            except Exception as e:
                print(f"Unexpected error in read loop: {e}")

    def get_message(self, timeout: Optional[float] = None):
        """Get next message from queue (blocking)"""
        try:
            return self.message_queue.get(timeout=timeout)
        except queue.Empty:
            return None

    def get_messages(self) -> list:
        """Get all pending messages (non-blocking)"""
        messages = []
        while not self.message_queue.empty():
            try:
                messages.append(self.message_queue.get_nowait())
            except queue.Empty:
                break
        return messages

    @staticmethod
    def list_ports():
        """List available serial ports"""
        import serial.tools.list_ports
        return [port.device for port in serial.tools.list_ports.comports()]
