"""Content of `.syx` patch files (RQ-IDX-006, DEC-IDX-005)."""
from itertools import groupby

from .model import Draft

START, END = 0xF0, 0xF7
ROLAND = 0x41
HEADER_LENGTH = 7
ALL_PARAMETERS = 0x35
TONE_LEVEL = 0x20
NAME_LENGTH = 10
SYSEX_KIND = "sysex"
KEY = "sysex"


def _messages(data):
    """Splits a file into its system exclusive messages (RQ-IDX-006)."""
    position = 0
    while (start := data.find(START, position)) >= 0:
        end = data.find(END, start)
        position = len(data) if end < 0 else end + 1
        yield data[start:position]


def _describe(message):
    """Header fields of one message (RQ-IDX-006)."""
    if len(message) < HEADER_LENGTH or message[1] != ROLAND:
        return "unknown message " + message[:HEADER_LENGTH].hex(" ")
    _, _, operation, channel, form, level, group = message[:HEADER_LENGTH]
    if operation in (0x34, 0x35, 0x36):
        return f"operation {operation:02X}, channel byte {channel:02X}, format {form:02X}, level {level:02X}, group {group:02X}"
    return f"operation {operation:02X}, channel byte {channel:02X}, format {form:02X}"


def _name(message):
    """Tone name of an "all parameters" message, else nothing (RQ-IDX-006)."""
    if len(message) < HEADER_LENGTH + NAME_LENGTH or (message[2], message[5]) != (ALL_PARAMETERS, TONE_LEVEL):
        return ""
    raw = message[HEADER_LENGTH:HEADER_LENGTH + NAME_LENGTH]
    return " ".join("".join(chr(byte) if 0x20 <= byte < 0x7F else " " for byte in raw).split())


def extract(file):
    """One fact for the whole patch file (RQ-IDX-006)."""
    data = file.path.read_bytes()
    messages = list(_messages(data))
    names = [name for name in map(_name, messages) if name]
    groups = [(text, len(list(same))) for text, same in groupby(map(_describe, messages))]
    parts = [text if count == 1 else f"{count} x {text}" for text, count in groups]
    text = f"{file.path.name}; {len(data)} bytes; {len(messages)} messages: " + "; ".join(parts)
    return [Draft(KEY, f"bytes 0-{len(data) - 1}", SYSEX_KIND, ", ".join(names) or file.path.name, text)]
