from pathlib import Path
import threading

from fastapi import FastAPI, HTTPException
from fastapi.responses import FileResponse, JSONResponse

from backend.serial_reader import read_serial
from backend.state import (
    get_state, list_incidents, dispatch_incident, resolve_incident
)

ROOT = Path(__file__).resolve().parent
app = FastAPI(title="SummitSentinel Base Station")


@app.on_event("startup")
def start_serial_reader():
    threading.Thread(target=read_serial, daemon=True).start()


@app.get("/")
def home():
    return FileResponse(ROOT / "frontend" / "index.html")


@app.get("/frontend/logo.png")
def logo():
    path = ROOT / "frontend" / "logo.png"
    if not path.exists():
        return JSONResponse({"detail": "Logo file not found"}, status_code=404)
    return FileResponse(path)


@app.get("/status")
def status():
    return get_state()


@app.get("/incidents")
def incidents():
    return list_incidents()


@app.post("/incidents/{incident_id}/dispatch")
def dispatch(incident_id: int):
    incident = dispatch_incident(incident_id)
    if incident is None:
        raise HTTPException(status_code=404, detail="Incident not found")
    return incident


@app.post("/incidents/{incident_id}/resolve")
def resolve(incident_id: int):
    incident = resolve_incident(incident_id)
    if incident is None:
        raise HTTPException(status_code=404, detail="Incident not found")
    return incident


@app.get("/health")
def health():
    data = get_state()
    return {
        "api": "ok",
        "serial_connected": data["serial_connected"],
        "serial_error": data["serial_error"],
    }
