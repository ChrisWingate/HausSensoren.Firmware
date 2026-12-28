#!/usr/bin/env python3

import argparse
import hashlib
import struct
import sys
import time
import zlib
from pathlib import Path

try:
    import serial
except ImportError:
    print("pyserial is required: pip install pyserial", file=sys.stderr)
    sys.exit(2)


MAGIC = b"\xA5\x5A"
VERSION = 1
OP_BEGIN = 0x01
OP_DATA = 0x02
OP_COMMIT = 0x03
OP_ABORT = 0x04
OP_ACK = 0x10
MAX_IMAGE_SIZE = 0x330000
MAX_PAYLOAD_SIZE = 256
NODE_ID_SIZE = 32
ERROR_NAMES = {
    0: "ok",
    1: "invalid_frame",
    2: "wrong_node",
    3: "invalid_size",
    4: "invalid_version",
    5: "hash_mismatch",
    6: "begin_failed",
    7: "offset_mismatch",
    8: "write_failed",
    9: "commit_failed",
    10: "timeout",
    11: "invalid_state",
    12: "invalid_opcode",
    13: "invalid_payload",
    14: "activate_failed",
}


class UpdateError(RuntimeError):
    pass


def node_id_bytes(node_id):
    encoded = node_id.encode("ascii")
    if not 0 < len(encoded) < NODE_ID_SIZE:
        raise UpdateError("node id must be 1..31 ASCII characters")
    return encoded.ljust(NODE_ID_SIZE, b"\0")


def version_bytes(version):
    encoded = version.encode("ascii")
    if not 0 < len(encoded) < 32:
        raise UpdateError("firmware version must be 1..31 ASCII characters")
    return encoded.ljust(32, b"\0")


def build_frame(opcode, node_id, sequence, payload=b""):
    if len(payload) > MAX_PAYLOAD_SIZE:
        raise UpdateError("payload exceeds 256 bytes")

    header = (
        MAGIC
        + bytes([VERSION, opcode])
        + node_id_bytes(node_id)
        + struct.pack("<IH", sequence, len(payload))
    )
    body = header + payload
    return body + struct.pack("<I", zlib.crc32(body) & 0xFFFFFFFF)


def read_exact(serial_port, length, deadline):
    output = bytearray()
    while len(output) < length:
        remaining = deadline - time.monotonic()
        if remaining <= 0:
            raise TimeoutError("response timeout")
        serial_port.timeout = remaining
        chunk = serial_port.read(length - len(output))
        if not chunk:
            raise TimeoutError("response timeout")
        output.extend(chunk)
    return bytes(output)


def read_frame(serial_port, deadline):
    while True:
        first = read_exact(serial_port, 1, deadline)
        if first != MAGIC[:1]:
            continue

        second = read_exact(serial_port, 1, deadline)
        if second != MAGIC[1:2]:
            continue

        header = read_exact(serial_port, 40, deadline)
        if header[0] != VERSION:
            continue

        opcode = header[1]
        node_id = header[2:34]
        sequence = struct.unpack("<I", header[34:38])[0]
        payload_length = struct.unpack("<H", header[38:40])[0]
        if payload_length > MAX_PAYLOAD_SIZE:
            continue

        payload = read_exact(serial_port, payload_length, deadline)
        checksum = read_exact(serial_port, 4, deadline)
        body = MAGIC + header + payload
        expected_checksum = struct.unpack("<I", checksum)[0]
        if zlib.crc32(body) & 0xFFFFFFFF != expected_checksum:
            continue

        return opcode, node_id, sequence, payload


def wait_for_ack(serial_port, node_id, sequence, timeout):
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        opcode, response_node_id, response_sequence, payload = read_frame(
            serial_port, deadline)
        if (
            opcode != OP_ACK
            or response_node_id != node_id_bytes(node_id)
            or response_sequence != sequence
        ):
            continue

        if len(payload) != 6:
            raise UpdateError("invalid ACK payload")

        success, error_code = payload[0], payload[1]
        next_offset = struct.unpack("<I", payload[2:6])[0]
        if success != 0:
            raise UpdateError(
                "node rejected update: "
                f"{ERROR_NAMES.get(error_code, f'unknown_{error_code}')}")
        return next_offset

    raise TimeoutError("ACK timeout")


