#!/usr/bin/env python3
"""
Hardware-in-the-loop test of the M18 bridge: a real bridge on a real battery, tested from the PC
over USB and Bluetooth LE (the same commands the PC software and the app use).

Setup (once):
    python -m venv esp32-bridge/test/.venv
    esp32-bridge/test/.venv/Scripts/pip install pyserial bleak        (Linux/macOS: .venv/bin/pip)

Run (bridge on a battery, USB to the PC, Bluetooth on):
    esp32-bridge/test/.venv/Scripts/python esp32-bridge/test/hil_bridge.py [--port COM8] [--no-ble] [--no-restart]

What the test leaves alone:
  - Nothing is written to the battery (no NOTE).
  - Settings (Wi-Fi, password, host name, LED, power, cloud) are not changed: only their input checks
    and the lock over Bluetooth are tested, with values that are rejected before anything is saved.
  - Read-outs the test stores in the bridge's history are deleted again.
The battery line is left idle (J2 low) at the end. Exit code 0 = everything passed.
"""

import argparse
import asyncio
import json
import re
import sys
import time

import serial
import serial.tools.list_ports

try:
    from bleak import BleakClient, BleakScanner
except ImportError:  # BLE tests are skipped without bleak
    BleakClient = BleakScanner = None

ESPRESSIF_VID = 0x303A
NUS_SERVICE = "6e400001-b5a3-f393-e0a9-e50e24dcca9e"
NUS_RX = "6e400002-b5a3-f393-e0a9-e50e24dcca9e"     # written by the PC / phone
NUS_TX = "6e400003-b5a3-f393-e0a9-e50e24dcca9e"     # notifications from the bridge
SCAN_TIMEOUT = 90                                     # one read-out takes 10-20 s


class Fail(Exception):
    pass


class Skip(Exception):
    pass


def check(cond, msg):
    if not cond:
        raise Fail(msg)


def ok_json(reply, what):
    check(reply.startswith("OK "), f"{what}: {reply[:200]}")
    try:
        return json.loads(reply[3:])
    except ValueError as e:
        raise Fail(f"{what}: kein gültiges JSON ({e}): {reply[:120]}…{reply[-80:]}")


# ------------------------------------------------------------------------------------------ USB
class Usb:
    """Bridge on native USB (HWCDC). DTR/RTS stay off: toggling them can reset the ESP32-S3."""

    def __init__(self, port):
        self.port = port
        self.s = None
        self.console = []          # status lines the bridge prints between replies
        self.open()

    def open(self, wait=15.0):
        end = time.time() + wait
        while True:
            try:
                s = serial.Serial()
                s.port, s.baudrate, s.timeout = self.port, 115200, 0.1
                s.dtr = s.rts = False
                s.open()
                self.s = s
                break
            except serial.SerialException:
                if time.time() > end:
                    raise
                time.sleep(0.3)
        time.sleep(0.3)
        self.s.reset_input_buffer()

    def close(self):
        if self.s:
            try:
                self.s.close()
            except Exception:
                pass
            self.s = None

    def cmd(self, line, timeout=8.0):
        """Sends one command line and returns the reply line (the first line starting with OK/ERR)."""
        self.s.reset_input_buffer()
        self.s.write((line + "\r\n").encode())
        self.s.flush()
        buf = b""
        end = time.time() + timeout
        while time.time() < end:
            buf += self.s.read(65536)
            while b"\n" in buf:
                raw, buf = buf.split(b"\n", 1)
                t = raw.decode("utf-8", "replace").strip()
                if t.startswith("OK") or t.startswith("ERR"):
                    return t
                if t:
                    self.console.append(t)
        raise Fail(f"USB: keine Antwort auf {line[:40]!r} in {timeout:.0f} s")

    def info(self):
        return ok_json(self.cmd("INFO"), "INFO")


