def parse_packet(message: str):
    """Parse ID, STATUS, LAT and LON fields from a received LoRa line."""
    if not message or "ID:" not in message or "STATUS:" not in message:
        return None

    packet_text = message[message.find("ID:"):].strip()
    fields = {}
    for item in packet_text.split(","):
        if ":" in item:
            key, value = item.split(":", 1)
            fields[key.strip().upper()] = value.strip()

    trekker_id = fields.get("ID")
    status = fields.get("STATUS", "").upper()
    if not trekker_id or status not in {"NORMAL", "SOS", "FALL_SOS"}:
        return None

    def coordinate(key):
        value = fields.get(key, "")
        if value.upper() in {"", "NA", "NONE", "NULL", "N/A"}:
            return None
        try:
            return float(value)
        except ValueError:
            return None

    lat = coordinate("LAT")
    lon = coordinate("LON")
    if lat is not None and not -90 <= lat <= 90:
        lat = None
    if lon is not None and not -180 <= lon <= 180:
        lon = None

    return {
        "trekker_id": trekker_id,
        "status": status,
        "latitude": lat,
        "longitude": lon,
        "gps_fix": lat is not None and lon is not None,
        "raw_message": packet_text,
    }
