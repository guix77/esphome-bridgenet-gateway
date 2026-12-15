"""Versioned capture parsing and loss accounting, independent from the API client."""
import json
from datetime import datetime, timezone
from .telegram import parse_telegram


def parse_log(message):
    if isinstance(message, bytes):
        message = message.decode("utf-8", errors="replace")
    pos = message.find("BN {")
    if pos < 0:
        return None
    # ESPHome may append ANSI reset sequences after a log message.
    record, _ = json.JSONDecoder().raw_decode(message[pos + 3:])
    if record.get("v") != 1 or "kind" not in record:
        raise ValueError("unsupported capture record")
    return record


class CaptureWriter:
    def __init__(self, stream):
        self.stream = stream
        self.previous = None

    def write(self, record):
        self.stream.write(json.dumps({"utc": datetime.now(timezone.utc).isoformat(), **record}) + "\n")
        self.stream.flush()

    def log(self, message):
        record = parse_log(message)
        if record is None:
            return
        identity = record["boot"], record["seq"]
        if self.previous and (identity[0] != self.previous[0] or identity[1] != self.previous[1] + 1):
            self.write({"v": 1, "kind": "gap", "previous": self.previous[1], "next": identity[1], "boot": identity[0]})
        self.previous = identity
        self.write(record)


class Replay:
    """Split escaped RX wire data on SYN; never claim truncated data is valid."""
    def __init__(self):
        self.buffer = bytearray()
        self.synchronized = False
        self.boot = None

    def finish(self):
        if self.buffer:
            raw = self.buffer.hex()
            self.buffer.clear()
            return [parse_telegram(raw, tail_fragment=True)]
        return []

    def feed(self, record):
        boundary = []
        boot = record.get("boot", self.boot)
        if self.boot is not None and boot != self.boot:
            boundary = self.finish()
            self.synchronized = False
        self.boot = boot
        if record.get("kind") in ("gap", "disconnect", "connect", "boot"):
            boundary.extend(self.finish())
            self.synchronized = False
            return boundary
        if record.get("kind") != "uart" or record.get("status") != "rx":
            return boundary
        out = boundary
        for byte in bytes.fromhex(record["hex"]):
            if byte == 0xAA:
                if self.synchronized and self.buffer:
                    out.append(parse_telegram(self.buffer.hex()))
                self.buffer.clear()
                self.synchronized = True
            elif self.synchronized:
                self.buffer.append(byte)
                if len(self.buffer) > 1024:
                    out.append(parse_telegram(self.buffer.hex(), tail_fragment=True))
                    self.buffer.clear()
                    self.synchronized = False
        return out