def find_port():
    ports = [p for p in serial.tools.list_ports.comports() if p.vid == ESPRESSIF_VID]
    if len(ports) != 1:
        names = ", ".join(p.device for p in ports) or "keiner"
        sys.exit(f"Brücke nicht eindeutig gefunden (Espressif-USB-Ports: {names}) – --port angeben")
    return ports[0].device


# ------------------------------------------------------------------------------------------ BLE
class Ble:
    """Bridge over Bluetooth LE (Nordic UART Service): one text line per command, like USB."""

    def __init__(self):
        self.client = None
        self.lines = asyncio.Queue()
        self._buf = b""

    async def find(self, name, timeout=15.0):
        def match(d, adv):
            uuids = [u.lower() for u in (adv.service_uuids or [])]
            return (adv.local_name or d.name) == name and NUS_SERVICE in uuids
        return await BleakScanner.find_device_by_filter(match, timeout=timeout)

    async def connect(self, dev, attempts=3):
        for i in range(attempts):        # right after a restart of the bridge Windows may drop the first try
            try:
                self.client = BleakClient(dev)
                await self.client.connect()
                self._buf = b""
                self.lines = asyncio.Queue()
                await self.client.start_notify(NUS_TX, self._on_notify)
                return
            except Exception:
                try:
                    await self.client.disconnect()
                except Exception:
                    pass
                if i == attempts - 1:
                    raise
                await asyncio.sleep(2.0)

    async def disconnect(self):
        if self.client and self.client.is_connected:
            await self.client.disconnect()
        self.client = None

    def _on_notify(self, _handle, data):
        self._buf += bytes(data)
        while b"\n" in self._buf:
            raw, self._buf = self._buf.split(b"\n", 1)
            self.lines.put_nowait(raw.decode("utf-8", "replace").strip())

    def payload(self):
        mtu = getattr(self.client, "mtu_size", 23) or 23
        return max(20, min(180, mtu - 3))

    async def write(self, data):
        n = self.payload()
        for i in range(0, len(data), n):
            await self.client.write_gatt_char(NUS_RX, data[i:i + n], response=True)

    def drain(self):
        while not self.lines.empty():
            self.lines.get_nowait()

    async def reply(self, timeout=8.0, prog=None):
        """Next OK/ERR line; PROG lines go into `prog`."""
        loop = asyncio.get_running_loop()
        end = loop.time() + timeout
        while True:
            left = end - loop.time()
            if left <= 0:
                raise Fail(f"BLE: keine Antwort in {timeout:.0f} s")
            try:
                t = await asyncio.wait_for(self.lines.get(), left)
            except asyncio.TimeoutError:
                raise Fail(f"BLE: keine Antwort in {timeout:.0f} s")
            if t.startswith("PROG "):
                if prog is not None:
                    prog.append(int(t[5:]))
                continue
            if t.startswith("OK") or t.startswith("ERR"):
                return t

    async def cmd(self, line, timeout=8.0, prog=None):
        self.drain()
        await self.write((line + "\n").encode())
        return await self.reply(timeout, prog)


# --------------------------------------------------------------------------------------- runner
class Runner:
    def __init__(self):
        self.results = []

    async def run(self, group, name, fn, *args):
        t0 = time.time()
        try:
            r = fn(*args)
            if asyncio.iscoroutine(r):
                r = await r
            status, detail = "OK", r or ""
        except Skip as e:
            status, detail = "SKIP", str(e)
        except Fail as e:
            status, detail = "FEHLER", str(e)
        except Exception as e:  # a crash in the test is a failure too
            status, detail = "FEHLER", f"{type(e).__name__}: {e}"
        dt = time.time() - t0
        self.results.append((status, group, name, detail))
        print(f"[{status:6}] {group:4} {name} ({dt:.1f} s){' – ' + str(detail) if detail else ''}", flush=True)
        return status == "OK"

    def summary(self):
        n = {s: sum(1 for r in self.results if r[0] == s) for s in ("OK", "FEHLER", "SKIP")}
        print(f"\n{n['OK']} ok, {n['FEHLER']} Fehler, {n['SKIP']} übersprungen")
        for status, group, name, detail in self.results:
            if status == "FEHLER":
                print(f"  FEHLER {group} {name}: {detail}")
        return n["FEHLER"] == 0