def send_frame(serial_port, frame):
    serial_port.write(frame)
    serial_port.write(b"\n")
    serial_port.flush()


def send_begin(serial_port, node_id, image_size, version, sha256, timeout):
    payload = (
        struct.pack("<I", image_size)
        + version_bytes(version)
        + sha256
    )
    send_frame(serial_port, build_frame(OP_BEGIN, node_id, 0, payload))
    return wait_for_ack(serial_port, node_id, 0, timeout)


def send_data(serial_port, node_id, offset, chunk, timeout):
    send_frame(serial_port, build_frame(OP_DATA, node_id, offset, chunk))
    next_offset = wait_for_ack(serial_port, node_id, offset, timeout)
    if next_offset != offset + len(chunk):
        raise UpdateError(
            f"unexpected ACK offset {next_offset}, expected {offset + len(chunk)}")


def send_commit(serial_port, node_id, timeout):
    send_frame(serial_port, build_frame(OP_COMMIT, node_id, 0))
    wait_for_ack(serial_port, node_id, 0, timeout)


def send_abort(serial_port, node_id):
    send_frame(serial_port, build_frame(OP_ABORT, node_id, 0))


def update_firmware(args):
    firmware = Path(args.firmware).read_bytes()
    if not 0 < len(firmware) <= MAX_IMAGE_SIZE:
        raise UpdateError(
            f"firmware size must be 1..{MAX_IMAGE_SIZE} bytes")

    sha256 = hashlib.sha256(firmware).digest()
    serial_port = serial.Serial(args.port, args.baud, timeout=args.timeout)
    serial_port.reset_input_buffer()

    try:
        print(f"BEGIN {args.node} size={len(firmware)} sha256={sha256.hex()}")
        send_begin(
            serial_port,
            args.node,
            len(firmware),
            args.version,
            sha256,
            args.timeout)

        for offset in range(0, len(firmware), args.chunk_size):
            chunk = firmware[offset:offset + args.chunk_size]
            send_data(serial_port, args.node, offset, chunk, args.timeout)
            print(f"DATA {offset + len(chunk)}/{len(firmware)}")

        send_commit(serial_port, args.node, args.timeout)
        print("COMMIT accepted; node will restart")
    except Exception:
        try:
            send_abort(serial_port, args.node)
        except Exception:
            pass
        raise
    finally:
        serial_port.close()


def parse_args():
    parser = argparse.ArgumentParser(
        description="Send a firmware image to a HausSensoren node over RS485")
    parser.add_argument("--port", required=True, help="serial port, e.g. COM7")
    parser.add_argument("--baud", type=int, default=9600)
    parser.add_argument("--node", required=True, help="target node id")
    parser.add_argument(
        "--version",
        required=True,
        help="firmware version, must match CONFIG_FIRMWARE_VERSION")
    parser.add_argument("--firmware", required=True, help="firmware.bin path")
    parser.add_argument(
        "--chunk-size",
        type=int,
        default=MAX_PAYLOAD_SIZE,
        help="data bytes per frame (1..256)")
    parser.add_argument(
        "--timeout",
        type=float,
        default=5.0,
        help="ACK timeout in seconds")
    args = parser.parse_args()

    if not 1 <= args.chunk_size <= MAX_PAYLOAD_SIZE:
        parser.error("--chunk-size must be 1..256")
    if args.baud <= 0:
        parser.error("--baud must be positive")
    if args.timeout <= 0:
        parser.error("--timeout must be positive")
    return args


def main():
    args = parse_args()
    try:
        update_firmware(args)
    except (OSError, TimeoutError, UpdateError) as error:
        print(f"update failed: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
