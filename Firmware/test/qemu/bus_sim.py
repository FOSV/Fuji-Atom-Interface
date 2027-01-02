"""Simulates the Fuji indoor unit on the serial port of the emulator.

It also plays the wired remote: "remote" in the state is "master" (default), "slave" or "" (none).
With a Master remote the Atom must be the Slave, and gets a frame 0.3 s after its answer. Without
one the unit calls the Master: the first answer must be a login. How the unit talks to a Master is
taken from lib/FujiHeatPump, it was never compared with a real unit. A write from the Atom changes
the state after DELAY seconds, as on the real unit. The state can be read and changed on the
control port: one JSON line for each request.
"""
import json
import socket
import sys
import threading
import time

DELAY = 2.0
state = dict(on=0, mode=3, temp=24, fan=0, eco=0, swing=0, room=26, error=0,
             half=0, sensor=1, hswing=0, standby=0, filter=0, errcode=0, remote="master")
writes = []
answers = {}     # frames received from the Atom, by source and type
turn = 0
logged = False   # the unit has received the login of a Master


def frame(source, dest):
    s = state
    unit = source == 0
    f = [source, dest | 128, s["standby"] << 3 if unit else 0, s["on"] | s["mode"] << 1 | s["fan"] << 4 | s["error"] << 7,
         s["temp"] | s["eco"] << 7, s["sensor"] << 7 | s["hswing"] << 4 | s["swing"] << 2, s["room"] << 1 | (logged if unit else s["half"]),
         s["filter"] << 6 if unit else 0]
    return bytes(b ^ 0xFF for b in f)


def unit_frame():
    """State of the unit, or now and then its error code."""
    global turn
    turn += 1
    if state["errcode"] and turn % 4 == 0:
        return bytes(b ^ 0xFF for b in [0, 32 | 128, 1 << 4, 1, state["errcode"], 0, 0, 0])
    return frame(0, 32)


def apply(new):
    state.update(new)


def bus(port):
    global logged
    srv = socket.create_server(("127.0.0.1", port))
    while True:
        c, _ = srv.accept()
        c.setsockopt(socket.IPPROTO_TCP, socket.TCP_NODELAY, 1)
        try:
            while True:
                c.settimeout(None)
                remote = state["remote"]
                if remote == "master":
                    c.sendall(unit_frame())          # heard by the Atom, not for it
                    time.sleep(0.4)
                    c.sendall(frame(32, 33))
                else:
                    c.sendall(frame(0, 32))
                c.settimeout(0.7)                    # time to answer; the emulator can be slow
                buf = b""
                try:
                    while len(buf) < 8:
                        d = c.recv(8 - len(buf))
                        if not d:
                            raise ConnectionError
                        buf += d
                except socket.timeout:
                    logged = False
                    continue
                c.sendall(buf)                       # one wire: the Atom hears itself
                f = [b ^ 0xFF for b in buf]
                kind = "%d:%d" % (f[0], f[2] >> 4 & 3)
                answers[kind] = answers.get(kind, 0) + 1
                if f[2] >> 4 & 3 == 2:
                    logged = True
                if remote == "slave":
                    time.sleep(0.3)
                    c.sendall(frame(33, 1))
                if f[2] & 8:
                    new = dict(on=f[3] & 1, mode=f[3] >> 1 & 7, fan=f[3] >> 4 & 7, temp=f[4] & 127,
                               eco=f[4] >> 7, swing=f[5] >> 2 & 1, hswing=f[5] >> 4 & 1, sensor=f[5] >> 7)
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
        c.sendall(json.dumps(dict(state=state, writes=writes, answers=answers)).encode() + b"\n")
        c.close()


threading.Thread(target=bus, args=(int(sys.argv[1]),), daemon=True).start()
control(int(sys.argv[2]))