# ---------------------------------------------------------------------------------------- tests
class Ctx:
    version = None
    info = None
    scan = None            # USB read-out (reference for serial number and model)
    created = None         # history ids this test stored and has not deleted yet
    usb0 = (0, 0)          # usb_kicks, usb_dropped at the start

    def __init__(self):
        self.created = []


def delete_created(usb, ctx):
    for hid in list(ctx.created):
        if usb.cmd(f"HDEL {hid}") == "OK":
            ctx.created.remove(hid)


def usb_tests(usb, ctx):
    def ping():
        r = usb.cmd("PING")
        m = re.fullmatch(r"OK M18BRIDGE (\S+)", r)
        check(m, r)
        ctx.version = m.group(1)
        return r

    def info():
        d = usb.info()
        for k in ("version", "line", "board", "heap_kb", "psram_kb", "storage", "ble", "uptime_s", "reset_reason"):
            check(k in d, f"Feld {k!r} fehlt")
        check(d["version"] == ctx.version, f"Version {d['version']} ≠ PING {ctx.version}")
        check(d["psram_kb"] > 0, "kein PSRAM")
        check(d["heap_kb"] >= 60, f"wenig freier Speicher: {d['heap_kb']} KB")
        ctx.info = d
        ctx.usb0 = (d.get("usb_kicks", 0), d.get("usb_dropped", 0))
        return (f"{d['board']}, Heap {d['heap_kb']} KB, PSRAM {d['psram_kb']} KB, Speicher {d['storage']}, "
                f"Display {d.get('display', '-')}, BLE {d['ble']}, Neustart: {d['reset_reason']}")

    def storage():
        check(ctx.info and ctx.info["storage"] not in ("none", ""),
              "kein Dateisystem – Messungen werden nicht gespeichert")
        st = ok_json(usb.cmd("HSTAT"), "HSTAT")
        return f"{ctx.info['storage']}, {st.get('count')} Messungen, {st.get('free_kb')} von {st.get('total_kb')} KB frei"

    def errors():
        cases = [("GIBTSNICHT", "ERR UNKNOWN"), ("X" * 130, "ERR TOOLONG"), ("READ 1", "ERR ARGS"),
                 ("READ 0x10000 5", "ERR ARGS"), ("TIME 5", "ERR ARGS"), ("SHOW lila", "ERR ARGS"),
                 ("NOTE 0x0010 0x41", "ERR"),          # outside the note area: refused before anything is sent
                 ("PASS ab", "ERR PASSWORD"), ("WIFI " + "x" * 33, "ERR SSID"), ("HOST !!!", "ERR HOST"),
                 ("HGET 999999", "ERR"), ("API GET /api/gibtsnicht", "ERR 404")]
        for line, want in cases:
            r = usb.cmd(line)
            check(r.startswith(want), f"{line[:24]!r} → {r[:80]!r}, erwartet {want}")
        return f"{len(cases)} Fehlerfälle richtig abgewiesen"

    def time_cmd():
        now = int(time.time())
        r = usb.cmd(f"TIME {now}")
        m = re.fullmatch(r"OK (\d+)", r)
        check(m, r)
        check(abs(int(m.group(1)) - now) < 15, f"Uhr der Brücke weicht ab: {int(m.group(1)) - now} s")
        return f"Uhr gestellt ({int(m.group(1)) - now:+d} s)"

    def line():
        check(usb.cmd("IDLE") == "OK", "IDLE")
        check(usb.info()["line"] == "idle", "Leitung nicht idle")
        check(usb.cmd("READ 0x0004 5").startswith("ERR IDLE"), "READ bei Leitung idle nicht abgewiesen")
        check(usb.cmd("HIGH") == "OK", "HIGH")
        check(usb.info()["line"] == "active", "Leitung nicht active")
        check(usb.cmd("IDLE") == "OK", "IDLE")
        return "IDLE/HIGH schalten, READ nur bei aktiver Leitung"

    def sync():
        r = usb.cmd("RESET", 12)
        check(r == "OK ACK", f"Akku antwortet nicht auf den Sync ({r}) – Akku aufgesteckt?")
        return r

    def read_serial():
        try:
            check(usb.cmd("RESET", 12) == "OK ACK", "kein Sync")
            first = None
            # single READs with pauses in between, the way m18_bridge.py and a user at the console send
            # them: the pack ends its session after a short pause, the bridge must wake it again itself
            for i, pause in enumerate((0, 0.3, 1.0, 0.05)):
                time.sleep(pause)
                r = usb.cmd("READ 0x0004 5")
                check(re.fullmatch(r"OK [0-9A-F]{4,}", r), f"READ {i + 1} nach {pause} s Pause: {r}")
                check(not r[3:].startswith("82"), f"Akku lehnt ab: {r}")
                first = first or r
                check(r == first, f"READ {i + 1} liefert andere Daten: {r} ≠ {first}")
            return f"4 einzelne READs mit Pausen, Rohdaten {first[3:]}"
        finally:
            usb.cmd("IDLE")

    def scan_nostore():
        st0 = usb.cmd("HSTAT")
        d = ok_json(usb.cmd("SCAN NOSTORE", SCAN_TIMEOUT), "SCAN NOSTORE")
        check(d.get("ok") is True, f"Auslesen fehlgeschlagen: {d.get('error')}")
        check(d.get("eserial"), "keine Seriennummer im Ergebnis")
        check(d.get("blocks_ok", 0) > 0, "keine Blöcke gelesen")
        check(d.get("checksum_mismatch", 0) == 0, f"{d['checksum_mismatch']} Prüfsummenfehler")
        check("history_id" not in d, "NOSTORE hat trotzdem gespeichert")
        check(usb.cmd("HSTAT") == st0, "Verlauf hat sich bei NOSTORE geändert")
        check(usb.info()["line"] == "idle", "Leitung nach dem Auslesen nicht idle")
        ctx.scan = d
        w = d.get("warnings") or []
        return (f"{d['eserial']} {d.get('model')}, {d['blocks_ok']}/{d['blocks_total']} Blöcke "
                f"({d.get('blocks_unsupported')} nicht unterstützt), {d['retries']} Wiederholungen, "
                f"{d['duration_ms'] / 1000:.1f} s" + (f", Warnungen: {'; '.join(map(str, w))}" if w else ""))

    def history():
        st0 = ok_json(usb.cmd("HSTAT"), "HSTAT")
        for _ in range(2):                             # two read-outs: a new one must not push out the last
            d = ok_json(usb.cmd("SCAN", SCAN_TIMEOUT), "SCAN")
            check(d.get("ok") is True, f"Auslesen fehlgeschlagen: {d.get('error')}")
            hid = d.get("history_id")
            check(hid, "Messung wurde nicht gespeichert (kein history_id)")
            ctx.created.append(hid)
        first = ctx.created[-2]
        st1 = ok_json(usb.cmd("HSTAT"), "HSTAT")
        check(st1["count"] == st0["count"] + 2, f"Anzahl nach 2 Messungen {st0['count']} → {st1['count']}")
        check(usb.cmd(f"HGET {first}").startswith("OK"), f"erste Messung {first} schon verdrängt")
        check(usb.cmd(f"HDEL {first}") == "OK", "HDEL")
        ctx.created.remove(first)
        lst = ok_json(usb.cmd("HLIST 0 100 all"), "HLIST")
        check(hid in [it.get("id") for it in lst.get("items", [])], f"{hid} fehlt in HLIST")
        g = ok_json(usb.cmd(f"HGET {hid}"), "HGET")
        check(g["scan"].get("eserial") == d["eserial"], "HGET liefert andere Seriennummer")
        check(g["meta"].get("synced") is False, "neue Messung schon als übernommen markiert")
        check(usb.cmd(f"HACK {hid}") == "OK", "HACK")
        g = ok_json(usb.cmd(f"HGET {hid}"), "HGET")
        check(g["meta"].get("synced") is True, f"HACK nicht vermerkt: synced={g['meta'].get('synced')}")
        check(usb.cmd(f"HDEL {hid}") == "OK", "HDEL")
        ctx.created.remove(hid)
        check(usb.cmd(f"HGET {hid}").startswith("ERR NOTFOUND"), "nach HDEL noch vorhanden")
        st2 = ok_json(usb.cmd("HSTAT"), "HSTAT")
        check(st2["count"] == st0["count"], f"Anzahl nach HDEL {st2['count']}, vorher {st0['count']}")
        return f"Messung {hid} gespeichert, gelistet, gelesen, quittiert, gelöscht"

    def api():
        paths = ["/api/info", "/api/status", "/api/wifi", "/api/history/stats", "/api/log?n=5", "/api/cloud",
                 "/api/last"]
        got = {}
        for p in paths:
            got[p] = ok_json(usb.cmd(f"API GET {p}"), f"API GET {p}")
        check(got["/api/status"].get("reading") is False, "status: liest noch")
        if ctx.scan:
            check(got["/api/last"].get("eserial") == ctx.scan["eserial"], "/api/last ≠ letzte Messung")
        check(len(got["/api/log?n=5"].get("lines", [])) == 5, "/api/log n=5 liefert nicht 5 Zeilen")
        return f"{len(paths)} Pfade"

    def log():
        d = ok_json(usb.cmd("LOG 60"), "LOG")
        lines = d.get("lines") or []
        check(lines, "Protokoll leer")
        bad = [l for l in lines if "FEHLER" in l]
        return f"Start B{d['boot']}, {d['total']} Zeilen" + (f", Fehlerzeilen: {len(bad)}" if bad else "")

    def show():
        for st in ("good", "watch", "weak", "fail"):
            check(usb.cmd(f"SHOW {st}") == "OK", f"SHOW {st}")
        return "LED-Ergebnisse angezeigt"

    def cloud():
        d = ok_json(usb.cmd("CLOUD"), "CLOUD")
        check("configured" in d and "pending" in d, f"Felder fehlen: {d}")
        return f"verknüpft: {'ja' if d['configured'] else 'nein'}, online: {'ja' if d.get('online') else 'nein'}"

    def usb_out():
        d = usb.info()
        if "usb_kicks" not in d:
            raise Skip("Firmware ohne USB-Zähler")
        kicks, dropped = d["usb_kicks"] - ctx.usb0[0], d["usb_dropped"] - ctx.usb0[1]
        check(dropped == 0, f"{dropped} Byte Antwort verworfen, obwohl der PC liest")
        return f"nichts verworfen, {kicks} hängende Antworten vom Sicherheitsnetz angestoßen"

    return [("Erkennung (PING)", ping), ("Status (INFO)", info), ("Speicher (Dateisystem)", storage),
            ("Fehlerfälle", errors), ("Uhr (TIME)", time_cmd), ("Akku-Leitung IDLE/HIGH", line),
            ("Akku wecken (RESET)", sync), ("Register lesen (READ)", read_serial),
            ("Auslesen ohne Speichern", scan_nostore), ("Verlauf (SCAN, HLIST, HGET, HACK, HDEL)", history),
            ("Web-API über USB", api), ("Protokoll (LOG)", log), ("LED-Ergebnis (SHOW)", show),
            ("Cloud-Status", cloud), ("USB-Ausgabe (Puffer)", usb_out)]


