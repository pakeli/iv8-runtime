"""Human-readable access tracing, using captured metadata only."""

from io import StringIO
import json
import re


# Legacy reports lack the full-string capture marker and used this preview bound.
_STRING_PREVIEW_BYTES = 64
_IDENTIFIER = re.compile(r"[A-Za-z_$][A-Za-z0-9_$]*\Z")
_TYPES = {
    "object": "<Object>", "array": "<Array>", "function": "<Function>",
    "host_object": "<HostObject>", "bigint": "<BigInt>", "symbol": "<Symbol>",
    "unknown": "<unknown>",
}


def _quoted(text):
    rendered = json.dumps(text, ensure_ascii=False)
    for character, escaped in (("\x7f", "\\u007f"), ("\x85", "\\u0085"),
                               ("\u2028", "\\u2028"), ("\u2029", "\\u2029")):
        rendered = rendered.replace(character, escaped)
    return rendered


def _inline(text):
    return _quoted(text)[1:-1]


def _unescape_preview(text):
    """Decode only native summary escapes; never evaluate log contents."""
    if "\\" not in text:
        return text
    output = StringIO()
    index = 0
    simple = {"\\": "\\", "n": "\n", "r": "\r", "t": "\t"}
    while index < len(text):
        if text[index] == "\\" and index + 1 < len(text):
            following = text[index + 1]
            if following in simple:
                output.write(simple[following])
                index += 2
                continue
            if following == "x" and index + 3 < len(text):
                digits = text[index + 2:index + 4]
                if all(character in "0123456789abcdefABCDEF" for character in digits):
                    output.write(chr(int(digits, 16)))
                    index += 4
                    continue
        output.write(text[index])
        index += 1
    return output.getvalue()


def _summary(value, missing, complete_strings=False, native_type=None):
    if value is None:
        return missing
    if value in ("undefined", "null"):
        return value
    if value == "host_object" and isinstance(native_type, str) and native_type:
        if _IDENTIFIER.fullmatch(native_type):
            return "<" + native_type + ">"
        return "<HostObject: " + _quoted(native_type) + ">"
    if value in _TYPES:
        return _TYPES[value]
    if value.startswith("boolean:") and value[8:] in ("true", "false"):
        return value[8:]
    if value.startswith("number:"):
        number = value[7:]
        return {"nan": "NaN", "inf": "Infinity", "-inf": "-Infinity"}.get(number, number)
    if value.startswith("string:"):
        parts = value.split(":", 2)
        try:
            length = int(parts[1])
            preview = parts[2]
        except (ValueError, IndexError):
            return "<summary: " + _quoted(value) + ">"
        text = _unescape_preview(preview)
        if complete_strings and length >= 0 and len(text.encode("utf-8")) == length:
            return _quoted(text)
        if length > _STRING_PREVIEW_BYTES and preview.endswith("..."):
            if preview == "...":
                return f"<String: {length} bytes; preview not recorded>"
            text = _unescape_preview(preview[:-3])
            return f"{_quoted(text)} … <truncated, {length} bytes>"
        if length >= 0 and len(text.encode("utf-8")) == length:
            return _quoted(text)
    return "<summary: " + _quoted(value) + ">"


def _path(event):
    label = event.get("label") or event.get("object_type") or "<unknown>"
    path = _inline(label)
    member = event.get("member", "")
    if event.get("member_kind") == "symbol":
        if member.startswith("Symbol(") and member.endswith(")"):
            description = member[7:-1]
            return path + "[Symbol(" + (_quoted(description) if description else "") + ")]"
        if member.startswith("Symbol.") and _IDENTIFIER.fullmatch(member[7:]):
            return path + "[" + member + "]"
        return path + "[" + _quoted(member) + "]"
    if event.get("operation") == "own_keys":
        return path
    if _IDENTIFIER.fullmatch(member):
        return path + "." + member
    return path + "[" + _quoted(member) + "]"


def _arguments(event, complete_strings=False):
    summaries = event.get("argument_summaries")
    if summaries is None:
        return "<arguments not recorded>"
    native_types = event.get("argument_types", [])
    if not isinstance(native_types, (list, tuple)):
        native_types = []
    rendered = [
        _summary(value, "<value not recorded>", complete_strings,
                 native_types[index] if index < len(native_types) else None)
        for index, value in enumerate(summaries)
    ]
    count = event.get("argument_count", len(summaries))
    if count > len(summaries):
        rendered.append(f"… <{count - len(summaries)} more arguments>")
    return ", ".join(rendered)


def _receiver(event, complete_strings=False):
    value = event.get("receiver_summary")
    label = event.get("receiver_label")
    if value == "host_object" and event.get("receiver_type"):
        return _summary(value, "<receiver not recorded>", complete_strings,
                        event["receiver_type"])
    if value == "host_object" and label:
        rendered_label = label if _IDENTIFIER.fullmatch(label) else _quoted(label)
        return "<HostObject: " + rendered_label + ">"
    return _summary(value, "<receiver not recorded>", complete_strings)


