#!/usr/bin/env python3
"""Run on Arduino Uno Q (Linux). Sends stats / text / image to the ESP32-S3 screen.
Usage:
  python3 unoq_sender.py stats
  python3 unoq_sender.py text "hello from Uno Q"
  python3 unoq_sender.py image photo.jpg
Set SCREEN_IP to the IP shown on the screen."""
import sys, os, time, socket, urllib.request, urllib.parse

SCREEN_IP = "192.168.1.11"  # <-- screen pe dikha IP yahan likh

def post(path, data=None, ctype="application/octet-stream"):
    req = urllib.request.Request(f"http://{SCREEN_IP}{path}", data=data,
                                 headers={"Content-Type": ctype})
    print(urllib.request.urlopen(req, timeout=5).read().decode())

def send_frame(buf):
    with socket.create_connection((SCREEN_IP, 8080), timeout=5) as s:
        s.sendall(buf)

def stats():
    while True:
        load = os.getloadavg()[0]
        cpu = min(100, int(load * 25))
        mem = {}
        for line in open("/proc/meminfo"):
            k, v = line.split(":"); mem[k] = int(v.split()[0])
        ram = int(100 * (1 - mem["MemAvailable"] / mem["MemTotal"]))
        try:
            temp = int(open("/sys/class/thermal/thermal_zone0/temp").read()) // 1000
        except Exception:
            temp = 0
        q = urllib.parse.urlencode({"cpu": cpu, "ram": ram, "temp": temp, "ip": SCREEN_IP})
        post(f"/stats?{q}", data=b"")
        time.sleep(2)

def text(msg):
    post("/text", msg.encode(), "text/plain")

def image(path):
    from PIL import Image  # pip install pillow
    im = Image.open(path).convert("RGB").resize((160, 128))
    buf = bytearray()
    for r, g, b in im.getdata():  # RGB565, big-endian for ST7735
        v = ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)
        buf += bytes([v & 0xFF, (v >> 8) & 0xFF])
    send_frame(bytes(buf))

def monitor():
    """Wireless monitor v2: persistent connection, only changed rows sent."""
    from PIL import ImageGrab
    W, H = 160, 128
    prev = None
    sock = None
    frames, t0 = 0, time.time()
    while True:
        shot = ImageGrab.grab().convert("RGB").resize((W, H))
        rows = []
        px = list(shot.getdata())
        for y in range(H):
            row = bytearray()
            for r, g, b in px[y*W:(y+1)*W]:
                v = ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)
                row += bytes([v & 0xFF, (v >> 8) & 0xFF])
            rows.append(bytes(row))
        changed = [y for y in range(H) if prev is None or rows[y] != prev[y]]
        prev = rows
        try:
            if sock is None:
                sock = socket.create_connection((SCREEN_IP, 8080), timeout=5)
                sock.setsockopt(socket.IPPROTO_TCP, socket.TCP_NODELAY, 1)
                prev = None  # force full frame on new connection
                continue
            # group consecutive changed rows into blocks
            i = 0
            while i < len(changed):
                y0 = changed[i]; y1 = y0
                while i + 1 < len(changed) and changed[i+1] == y1 + 1:
                    i += 1; y1 = changed[i]
                data = b"".join(rows[y0:y1+1])
                sock.sendall(bytes([y0, y1-y0+1, len(data) & 0xFF, len(data) >> 8]) + data)
                i += 1
        except Exception as e:
            print("frame fail:", e)
            try: sock.close()
            except Exception: pass
            sock = None; prev = None; time.sleep(1); continue
        frames += 1
        if time.time() - t0 >= 5:
            print(f"{frames/5:.1f} FPS"); frames, t0 = 0, time.time()

if __name__ == "__main__":
    cmd = sys.argv[1] if len(sys.argv) > 1 else "stats"
    if cmd == "stats": stats()
    elif cmd == "text": text(" ".join(sys.argv[2:]))
    elif cmd == "image": image(sys.argv[2])
    elif cmd == "monitor": monitor()