def ble_tests(ble, usb, ctx, name_holder):
    async def find_connect():
        if BleakClient is None:
            raise Skip("bleak nicht installiert")
        name = (ctx.info or usb.info())["ble"]
        name_holder.append(name)
        dev = await ble.find(name)
        check(dev, f"{name} nicht gefunden (Bluetooth am PC an?)")
        await ble.connect(dev)
        check(usb.info().get("ble_connected") is True, "Brücke meldet keine Verbindung")
        return f"{name} ({dev.address}), MTU {getattr(ble.client, 'mtu_size', '?')}"

    def need():
        if not ble.client or not ble.client.is_connected:
            raise Skip("keine BLE-Verbindung")

    async def ping():
        need()
        r = await ble.cmd("PING")
        check(r == f"OK M18BRIDGE {ctx.version}", r)
        return r

    async def framing():
        need()
        ble.drain()
        await ble.write(b"PI")
        await asyncio.sleep(0.3)
        await ble.write(b"NG\n")
        check((await ble.reply()).startswith("OK M18BRIDGE"), "geteilte Zeile")
        await ble.write(b"PING\nINFO\n")
        a, b = await ble.reply(), await ble.reply()
        check(a.startswith("OK M18BRIDGE") and b.startswith("OK {"), "zwei Zeilen in einem Paket")
        r = await ble.cmd("X" * 800)                    # the bridge takes lines up to 700 characters
        check(r == "ERR TOOLONG", f"überlange Zeile: {r[:80]}")
        check((await ble.cmd("PING")).startswith("OK M18BRIDGE"), "nach überlanger Zeile")
        return "geteilte Zeile, zwei Befehle in einem Paket, überlange Zeile"

    async def info_big():
        need()
        d = ok_json(await ble.cmd("INFO"), "BLE INFO")
        check(d.get("ble_connected") is True, "ble_connected nicht true")
        log = ok_json(await ble.cmd("LOG 60", 15), "BLE LOG 60")
        check(len(log.get("lines", [])) > 0, "LOG leer")
        n = len(json.dumps(log))
        return f"INFO und LOG ({n} Byte) vollständig"

    async def api():
        need()
        paths = ["/api/info", "/api/status", "/api/wifi", "/api/history/stats", "/api/log?n=5", "/api/cloud",
                 "/api/last"]
        for p in paths:
            ok_json(await ble.cmd(f"API GET {p}", 10), f"BLE API GET {p}")
        check((await ble.cmd("API GET /api/gibtsnicht")).startswith("ERR 404"), "unbekannter Pfad")
        return f"{len(paths)} Pfade"

    async def locked():
        need()
        if usb.info().get("unlocked"):
            raise Skip("Brücke ist gerade entsperrt (BOOT gedrückt)")
        # values that would be rejected anyway, so nothing can change even if the lock failed
        cases = [("PASS ab", "ERR LOCKED"), ("WIFI " + "x" * 33, "ERR LOCKED"), ("HOST !!!", "ERR LOCKED"),
                 ("RESTART", "ERR LOCKED"), ("CLOUD OFF", "ERR LOCKED"),
                 ("API POST /api/password pass=ab", "ERR 403"), ("API POST /api/log/clear", "ERR 403")]
        for line, want in cases:
            r = await ble.cmd(line)
            check(r.startswith(want), f"{line!r} → {r[:80]!r}, erwartet {want}")
        return f"{len(cases)} Einstellungen gesperrt"

    async def battery():
        need()
        try:
            check(await ble.cmd("RESET", 12) == "OK ACK", "kein Sync über BLE")
            r = await ble.cmd("READ 0x0004 5")
            check(re.fullmatch(r"OK [0-9A-F]{4,}", r), r)
        finally:
            await ble.cmd("IDLE")
        return "RESET + READ über Bluetooth"

    async def scan():
        need()
        check(await ble.cmd("META HIL-Test|automatischer Test vom PC") == "OK", "META")
        prog = []
        d = ok_json(await ble.cmd("SCAN", SCAN_TIMEOUT, prog), "BLE SCAN")
        hid = d.get("history_id")
        if hid:
            ctx.created.append(hid)
        check(d.get("ok") is True, f"Auslesen fehlgeschlagen: {d.get('error')}")
        if ctx.scan:
            check(d.get("eserial") == ctx.scan["eserial"], f"Seriennummer {d.get('eserial')} ≠ USB {ctx.scan['eserial']}")
        check(prog, "keine PROG-Zeilen")
        check(prog == sorted(prog) and max(prog) <= 100, f"Fortschritt nicht steigend: {prog}")
        check(prog[0] < 50, f"Fortschritt beginnt bei {prog[0]} % (Rest vom letzten Auslesen?)")
        check(d.get("scan_id"), "scan_id fehlt")
        if ctx.info and ctx.info["storage"] not in ("none", ""):
            check(hid, "nicht im Verlauf gespeichert")
            g = ok_json(usb.cmd(f"HGET {hid}"), "HGET")
            check(g["meta"].get("loc") == "HIL-Test", f"Standort aus META fehlt: {g['meta'].get('loc')!r}")
        delete_created(usb, ctx)
        return (f"{d['eserial']}, Fortschritt {prog[0]}→{prog[-1]} % in {len(prog)} Schritten, "
                f"{d['duration_ms'] / 1000:.1f} s" + (f", gespeichert als {hid} (wieder gelöscht)" if hid else ""))

    async def busy():
        need()
        ble.drain()
        await ble.write(b"SCAN\n")                     # read-out over Bluetooth, in the background
        await asyncio.sleep(1.5)
        hid = None
        try:
            t0 = time.time()
            r = await ble.cmd("SCAN")
            check(r.startswith("ERR BUSY"), f"zweites BLE-SCAN während des Auslesens: {r[:80]}")
            r = await ble.cmd("RESET")
            check(r.startswith("ERR BUSY"), f"BLE-RESET während des Auslesens: {r[:80]}")
            check(time.time() - t0 < 5, f"Abweisen dauerte {time.time() - t0:.1f} s")
            check((await ble.cmd("PING")).startswith("OK"), "BLE antwortet während des Auslesens nicht")
            t1 = time.time()
            st = ok_json(usb.cmd("API GET /api/status", 3), "USB /api/status")
            check(st.get("reading") is True, f"/api/status meldet kein laufendes Auslesen: {st}")
            check(usb.cmd("PING", 3).startswith("OK"), "USB PING während des Auslesens")
            check(time.time() - t1 < 3, "USB während des Auslesens langsam")
            prog = []
            d = ok_json(await ble.reply(SCAN_TIMEOUT, prog), "BLE SCAN")
            hid = d.get("history_id")
            check(d.get("ok") is True, f"Auslesen gestört: {d.get('error')}")
            check(prog, "keine PROG-Zeilen während der Zwischenbefehle")
        finally:
            if hid:
                ctx.created.append(hid)
                delete_created(usb, ctx)
        return "zweites Auslesen und RESET sofort abgewiesen, BLE und USB bleiben bedienbar"

    async def reconnect():
        need()
        # Windows keeps the radio link open after disconnect() (even after the program ended), so the
        # bridge usually still counts it as connected. It must stay visible anyway (a phone could not
        # find it otherwise) and take a new connection.
        await ble.disconnect()
        await asyncio.sleep(1.0)
        held = usb.info().get("ble_connected")
        dev = await ble.find(name_holder[0])
        check(dev, "nach dem Trennen nicht sichtbar" + (" (Windows hält die Verbindung noch)" if held else ""))
        await ble.connect(dev)
        check((await ble.cmd("PING")).startswith("OK"), "PING nach Neuverbindung")
        check(usb.info().get("ble_connected") is True, "Brücke meldet nach Neuverbindung keine Verbindung")
        return ("getrennt, sichtbar geblieben, neu verbunden"
                + (" (Windows hielt die Funkverbindung)" if held else " (Brücke hat die Trennung erkannt)"))

    return [("Finden und verbinden", find_connect), ("Erkennung (PING)", ping), ("Zeilen über BLE", framing),
            ("Große Antworten (INFO, LOG)", info_big), ("Web-API über BLE", api),
            ("Einstellungen gesperrt", locked), ("Akku (RESET, READ)", battery),
            ("Auslesen mit Fortschritt (META, SCAN)", scan), ("Gleichzeitig USB und BLE", busy),
            ("Trennen und neu verbinden", reconnect)]


