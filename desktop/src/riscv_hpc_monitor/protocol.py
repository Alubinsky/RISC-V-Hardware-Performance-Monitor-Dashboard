"""
UART protocol decoder for HPC monitor data
"""

import struct
from enum import IntEnum
from dataclasses import dataclass
from typing import Optional, List


class MessageType(IntEnum):
    """Message type identifiers"""
    PERF_DATA = 0x01
    METRICS = 0x02
    CONFIG = 0x03
    STATUS = 0x04
    ERROR = 0x05
    HEARTBEAT = 0x06


@dataclass
class MessageHeader:
    """Message header structure"""
    start_byte: int
    version: int
    msg_type: MessageType
    length: int
    sequence: int


@dataclass
class PerfDataMessage:
    """Performance data message"""
    timestamp_ms: int
    cycles: int
    instructions: int
    l1_icache_misses: int
    l1_dcache_misses: int
    branches: int
    branch_misses: int
    loads: int
    stores: int
    load_stalls: int
    dcache_stalls: int
    multiplies: int
    divides: int
    tlb_misses: int
    exceptions: int
    interrupts: int
    pipeline_flushes: int


@dataclass
class MetricsMessage:
    """Calculated metrics message"""
    timestamp_ms: int
    ipc: float
    l1_icache_miss_rate: float
    l1_dcache_miss_rate: float
    branch_miss_rate: float
    load_stall_rate: float
    dcache_stall_rate: float
    cycles_delta: int
    instructions_delta: int


@dataclass
class StatusMessage:
    """Status message"""
    monitor_state: int
    sample_count: int
    uptime_ms: int


class ProtocolDecoder:
    """Decoder for UART protocol"""

    FRAME_START = 0xAA
    FRAME_END = 0x55
    FRAME_ESCAPE = 0x5C
    PROTOCOL_VERSION = 1

    def __init__(self):
        self.rx_buffer = bytearray()
        self.in_escape = False

    def calculate_crc16(self, data: bytes) -> int:
        """Calculate CRC16-CCITT"""
        crc = 0xFFFF

        for byte in data:
            crc ^= byte << 8

            for _ in range(8):
                if crc & 0x8000:
                    crc = (crc << 1) ^ 0x1021
                else:
                    crc <<= 1

                crc &= 0xFFFF

        return crc

    def unescape_byte(self, byte: int) -> Optional[int]:
        """Unescape byte stuffing"""
        if byte == self.FRAME_ESCAPE:
            self.in_escape = True
            return None
        elif self.in_escape:
            self.in_escape = False
            return byte ^ 0x20
        else:
            return byte

    def decode_frame(self, frame_data: bytes):
        """Decode a complete frame"""
        if len(frame_data) < 11:  # Minimum: header(9) + crc(2)
            return None

        # Parse header
        try:
            header_data = frame_data[:9]
            start, version, msg_type, length, sequence = struct.unpack('<BBHHI', header_data)

            header = MessageHeader(
                start_byte=start,
                version=version,
                msg_type=MessageType(msg_type),
                length=length,
                sequence=sequence
            )

            # Extract payload and CRC
            payload = frame_data[9:9+length]
            crc_received = struct.unpack('<H', frame_data[9+length:11+length])[0]

            # Verify CRC
            crc_calculated = self.calculate_crc16(frame_data[:9+length])
            if crc_calculated != crc_received:
                print(f"CRC mismatch: expected {crc_calculated:04x}, got {crc_received:04x}")
                return None

            # Decode based on message type
            if header.msg_type == MessageType.PERF_DATA:
                return self._decode_perf_data(payload)
            elif header.msg_type == MessageType.METRICS:
                return self._decode_metrics(payload)
            elif header.msg_type == MessageType.STATUS:
                return self._decode_status(payload)
            elif header.msg_type == MessageType.HEARTBEAT:
                return {'type': 'heartbeat', 'sequence': header.sequence}

        except Exception as e:
            print(f"Decode error: {e}")
            return None

    def _decode_perf_data(self, payload: bytes) -> Optional[dict]:
        """Decode performance data message"""
        if len(payload) != 136:  # 17 * 8 bytes
            return None

        data = struct.unpack('<17Q', payload)
        return {
            'type': 'perf_data',
            'data': PerfDataMessage(
                timestamp_ms=data[0],
                cycles=data[1],
                instructions=data[2],
                l1_icache_misses=data[3],
                l1_dcache_misses=data[4],
                branches=data[5],
                branch_misses=data[6],
                loads=data[7],
                stores=data[8],
                load_stalls=data[9],
                dcache_stalls=data[10],
                multiplies=data[11],
                divides=data[12],
                tlb_misses=data[13],
                exceptions=data[14],
                interrupts=data[15],
                pipeline_flushes=data[16]
            )
        }

    def _decode_metrics(self, payload: bytes) -> Optional[dict]:
        """Decode metrics message"""
        if len(payload) != 56:  # 8 + 6*4 + 2*8
            return None

        data = struct.unpack('<Q6f2Q', payload)
        return {
            'type': 'metrics',
            'data': MetricsMessage(
                timestamp_ms=data[0],
                ipc=data[1],
                l1_icache_miss_rate=data[2],
                l1_dcache_miss_rate=data[3],
                branch_miss_rate=data[4],
                load_stall_rate=data[5],
                dcache_stall_rate=data[6],
                cycles_delta=data[7],
                instructions_delta=data[8]
            )
        }

    def _decode_status(self, payload: bytes) -> Optional[dict]:
        """Decode status message"""
        if len(payload) != 9:
            return None

        state, sample_count, uptime = struct.unpack('<BII', payload)
        return {
            'type': 'status',
            'data': StatusMessage(
                monitor_state=state,
                sample_count=sample_count,
                uptime_ms=uptime
            )
        }

    def feed_data(self, data: bytes) -> List:
        """Feed raw data and return decoded messages"""
        messages = []

        for byte in data:
            if byte == self.FRAME_START:
                # Start of new frame
                self.rx_buffer = bytearray([byte])
            elif byte == self.FRAME_END:
                # End of frame
                if self.rx_buffer:
                    # Unescape buffer
                    unescaped = bytearray()
                    self.in_escape = False

                    for b in self.rx_buffer:
                        unesc = self.unescape_byte(b)
                        if unesc is not None:
                            unescaped.append(unesc)

                    # Decode frame
                    msg = self.decode_frame(bytes(unescaped))
                    if msg:
                        messages.append(msg)

                self.rx_buffer = bytearray()
            else:
                # Accumulate data
                if self.rx_buffer:
                    self.rx_buffer.append(byte)

        return messages