def _event_line(event, complete_strings=False):
    operation = event.get("operation", "unknown")
    path = _path(event)
    if operation == "call":
        arguments = _arguments(event, complete_strings)
        if "receiver_summary" in event:
            receiver = _receiver(event, complete_strings)
            arguments = receiver + (", " + arguments if arguments else "")
            path += ".call"
        line = f"CALL {path}({arguments})"
    elif operation in ("set", "set_attempt"):
        value = _summary(event.get("value_summary"), "<value not recorded>", complete_strings,
                         event.get("value_type"))
        if operation == "set_attempt":
            reason = "read-only" if event.get("resolution") == "read_only" else "rejected"
            return f"SET_ATTEMPT {path} = {value} [{reason}]"
        line = f"SET {path} = {value}"
    else:
        verb = {"get": "GET", "get_probe": "GET", "get_method": "METHOD",
                "has": "HAS", "delete": "DELETE", "own_keys": "KEYS",
                "get_own_property_descriptor": "DESCRIBE",
                "define_property": "DEFINE"}.get(operation, operation.upper())
        line = f"{verb} {path}"

    if event.get("outcome") == "threw":
        name = event.get("exception_name") or "<exception>"
        message = event.get("exception_message", "")
        if message.startswith("Uncaught "):
            message = message[len("Uncaught "):]
        if message.startswith(name + ": "):
            message = message[len(name) + 2:]
        return line + " !! " + _inline(name) + (": " + _inline(message) if message else "")
    if event.get("promise_state"):
        return f"{line} -> <Promise #{event['seq']} {event['promise_state']}>"
    if operation == "get_probe":
        return line + (" -> undefined" if event.get("resolution") == "missing"
                       else " -> <value not recorded>")
    if operation == "get_method":
        return line + " -> <Function>"
    if operation in ("set", "define_property"):
        return line + ("" if event.get("outcome") == "returned"
                       else " [completion not recorded]")
    if operation == "get":
        result = _summary(event.get("value_summary"), "<value not recorded>", complete_strings,
                          event.get("value_type"))
    else:
        result = _summary(event.get("return_summary"), "<return value not recorded>", complete_strings,
                          event.get("return_type"))
    return line + " -> " + result


def _async_line(event, complete_strings):
    value = _summary(event["value_summary"], "<value not recorded>", complete_strings,
                     event.get("value_type"))
    if event["kind"] == "promise":
        prefix = f"PROMISE #{event['origin_seq']} {_path(event)} {event['outcome']}"
        if event["outcome"] == "fulfilled":
            return prefix + " -> " + value
        if event["unhandled"]:
            prefix += " [unhandled]"
    else:
        prefix = "ASYNC_ERROR " + _inline(event["kind"])
    name = event.get("exception_name")
    message = event.get("exception_message")
    detail = _inline(name) if name else value
    if message:
        detail += ": " + _inline(message)
    location = event.get("exception_location")
    if location and "location" not in event:
        detail += " at " + _inline(location)
    return prefix + " !! " + detail


def _position(frame, cache):
    if not frame or not frame["script_name"] or frame["line"] <= 0 or frame["column"] <= 0:
        return "unknown"
    # Native batches share the same frame object for repeated locations.
    key = id(frame)
    if key not in cache:
        name = _inline(frame["script_name"]).replace("]", r"\u005d")
        cache[key] = f"{name}:{frame['line']}:{frame['column']}"
    return cache[key]


def _append_event(lines, event, text, positions, seen):
    # Historical reports predate the location field. New batches explicitly
    # use None for accesses where V8 could not identify a user frame.
    if "location" not in event:
        lines.append(text)
        return
    lines.append(f"[{_position(event['location'], positions)}] {text}")
    frames = event.get("call_stack")
    if not frames:
        return
    # Compare the whole visible chain. Two callers of the same instruction
    # must remain distinguishable, as must separate scripts with equal names.
    chain = tuple((frame["script_id"], frame["script_name"], frame["line"],
                   frame["column"], frame["function_name"]) for frame in frames)
    key = (event["generation"], chain)
    if key in seen:
        return
    seen.add(key)
    for frame in frames:
        name = _inline(frame["function_name"] or "<anonymous>")
        lines.append(f"    at {name} ({_position(frame, positions)})")


def format_access_trace(report):
    """Render one snapshot without inspecting live values or mutating events."""
    complete_strings = report.get("coverage", {}).get("string_capture") == "full"
    lines = []
    positions = {}
    seen = set()
    for event in report["events"]:
        _append_event(lines, event, _event_line(event, complete_strings), positions, seen)
    for event in report.get("async_events", []):
        _append_event(lines, event, _async_line(event, complete_strings), positions, seen)
    dropped_async = report.get("dropped_async_events", 0)
    if dropped_async:
        lines.append(f"WARNING: {dropped_async} async observation(s) dropped.")
    dropped = report.get("dropped_events", 0)
    if dropped:
        capacity = str(report["max_events"])
        if "max_payload_bytes" in report:
            capacity += f" events, {report['max_payload_bytes']} metadata bytes"
        lines.append(f"WARNING: {dropped} trace event(s) dropped (capacity {capacity}).")
    return "\n".join(lines)