def restart_test(usb, ctx):
    def restart():
        hid = None
        if ctx.info and ctx.info["storage"] not in ("none", ""):   # a stored read-out must survive the restart
            d = ok_json(usb.cmd("SCAN", SCAN_TIMEOUT), "SCAN vor dem Neustart")
            hid = d.get("history_id")
            check(hid, "Messung vor dem Neustart nicht gespeichert")
            ctx.created.append(hid)
        r = usb.cmd("RESTART")
        check(r.startswith("OK"), r)
        usb.close()
        time.sleep(3.0)
        usb.open(wait=20.0)
        end = time.time() + 15
        while True:
            try:
                p = usb.cmd("PING", 2)
                break
            except Fail:
                if time.time() > end:
                    raise Fail("nach RESTART keine Antwort (hängt im Bootloader?)")
        check(p.startswith("OK M18BRIDGE"), p)
        d = usb.info()
        check(d["uptime_s"] < 30, f"Uptime {d['uptime_s']} s – kein Neustart?")
        log = ok_json(usb.cmd("LOG 60"), "LOG")
        check(any("RESTART" in l for l in log["lines"]), "Neustart nicht im Protokoll")
        check(d["storage"] == ctx.info["storage"], f"Speicher nach Neustart: {d['storage']}")
        if hid:
            g = ok_json(usb.cmd(f"HGET {hid}"), "HGET nach dem Neustart")
            check(g["scan"].get("eserial") == (ctx.scan or g["scan"]).get("eserial"), "Messung nach Neustart verändert")
            delete_created(usb, ctx)
        return (f"neu gestartet (Grund: {d['reset_reason']}), Speicher {d['storage']}"
                + (f", Messung {hid} hat den Neustart überstanden" if hid else ""))
    return [("Neustart (RESTART)", restart)]


