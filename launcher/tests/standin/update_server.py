#!/usr/bin/env python3
"""Round L1c2: the update channel's local stand-in (notes/launcher/DESIGN.md 2.4, 2.8): what the website will serve,
from a folder of releases made as release.sh --launcher makes them (launcher/tests/windows/updates.sh builds them).

  python3 -I update_server.py ROOT PORT

ROOT/current names the release folder served now (ROOT/<name>/: manifest.txt, the envelope, and the zips):
  GET /get/update/<channel>          the envelope's bytes as they are (no auth)
  GET /get/update/<channel>/<zip>    the zip, HTTP Range honoured (206 with Content-Range); as the website since
                                     L1d, only with a download key (Authorization: Bearer dk_...; any well-formed
                                     key, not checked against an account), else 401
ROOT/faults.txt (read at each request; one per line) makes it misbehave:
  cut=<zip>:<bytes>:<count>   close the connection after <bytes> of the zip, <count> times
  slow=<bytes per second>     every zip at that rate
  redirect=1                  every zip answered with a 302 to another host (must never be followed)
  bad=<zip>                   one byte of that zip flipped (a zip of another hash)
  noenvelope=1                the envelope answers 503
Each request is logged to ROOT/requests.log: the time, the path, the range, the status, the bytes sent.
Only the loopback; nothing here leaves the PC.
"""
import http.server
import re
import sys
import threading
import time
from pathlib import Path

ROOT = Path(sys.argv[1]).resolve()
LOCK = threading.Lock()


def faults() -> dict:
    f = ROOT / "faults.txt"
    out = {}
    if f.is_file():
        for line in f.read_text().splitlines():
            if "=" in line and not line.startswith("#"):
                k, v = line.split("=", 1)
                out[k.strip()] = v.strip()
    return out


def use_cut(zipname: str):
    """-> the byte count to cut at, consuming one of the cut's count, or None."""
    with LOCK:
        fl = faults()
        if "cut" not in fl:
            return None
        name, at, count = fl["cut"].split(":")
        if name != zipname or int(count) <= 0:
            return None
        lines = [l for l in (ROOT / "faults.txt").read_text().splitlines() if not l.startswith("cut=")]
        lines.append(f"cut={name}:{at}:{int(count) - 1}")
        (ROOT / "faults.txt").write_text("\n".join(lines) + "\n")
        return int(at)


def log(*parts):
    with LOCK, open(ROOT / "requests.log", "a") as f:
        f.write(time.strftime("%H:%M:%S ") + " ".join(str(p) for p in parts) + "\n")


class Handler(http.server.BaseHTTPRequestHandler):
    protocol_version = "HTTP/1.1"

    def log_message(self, *a):
        pass

    def send(self, code, body=b"", headers=()):
        self.send_response(code)
        for k, v in headers:
            self.send_header(k, v)
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)

    def do_GET(self):
        parts = self.path.split("?")[0].strip("/").split("/")
        cur = ROOT / (ROOT / "current").read_text().strip()
        fl = faults()
        if parts[:2] != ["get", "update"] or len(parts) not in (3, 4):
            log(self.path, "-", 404)
            return self.send(404)
        if len(parts) == 3:
            if fl.get("noenvelope") == "1":
                log(self.path, "-", 503)
                return self.send(503)
            body = (cur / "manifest.txt").read_bytes()
            log(self.path, "-", 200, len(body), f"(the envelope of {cur.name})")
            return self.send(200, body, [("Content-Type", "text/plain"), ("Cache-Control", "no-store")])
        name = parts[3]
        z = cur / name
        if "/" in name or not z.is_file():
            log(self.path, "-", 404)
            return self.send(404)
        auth = self.headers.get("Authorization", "")
        if not re.fullmatch(r"Bearer dk_[A-Za-z0-9_-]{43}", auth):
            log(self.path, "-", 401, 0, "(no download key)")
            return self.send(401)
        if fl.get("redirect") == "1":
            log(self.path, "-", 302)
            return self.send(302, b"", [("Location", f"https://elsewhere.invalid/{name}")])
        data = bytearray(z.read_bytes())
        if fl.get("bad") == name:
            data[len(data) // 2] ^= 0xFF
        rng = self.headers.get("Range", "")
        start = 0
        if rng.startswith("bytes=") and rng.endswith("-"):
            start = int(rng[6:-1])
            if start >= len(data):
                log(self.path, rng, 416)
                return self.send(416, b"", [("Content-Range", f"bytes */{len(data)}")])
        body = bytes(data[start:])
        code = 206 if start else 200
        self.send_response(code)
        self.send_header("Content-Length", str(len(body)))
        self.send_header("Accept-Ranges", "bytes")
        if start:
            self.send_header("Content-Range", f"bytes {start}-{len(data) - 1}/{len(data)}")
        self.end_headers()
        cut = use_cut(name)
        rate = int(fl.get("slow", "0"))
        sent = 0
        try:
            step = 65536 if not rate else max(4096, rate // 10)
            for i in range(0, len(body), step):
                chunk = body[i:i + step]
                if cut is not None and sent + len(chunk) > cut:
                    self.wfile.write(chunk[:cut - sent])
                    sent = cut
                    self.wfile.flush()
                    self.connection.shutdown(2)
                    self.close_connection = True
                    log(self.path, rng or "-", code, sent, "(cut)")
                    return
                self.wfile.write(chunk)
                sent += len(chunk)
                if rate:
                    time.sleep(len(chunk) / rate)
        except (BrokenPipeError, ConnectionResetError):
            log(self.path, rng or "-", code, sent, "(the client went away)")
            return
        log(self.path, rng or "-", code, sent)


if __name__ == "__main__":
    srv = http.server.ThreadingHTTPServer(("127.0.0.1", int(sys.argv[2])), Handler)
    print(f"update_server: http://127.0.0.1:{sys.argv[2]} serving {ROOT}", flush=True)
    srv.serve_forever()
