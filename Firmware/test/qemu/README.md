# Firmware in the emulator

Runs the firmware on a computer (Linux) with [Espressif's QEMU](https://github.com/espressif/qemu/releases),
a simulated indoor unit and a network interface that a Matter controller can reach.

- `fake_wifi.c`: replaces the WiFi driver, which QEMU does not emulate, with one that uses QEMU's Ethernet card
- `wraps.txt`: functions replaced
- `bus_sim.py`: simulated indoor unit, `python3 bus_sim.py <bus port> <control port>`

```bash
pio run -e qemu
cp .pio/build/qemu/firmware.factory.bin flash.bin && truncate -s 4M flash.bin

# as root: network for the emulator, with a DHCP server
ip tuntap add tap0 mode tap && ip addr add 10.9.0.1/24 dev tap0 && ip link set tap0 up
dnsmasq --interface=tap0 --bind-interfaces --port=0 --dhcp-range=10.9.0.50,10.9.0.60,1h

python3 test/qemu/bus_sim.py 7001 7002 &
qemu-system-xtensa -display none -machine esp32 -accel tcg,thread=single \
  -drive file=flash.bin,if=mtd,format=raw \
  -global driver=timer.esp32.timg,property=wdt_disable,value=true \
  -nic tap,model=open_eth,ifname=tap0,script=no,downscript=no \
  -serial file:serial.log -serial null -serial tcp:127.0.0.1:7001
```

The web app is at `http://<address given by dnsmasq>:8080`. To read or change the state of the unit send a JSON line
to the control port: `echo '{"on":1,"temp":22}' | nc -q1 127.0.0.1 7002`.

To turn the router off (with a reason, for example 200 or 2) and on again:

```python
import socket
def router(on, reason=200):
    s = socket.socket(socket.AF_PACKET, socket.SOCK_RAW); s.bind(("tap0", 0))
    s.send(b"\xff" * 6 + bytes([2, 0, 0, 0, 0, 1, 0x88, 0xB5, on, reason]) + bytes(46))
```

When the firmware restarts it prints `[restart]` and waits: start QEMU again with the same `flash.bin`.

What this does not tell: free memory (the real WiFi driver takes a large part of it), radio, timing and the behaviour
of the commercial apps.

## After a crash

- The network of the emulator does not survive a warm restart: after a crash stop QEMU and start it again with the same flash image.
- ESP-IDF checks the crash report at every start, 32 bytes at a time. This is very slow in the emulator: the start takes
  about 5 minutes for a 23 KB report, twice because the firmware checks it too. It looks like a hang, but it is not.