async def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--port", help="USB-Port der Brücke (Standard: einziger Espressif-Port)")
    ap.add_argument("--no-ble", action="store_true", help="Bluetooth-Tests auslassen")
    ap.add_argument("--no-restart", action="store_true", help="RESTART-Test auslassen")
    args = ap.parse_args()

    port = args.port or find_port()
    print(f"Brücke an {port}\n")
    usb = Usb(port)
    ctx = Ctx()
    run = Runner()
    ble = Ble()
    try:
        for name, fn in usb_tests(usb, ctx):
            await run.run("USB", name, fn)
        if args.no_ble:
            print("[SKIP  ] BLE  alle Tests (--no-ble)")
        else:
            name_holder = []
            for name, fn in ble_tests(ble, usb, ctx, name_holder):
                await run.run("BLE", name, fn)
        if not args.no_restart:
            for name, fn in restart_test(usb, ctx):
                await run.run("USB", name, fn)
    finally:
        try:
            await ble.disconnect()
        except Exception:
            pass
        try:
            delete_created(usb, ctx)
            usb.cmd("IDLE")
        except Exception as e:
            print(f"Aufräumen: {e}")
        usb.close()
    if ctx.created:
        print(f"Achtung: Messungen {ctx.created} konnten nicht gelöscht werden")
    return 0 if run.summary() else 1


if __name__ == "__main__":
    sys.exit(asyncio.run(main()))
