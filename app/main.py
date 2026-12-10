from pathlib import Path
from fastapi import FastAPI, HTTPException
from fastapi.responses import FileResponse, PlainTextResponse

DIR = Path(__file__).parent / "experiments"
TITLES = {
 1: "Line coding: Unipolar NRZ, Polar NRZ, NRZ-I, Bipolar AMI, Manchester, Differential Manchester",
 2: "Small networks, networking commands, Cisco Packet Tracer switch/router config",
 3: "Hamming code error detection/correction (+ socket demo for Wireshark)",
 4: "CRC error detection (+ socket demo for Wireshark)",
 5: "One-bit sliding window (Stop-and-Wait ARQ) over UDP",
 6: "Go-Back-N over UDP",
 7: "Selective Repeat over UDP",
 8: "Single-area OSPFv2 (Packet Tracer)",
 9: "RIP routing (Packet Tracer)",
 10: "TCP sockets: Hello + File transfer",
 11: "TCP sockets: Calculator (arithmetic + trigonometry)",
 12: "TCP sockets: Audio/Video file transfer",
 13: "UDP file transfer (script/text/audio/video)",
 14: "Analyze Ethernet/IP/TCP/UDP headers in Wireshark (guide)",
 15: "Subnetting + IP addressing (Python calculator + Packet Tracer steps)",
 16: "DNS lookup (IP <-> hostname)",
 17: "Parse pcap: Ethernet, IP, TCP, UDP headers",
 18: "TCP multithreaded chat",
 19: "UDP multithreaded chat",
}

app = FastAPI(title="CN Lab Experiments API",
              description="GET /experiment/{n} downloads the solution file. Add ?view=true to read it as plain text.")

def find(n: int) -> Path:
    files = list(DIR.glob(f"exp{n:02d}.*"))
    if n not in TITLES or not files:
        raise HTTPException(404, "Experiment must be between 1 and 19")
    return files[0]

@app.get("/")
def index():
    return {"usage": "/experiment/{n}  (download)  |  /experiment/{n}?view=true (text)",
            "experiments": {n: {"title": t, "url": f"/experiment/{n}"} for n, t in TITLES.items()}}

@app.get("/experiment/{n}")
def experiment(n: int, view: bool = False):
    f = find(n)
    if view:
        return PlainTextResponse(f.read_text(encoding="utf-8"))
    return FileResponse(f, filename=f.name, media_type="text/plain")
