"""Simulates the Fuji indoor unit on the serial port of the emulator.

Status frames to the secondary controller (the Atom), 0.3 s after its answer. A write from
the Atom changes the state after DELAY seconds, as on the real unit. The state
can be read and changed on the control port: one JSON line for each request.
"""
import json
import socket
import sys
import threading
import time

DELAY = 2.0
state = dict(on=0, mode=3, temp=24, fan=0, eco=0, swing=0, room=26, error=0)
writes = []


def frame():
    s = state
    f = [1, 33, 0, s["on"] | s["mode"] << 1 | s["fan"] << 4 | s["error"] << 7,
         s["temp"] | s["eco"] << 7, s["swing"] << 2, s["room"] << 1, 0]
    return bytes(b ^ 0xFF for b in f)


def apply(new):
    state.update(new)


def bus(port):
    srv = socket.create_server(("127.0.0.1", port))
    while True:
        c, _ = srv.accept()
        c.setsockopt(socket.IPPROTO_TCP, socket.TCP_NODELAY, 1)
        try:
            while True:
                c.settimeout(None)
                c.sendall(frame())
                c.settimeout(0.7)                    # time to answer; the emulator can be slow
                buf = b""
                try:
                    while len(buf) < 8:
                        d = c.recv(8 - len(buf))
                        if not d:
                            raise ConnectionError
                        buf += d
                except socket.timeout:
                    continue
                c.sendall(buf)                       # one wire: the Atom hears itself
                f = [b ^ 0xFF for b in buf]
                if f[2] & 8:
                    new = dict(on=f[3] & 1, mode=f[3] >> 1 & 7, fan=f[3] >> 4 & 7, temp=f[4] & 127,
                               eco=f[4] >> 7, swing=f[5] >> 2 & 1)
                    writes.append(dict(new, step=f[5] >> 1 & 1))
                    threading.Timer(DELAY, apply, [new]).start()
                time.sleep(0.3)
        except OSError:
            pass


def control(port):
    srv = socket.create_server(("127.0.0.1", port))
    while True:
        c, _ = srv.accept()
        line = c.makefile().readline()
        state.update(json.loads(line or "{}"))
        c.sendall(json.dumps(dict(state=state, writes=writes)).encode() + b"\n")
        c.close()


threading.Thread(target=bus, args=(int(sys.argv[1]),), daemon=True).start()
control(int(sys.argv[2]))
