def parse_line(line: str) -> tuple[str, int, int]:
    """Parse a fixed-field log frame of the form: L,<value>,<ms>\\n"""
    parts = line.strip().split(",")
    if len(parts) != 3:
        raise ValueError(f"Expected 3 comma-separated fields, got {len(parts)}: {line!r}")

    kind, value, tick = parts
    if not kind:
        raise ValueError(f"Empty frame kind in: {line!r}")

    return kind, int(value), int(tick)