from datetime import datetime, timezone
from pathlib import Path
from threading import Lock
import sqlite3

_lock = Lock()
DB_PATH = Path(__file__).resolve().parent.parent / "summitsentinel.db"


def now_iso():
    return datetime.now(timezone.utc).isoformat()


def _connect():
    connection = sqlite3.connect(DB_PATH, timeout=10)
    connection.row_factory = sqlite3.Row
    return connection


def init_db():
    with _connect() as conn:
        conn.execute("""
            CREATE TABLE IF NOT EXISTS incidents (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                trekker_id TEXT NOT NULL,
                alert_type TEXT NOT NULL,
                triggered_at TEXT NOT NULL,
                latitude REAL,
                longitude REAL,
                status TEXT NOT NULL DEFAULT 'PENDING',
                dispatched_at TEXT,
                resolved_at TEXT,
                signal_released_at TEXT,
                last_signal_at TEXT NOT NULL
            )
        """)
        conn.execute("CREATE INDEX IF NOT EXISTS idx_incidents_status ON incidents(status)")


init_db()

_trekker_state = {
    "trekker_id": "T01", "status": "NORMAL", "latitude": None,
    "longitude": None, "gps_fix": False,
    "last_message": "Waiting for first LoRa packet", "last_received": None,
    "serial_connected": False, "serial_error": None,
}


def set_serial_status(connected, error=None):
    with _lock:
        _trekker_state["serial_connected"] = connected
        _trekker_state["serial_error"] = str(error) if error else None


def _open_signal_incident(conn, trekker_id):
    return conn.execute("""
        SELECT * FROM incidents
        WHERE trekker_id = ? AND signal_released_at IS NULL
        ORDER BY id DESC LIMIT 1
    """, (trekker_id,)).fetchone()


def update_state(packet):
    received_at = now_iso()
    with _lock:
        previous_status = _trekker_state["status"]
        _trekker_state["trekker_id"] = packet["trekker_id"]
        _trekker_state["status"] = packet["status"]
        _trekker_state["last_message"] = packet["raw_message"]
        _trekker_state["last_received"] = received_at

        if packet["gps_fix"]:
            _trekker_state["latitude"] = packet["latitude"]
            _trekker_state["longitude"] = packet["longitude"]
            _trekker_state["gps_fix"] = True

        trekker_id = packet["trekker_id"]
        status = packet["status"]
        emergency = status in {"SOS", "FALL_SOS"}

        with _connect() as conn:
            if emergency:
                existing = _open_signal_incident(conn, trekker_id)
                if existing:
                    # Repeated packets while the button/alert is active update the
                    # latest signal time and location, not create duplicate incidents.
                    lat = packet["latitude"] if packet["gps_fix"] else existing["latitude"]
                    lon = packet["longitude"] if packet["gps_fix"] else existing["longitude"]
                    conn.execute("""
                        UPDATE incidents SET last_signal_at = ?, latitude = ?, longitude = ?
                        WHERE id = ?
                    """, (received_at, lat, lon, existing["id"]))
                else:
                    lat = packet["latitude"] if packet["gps_fix"] else _trekker_state["latitude"]
                    lon = packet["longitude"] if packet["gps_fix"] else _trekker_state["longitude"]
                    conn.execute("""
                        INSERT INTO incidents
                        (trekker_id, alert_type, triggered_at, latitude, longitude, status, last_signal_at)
                        VALUES (?, ?, ?, ?, ?, 'PENDING', ?)
                    """, (trekker_id, status, received_at, lat, lon, received_at))
            elif status == "NORMAL":
                # A NORMAL packet ends the button-held signal, but does not close
                # the rescue incident. It remains pending/dispatched until resolved.
                conn.execute("""
                    UPDATE incidents SET signal_released_at = ?
                    WHERE id = (
                        SELECT id FROM incidents
                        WHERE trekker_id = ? AND signal_released_at IS NULL
                        ORDER BY id DESC LIMIT 1
                    )
                """, (received_at, trekker_id))


def get_state():
    with _lock:
        return dict(_trekker_state)


def list_incidents(limit=100):
    with _connect() as conn:
        rows = conn.execute(
            "SELECT * FROM incidents ORDER BY id DESC LIMIT ?", (limit,)
        ).fetchall()
        return [dict(row) for row in rows]


def dispatch_incident(incident_id):
    timestamp = now_iso()
    with _connect() as conn:
        row = conn.execute("SELECT * FROM incidents WHERE id = ?", (incident_id,)).fetchone()
        if row is None:
            return None
        if row["status"] == "PENDING":
            conn.execute("UPDATE incidents SET status='TEAM_DISPATCHED', dispatched_at=? WHERE id=?",
                         (timestamp, incident_id))
        updated = conn.execute("SELECT * FROM incidents WHERE id = ?", (incident_id,)).fetchone()
        return dict(updated)


def resolve_incident(incident_id):
    timestamp = now_iso()
    with _connect() as conn:
        row = conn.execute("SELECT * FROM incidents WHERE id = ?", (incident_id,)).fetchone()
        if row is None:
            return None
        if row["status"] != "RESOLVED":
            conn.execute("UPDATE incidents SET status='RESOLVED', resolved_at=? WHERE id=?",
                         (timestamp, incident_id))
        updated = conn.execute("SELECT * FROM incidents WHERE id = ?", (incident_id,)).fetchone()
        return dict(updated)
