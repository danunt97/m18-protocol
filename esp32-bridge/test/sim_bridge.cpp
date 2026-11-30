// PC test for the ESP32 bridge protocol core (m18_proto.h) with a simulated
// M18 battery on the other end of the "UART".
//
//   g++ -std=c++17 -Wall -Wextra -I ../m18_bridge sim_bridge.cpp -o sim_bridge
//   ./sim_bridge test     # self-test
//   ./sim_bridge serve    # speak the bridge line protocol on stdin/stdout
//                         # (used by tests/test_bridge.py through a pty / HTTP shim)

#include <cassert>
#include <cstdio>
#include <cstring>
#include <deque>
#include <filesystem>
#include <fstream>
#include <functional>
#include <sstream>
#include <iostream>
#include <map>
#include <string>
#include <vector>
#include <unistd.h>

#include "m18_commands.h"
#include "m18_blewire.h"
#include "m18_oled.h"
#include "m18_ota.h"

using m18::rev8;

// A fake battery that understands the wire format (bit-reversed bytes).
class SimBattery : public m18::Port {
 public:
  bool present = true;
  bool idle = true;
  // fault injection
  int dropEvery = 0;      // swallow every n-th command reply
  int failResets = 0;     // ignore the first n sync bytes
  int dieAfter = 0;       // battery "unplugged" after n commands
  int oldPack = 0;        // older pack without the Forge registers: 1 = rejects them (0x82), 2 = ignores them
  int commands = 0;
  uint32_t clock = 0;
  std::map<uint16_t, uint8_t> mem;
  std::deque<uint8_t> rx;   // bytes travelling battery -> bridge (already reversed on the wire)

  SimBattery() {
    auto put = [&](uint16_t a, std::vector<uint8_t> v) { for (size_t i = 0; i < v.size(); i++) mem[a + i] = v[i]; };
    put(0x0000, {0x00, 0x05});
    put(0x0004, {0x01, 0x32, 0x06, 0x4C, 0xCD});                  // type 306, serial 412877
    put(0x0011, {0x62, 0x2E, 0x85, 0x80});                        // 2022-03-14
    std::string note = "A-07----------------";
    for (size_t i = 0; i < note.size(); i++) mem[0x23 + i] = (uint8_t)note[i];
    put(0x400A, {0x0F, 0xAC, 0x0F, 0xAA, 0x0F, 0xAF, 0x0F, 0xA9, 0x0F, 0xAB});  // 4012,4010,4015,4009,4011 mV
    put(0x4014, {0x02, 0xB9});                                    // thermistor ADC ~ 23 C (non-Forge)
    put(0x9010, {0x06, 0x86});                                    // 1670 days
    put(0x9012, {0x00, 0x36, 0xEE, 0x80});                        // 3,600,000 As
    put(0x901A, {0x00, 0x00, 0x01, 0x04});                        // 260 charges
    put(0x9032, {0x00, 0x02});                                    // 2 overheats
    put(0x9036, {0x00, 0x06});                                    // 6 low-voltage events
    put(0x0037, {0x69, 0x05, 0x4D, 0x80});                        // battery clock 2025-11-01
    put(0x903A, {0x0E, 0x10, 0x07, 0x08});                        // 3600 s @10-20A, 1800 s @20-30A
  }

  // --- m18::Port
  void setIdle(bool i) override { idle = i; }
  void flushInput() override { rx.clear(); }
  void write(const uint8_t* d, size_t n) override {
    if (idle || !present) return;                 // TX held low: nothing reaches the pack
    std::vector<uint8_t> p;
    for (size_t i = 0; i < n; i++) p.push_back(rev8(d[i]));
    if (p.size() == 1 && p[0] == 0xAA) {
      if (failResets > 0) { failResets--; return; }
      reply({0xAA});
      return;
    }
    if (p.size() != 8) return;
    commands++;
    if (dieAfter && commands >= dieAfter) { present = false; return; }
    if (dropEvery && commands % dropEvery == 0) return;
    uint16_t sum = 0;
    for (int i = 0; i < 6; i++) sum += p[i];
    if (((sum >> 8) & 0xFF) != p[6] || (sum & 0xFF) != p[7]) { reply({0x82, 0x01}); return; }
    uint16_t addr = (uint16_t)(p[3] << 8 | p[4]);
    bool forgeReg = (addr >= 0x4000 && addr < 0x4020) || (addr >= 0x6000 && addr < 0x600E);
    if (oldPack && forgeReg && p[0] == 0x01 && p[1] == 0x04 && p[2] == 0x03) {
      if (oldPack == 1) reply({0x82, 0x03});
      return;
    }
    if (p[0] == 0x01 && p[1] == 0x04 && p[2] == 0x03) {
      std::vector<uint8_t> r = {0x81, 0x04, p[5]};
      for (int i = 0; i < p[5]; i++) r.push_back(mem.count(addr + i) ? mem[addr + i] : 0);
      uint16_t cs = 0;
      for (uint8_t b : r) cs += b;
      r.push_back((uint8_t)(cs >> 8));
      r.push_back((uint8_t)cs);
      reply(r);
    } else if (p[0] == 0x01 && p[1] == 0x05 && p[2] == 0x03) {
      mem[addr] = p[5];
      reply({0x81, 0x05});
    } else {
      reply({0x82, 0x02});
    }
  }
  int readByte(uint32_t timeoutMs) override {
    if (rx.empty()) { clock += timeoutMs; return -1; }
    uint8_t b = rx.front();
    rx.pop_front();
    clock += 2;  // ~2 ms per byte at 4800 baud 8N2
    return b;
  }
  void delayMs(uint32_t ms) override { clock += ms; }
  uint32_t millis() override { return clock; }

 private:
  void reply(std::vector<uint8_t> v) { for (uint8_t b : v) rx.push_back(rev8(b)); }
};

static std::string run(m18::CommandProcessor& p, const char* line) { return p.handle(line); }

// History storage on the PC: plain files (the ESP uses FFat/LittleFS with the same interface).
namespace fs = std::filesystem;
class HostStorage : public m18::Storage {
 public:
  explicit HostStorage(const std::string& root) : root_(root) { fs::create_directories(root_); }
  uint64_t fakeFree = 0;                      // != 0: pretend the flash is this full
  bool ok() override { return true; }
  bool mkdir(const std::string& d) override { fs::create_directories(root_ + d); return true; }
  void list(const std::string& d, std::vector<std::string>& names) override {
    for (auto& e : fs::directory_iterator(root_ + d)) names.push_back(e.path().filename().string());
  }
  bool read(const std::string& p, std::string& out, bool firstLine) override {
    std::ifstream f(root_ + p, std::ios::binary);
    if (!f) return false;
    if (firstLine) { std::getline(f, out); return true; }
    std::stringstream ss; ss << f.rdbuf(); out = ss.str(); return true;
  }
  bool write(const std::string& p, const std::string& data) override {
    std::string tmp = root_ + p + ".tmp";
    { std::ofstream f(tmp, std::ios::binary); if (!f) return false; f << data; }
    std::error_code ec; fs::rename(tmp, root_ + p, ec); return !ec;
  }
  bool remove(const std::string& p) override { std::error_code ec; return fs::remove(root_ + p, ec); }
  bool rename(const std::string& a, const std::string& b) override { std::error_code ec; fs::rename(root_ + a, root_ + b, ec); return !ec; }
  uint64_t freeBytes() override { return fakeFree ? fakeFree : fs::space(root_).available; }
  uint64_t totalBytes() override { return fs::space(root_).capacity; }
 private:
  std::string root_;
};

static uint32_t simNow = 0;                   // 0 = clock not set (like an ESP without NTP)
static uint32_t simClock() { return simNow; }
static bool simSetTime(uint32_t t) { if (simNow) return false; simNow = t; return true; }
static std::string simLoc = "Kunde Meier", simComment = "Testmessung";
static void simMeta(m18::RecordMeta& m) {
  m.ts = simNow; m.tsSrc = simNow ? "pc" : "none"; m.boot = 4242; m.upMs = 123456; m.loc = simLoc; m.comment = simComment;
}

static int failures = 0;
static void expect(const std::string& got, const std::string& want, bool prefix = false) {
  bool ok = prefix ? got.rfind(want, 0) == 0 : got == want;
  std::printf("%s  %-46s %s\n", ok ? "ok  " : "FAIL", got.c_str(), ok ? "" : ("(want " + want + ")").c_str());
  if (!ok) failures++;
}

// Every display state worth looking at, for the preview ("./sim_bridge oled") and the layout test.
static void oledViews(const m18::OledScan& good, const m18::OledScan& none,
                      const std::function<void(const char*, const m18::OledView&)>& out) {
  m18::OledView v;
  v.wifi = m18::OledWifi::CONNECTED; v.rssi = -63; std::strcpy(v.ip, "192.168.178.42"); v.ble = true;
  v.mode = m18::OledMode::COUNTDOWN;
  for (uint32_t ms : {4000u, 3700u, 3250u, 2500u, 1100u}) {
    v.countdownMs = ms; v.nowMs = 4000 - ms;
    char t[48]; std::snprintf(t, sizeof(t), "Countdown %u ms", (unsigned)ms); out(t, v);
  }
  v.mode = m18::OledMode::SCANNING; v.progress = 8; v.nowMs = 100; out("Lesen 8 %", v);
  v.progress = 100; v.nowMs = 300; out("Lesen 100 %", v);
  v.mode = m18::OledMode::IDLE;
  v.scan = good; out("Ergebnis", v);
  m18::OledScan s2 = good; s2.health = 100; std::strcpy(s2.status, "good"); std::strcpy(s2.model, "12Ah Forge"); s2.packV = 20.6f; s2.cycles = 1234; v.scan = s2; out("Ergebnis 100", v);
  s2.health = 71; std::strcpy(s2.status, "watch"); std::strcpy(s2.model, "5Ah XC (2019-2021)"); s2.packV = 18.42f; s2.tempC = -5; s2.haveTemp = true; s2.cycles = 94; v.scan = s2; out("Ergebnis mittel", v);
  m18::OledScan s3 = good; s3.health = -1; std::strcpy(s3.status, "unknown"); s3.cycles = -1; v.scan = s3; out("Ergebnis ohne Bewertung", v);
  s2.health = 36; std::strcpy(s2.status, "weak"); std::strcpy(s2.model, "5.5Ah HO (EU)"); s2.packV = 20.4f; s2.tempC = 17; v.scan = s2; out("Ergebnis schwach", v);
  s2.health = 88; std::strcpy(s2.status, "critical"); v.scan = s2; out("Ergebnis kritisch (Zelle tief)", v);
  v.verdict = "unknown"; out("Ergebnis, Bewertung erzwungen", v); v.verdict = nullptr;
  v.sleepInS = 42; out("Ergebnis + Tiefschlaf gleich", v); v.sleepInS = -1;
  v.scan = none; out("Kein Akku", v);
  std::strcpy(v.scan.error, "Seriennummer nicht lesbar (Prüfsumme 3x falsch), Kontakte prüfen"); out("Fehler", v);
  v.unlockS = 300; out("Fehler + entsperrt", v); v.unlockS = 0;
  v.scan = m18::OledScan(); v.ble = false; out("Bereit (nichts gelesen)", v);
  v.wifi = m18::OledWifi::SETUP; std::strcpy(v.apName, "M18-Bridge-3F2A"); out("Bereit, Setup-WLAN", v);
  v.wifi = m18::OledWifi::CONNECTED; v.mode = m18::OledMode::PC; v.nowMs = 900; out("PC-Modus", v);
  v.mode = m18::OledMode::OTA; v.progress = 40; out("Update", v);
  v.mode = m18::OledMode::BOOT_HOLD; v.bootHeldMs = 2300; out("BOOT gehalten", v);
  v.bootHeldMs = 5200; out("BOOT 5 s: WLAN weg", v);
}

int selftest() {
  assert(rev8(0x01) == 0x80 && rev8(0xAA) == 0x55 && rev8(0x81) == 0x81 && rev8(0x82) == 0x41);
  SimBattery bat;
  m18::Link link(bat);
  m18::Reader reader(link, bat);
  m18::CommandProcessor p(link, reader);
  expect(run(p, "ping"), "OK M18BRIDGE " M18BRIDGE_VERSION);
  expect(run(p, "READ 0x400A 10"), "ERR IDLE", true);                  // must RESET first
  expect(run(p, "RESET"), "OK ACK");
  expect(run(p, "READ 0x400A 10"), "OK 81040A0FAC0FAA0FAF0FA90FAB0433");
  expect(run(p, "READ 0x0004 5"), "OK 8104050132064CCD", true);
  expect(run(p, "READ 16394 10"), "OK 81040A0FAC", true);               // decimal address
  expect(run(p, "NOTE 0x23 0x42"), "OK 8105");
  expect(run(p, "READ 0x0023 1"), "OK 8104014200C8");
  expect(run(p, "NOTE 0x9032 0"), "ERR ADDR", true);                    // counters are read-only
  expect(run(p, "READ 0x400A 99"), "ERR LEN");
  expect(run(p, "READ zz 1"), "ERR ARGS");
  expect(run(p, "FLASH"), "ERR UNKNOWN FLASH");
  expect(run(p, "IDLE"), "OK");
  expect(bat.idle ? "idle" : "high", "idle");
  expect(run(p, "INFO"), "OK {\"version\":\"" M18BRIDGE_VERSION "\",\"line\":\"idle\"}");
  // direct read-out on the bridge
  std::string scan = run(p, "SCAN");
  std::printf("      %s\n", scan.c_str());
  for (const char* want : {"OK {\"ok\":true", "\"blocks_ok\":32,\"blocks_total\":32", "\"eserial\":\"306-412877\"",
                           "\"model\":\"5Ah XC (2021-2023)\"", "\"manufactured\":\"2022-03-14\"",
                           "\"battery_date\":\"2025-11-01\"", "\"note\":\"B-07\"",
                           "\"cells_mv\":[4012,4010,4015,4009,4011]", "\"pack_v\":20.06", "\"imbalance_mv\":6",
                           "\"temp_c\":23.0", "\"total_charges\":260", "\"overheat\":2", "\"lowvolt\":6",
                           "\"tool_time_s\":5400", "\"discharge_ah\":1000.0", "\"cycles\":200.0",
                           "\"health\":82", "\"status\":\"good\"", "\"label\":\"Kalenderalter\""}) {
    expect(scan.find(want) != std::string::npos ? want : scan.substr(0, 40), want);
  }
  expect(bat.idle ? "idle" : "high", "idle");                            // SCAN leaves J2 low

  {  // flaky line: lost replies and ignored resets are recovered by retries
    SimBattery b2;
    b2.dropEvery = 7;
    b2.failResets = 2;
    m18::Link l2(b2);
    m18::Reader r2(l2, b2);
    m18::CommandProcessor p2(l2, r2);
    std::string sc = run(p2, "SCAN");
    expect(sc.find("\"blocks_ok\":32,") != std::string::npos ? "flaky: 32/32" : sc.substr(0, 90), "flaky: 32/32");
    expect(sc.find("\"retries\":0,") == std::string::npos ? "flaky: retried" : "no retries", "flaky: retried");
    expect(sc.rfind("OK {", 0) == 0 ? "flaky: OK" : sc.substr(0, 60), "flaky: OK");
  }
  {  // battery pulled mid-read: quick abort with a clear error
    SimBattery b3;
    b3.dieAfter = 45;
    m18::Link l3(b3);
    m18::Reader r3(l3, b3);
    m18::CommandProcessor p3(l3, r3);
    std::string sc = run(p3, "SCAN");
    expect(sc.find("Verbindung zum Akku abgebrochen") != std::string::npos ? "unplug: error" : sc.substr(0, 120), "unplug: error");
    expect(b3.clock < 25000 ? "unplug: fast" : "unplug: slow " + std::to_string(b3.clock), "unplug: fast");
    expect(b3.idle ? "idle" : "high", "idle");
  }
  {  // pack misses the wake-up of one session: the bridge repeats the read by itself
    SimBattery b6;
    b6.failResets = 3;                                  // the whole first attempt gets no sync
    m18::Link l6(b6);
    m18::Reader r6(l6, b6);
    m18::CommandProcessor p6(l6, r6);
    std::string sc = run(p6, "SCAN");
    expect(sc.rfind("OK {\"ok\":true", 0) == 0 ? "auto retry: ok" : sc.substr(0, 160), "auto retry: ok");
    expect(sc.find("\"attempts\":2,\"first_error\":\"Akku antwortet nicht (kein Sync)") != std::string::npos ? "auto retry: reported" : sc.substr(0, 220), "auto retry: reported");
    expect(sc.find("\"blocks_ok\":32,") != std::string::npos ? "auto retry: 32 blocks" : sc.substr(0, 160), "auto retry: 32 blocks");
    expect(sc.find("Wecken 1/3: keine Antwort auf Sync") != std::string::npos ? "trace: wake-up" : sc.substr(0, 400), "trace: wake-up");
    expect(sc.find("Versuch 1 fehlgeschlagen: Akku antwortet nicht") != std::string::npos ? "trace: attempt 1" : "no attempt trace", "trace: attempt 1");
    expect(sc.find("Fertig: Typ 306 Nr. 412877, 32/32") != std::string::npos ? "trace: done" : "no done trace", "trace: done");
    expect(!r6.noReply() ? "retry: battery" : "retry: no reply", "retry: battery");
  }
  {  // nothing on the contacts (bridge on USB only): "no reply" - an automatic read-out then stays quiet
    SimBattery b7;
    b7.failResets = 1000;
    m18::Link l7(b7);
    m18::Reader r7(l7, b7);
    m18::CommandProcessor p7(l7, r7);
    std::string sc = run(p7, "SCAN");
    expect(r7.noReply() ? "no battery: no reply" : sc.substr(0, 120), "no battery: no reply");
    expect(m18::oledNoBattery(m18::parseOledScan(p7.lastScanJson())) ? "no battery: oled" : p7.lastScanJson(), "no battery: oled");
  }
  // a battery that answered but could not be read stays a read error, also after an automatic read-out
  expect(!m18::oledNoBattery(m18::parseOledScan("{\"ok\":false,\"error\":\"Seriennummer nicht lesbar\"}")) ? "read error" : "none",
         "read error");
  for (int mode = 1; mode <= 2; mode++) {  // older 5Ah pack: 13 Forge blocks rejected / ignored
    SimBattery b5;
    b5.oldPack = mode;
    m18::Link l5(b5);
    m18::Reader r5(l5, b5);
    m18::CommandProcessor p5(l5, r5);
    std::string sc = run(p5, "SCAN");
    std::string tag = mode == 1 ? "old pack (rejects): " : "old pack (silent): ";
    expect(sc.rfind("OK {\"ok\":true", 0) == 0 ? tag + "ok" : sc.substr(0, 160), tag + "ok");
    expect(sc.find("\"blocks_ok\":19,") != std::string::npos ? tag + "19 blocks" : sc.substr(0, 160), tag + "19 blocks");
    expect(sc.find("\"blocks_unsupported\":13,") != std::string::npos ? tag + "13 unsupported" : sc.substr(0, 160), tag + "13 unsupported");
    expect(sc.find("\"eserial\":\"306-412877\"") != std::string::npos ? tag + "serial" : sc.substr(0, 200), tag + "serial");
    expect(sc.find("Nicht alle Registerblöcke") == std::string::npos ? tag + "no missing-block warning" : tag + "warned", tag + "no missing-block warning");
    expect(sc.find("\"total_charges\":260") != std::string::npos ? tag + "counters" : tag + "no counters", tag + "counters");
    expect(b5.clock < 45000 ? tag + "fast enough" : tag + "slow " + std::to_string(b5.clock), tag + "fast enough");
    expect(b5.idle ? "idle" : "high", "idle");
    const char* list = mode == 1 ? "abgelehnt: 4000 400A 4014 4016 4019 401B 401D 401F 6000 6002 6004 6008 600C"
                                 : "ohne Antwort: 4000 400A 4014 4016 4019 401B 401D 401F 6000 6002 6004 6008 600C";
    expect(sc.find(list) != std::string::npos ? tag + "trace lists blocks" : sc.substr(sc.find("trace"), 300), tag + "trace lists blocks");
  }
  {  // Bluetooth LE line protocol: joining writes, splitting notifications
    m18::BleLineIn in(16);
    std::vector<m18::BleLine> lines;
    in.feed("IN", 2, lines);
    in.feed("FO\nSCAN\r\nHGET 1", 15, lines);
    expect(lines.size() == 2 && lines[0].text == "INFO" && lines[1].text == "SCAN" ? "ble: join lines" : "lines " + std::to_string(lines.size()), "ble: join lines");
    in.feed("2\n", 2, lines);
    expect(lines.size() == 3 && lines[2].text == "HGET 12" ? "ble: split write" : "bad split", "ble: split write");
    std::string longCmd(40, 'x');
    longCmd += "\nPING\n";
    in.feed(longCmd.data(), longCmd.size(), lines);
    expect(lines.size() == 5 && lines[3].tooLong && lines[4].text == "PING" && !lines[4].tooLong ? "ble: too long" : "bad overflow", "ble: too long");
    std::string reply(500, 'a');
    auto c20 = m18::bleChunks(reply, 23), c185 = m18::bleChunks(reply, 185), c517 = m18::bleChunks(reply, 517);
    expect(c20.size() == 25 && c20[0].size() == 20 ? "ble: chunks mtu 23" : std::to_string(c20.size()), "ble: chunks mtu 23");
    expect(c185.size() == 3 && c185[0].size() == 182 && c185[2].size() == 136 ? "ble: chunks mtu 185" : std::to_string(c185.size()), "ble: chunks mtu 185");
    expect(c517.size() == 3 && c517[0].size() == 244 ? "ble: chunks capped" : std::to_string(c517.size()), "ble: chunks capped");
    std::string joined;
    for (auto& c : c185) joined += c;
    expect(joined == reply ? "ble: chunks lossless" : "lost bytes", "ble: chunks lossless");
  }
  {  // event log: RAM ring, flash chunks, rotation, recovery after a crash, LOG command
    std::string dir = (fs::temp_directory_path() / ("m18log_" + std::to_string(::getpid()))).string();
    fs::remove_all(dir);
    HostStorage st(dir);
    std::string mirrored;
    static std::string* mir = nullptr;
    mir = &mirrored;
    m18::EventLog lg;
    lg.setMirror([](const std::string& p) { *mir = p; });
    lg.add("SYS", 0, "vor begin %d", 1);                // before the flash is attached
    lg.begin(&st, 7);
    lg.add("AKKU", 0, "Sync ok");
    expect(mirrored.find("AKKU Sync ok") != std::string::npos ? "log: mirror pending" : mirrored, "log: mirror pending");
    lg.add("WLAN", 1, "Verbindung verloren");          // warning: flushed at once
    expect(mirrored.empty() ? "log: flushed" : "pending: " + mirrored, "log: flushed");
    std::string all = lg.all();
    expect(all.find("B7 +") != std::string::npos && all.find("WLAN WARNUNG: Verbindung verloren") != std::string::npos ? "log: format" : all, "log: format");
    for (int i = 0; i < 2000; i++) lg.add("PC", 0, "Zeile %d", i);
    lg.flush();
    std::vector<std::string> chunks;
    st.list("/log", chunks);
    expect(chunks.size() <= 60 ? "log: rotation" : "chunks " + std::to_string(chunks.size()), "log: rotation");
    all = lg.all();
    expect(all.find("Zeile 1999") != std::string::npos && all.find("Zeile 0\n") == std::string::npos ? "log: newest kept" : "bad rotation", "log: newest kept");
    m18::EventLog lg2;                                  // "after a restart": continues numbering, recovers lost lines
    lg2.begin(&st, 8);
    lg2.recover("B7 +0000012.3s - AKKU nicht gespeichert\n", "Watchdog");
    std::string a2 = lg2.all();
    expect(a2.find("wiederhergestellt") != std::string::npos && a2.find("  B7 +0000012.3s - AKKU nicht gespeichert") != std::string::npos ? "log: recover" : a2.substr(a2.size() > 300 ? a2.size() - 300 : 0), "log: recover");
    expect(a2.find("Zeile 1999") != std::string::npos ? "log: survives restart" : "lost", "log: survives restart");
    SimBattery b7;
    m18::Link l7(b7);
    m18::Reader r7(l7, b7);
    m18::CommandProcessor p7(l7, r7);
    p7.setLog(&lg2);
    static m18::EventLog* tl = &lg2;
    r7.setTrace([](void*, const char* line) { tl->addText("AKKU", 0, line); }, nullptr);
    run(p7, "SCAN NOSTORE");
    std::string lr = run(p7, "LOG 5");
    expect(lr.rfind("OK {\"boot\":8,", 0) == 0 && lr.find("AKKU Fertig: Typ 306") != std::string::npos ? "LOG command" : lr.substr(0, 300), "LOG command");
    lg2.clear();
    expect(lg2.all().empty() ? "log: clear" : "not cleared", "log: clear");
    fs::remove_all(dir);
  }
  {  // implausible cell voltages are flagged
    SimBattery b4;
    b4.mem[0x400A] = 0x00; b4.mem[0x400B] = 0x00;     // cell 1 = 0 mV
    m18::Link l4(b4);
    m18::Reader r4(l4, b4);
    m18::CommandProcessor p4(l4, r4);
    std::string sc = run(p4, "SCAN");
    expect(sc.find("Zellspannungen unplausibel") != std::string::npos ? "plausibility" : sc.substr(0, 80), "plausibility");
  }
  expect(scan.find("\"mem\":{\"0000\":\"0005\",\"0002\"") != std::string::npos ? "raw blocks" : "no raw blocks", "raw blocks");
  expect(scan.find("\"400A\":\"0FAC0FAA0FAF0FA90FAB\"") != std::string::npos ? "raw cells" : "no raw cells", "raw cells");

  {  // history: SCAN stores, list/get/ack/delete, time, rotation
    std::string dir = (fs::temp_directory_path() / ("m18hist_" + std::to_string(::getpid()))).string();
    fs::remove_all(dir);
    HostStorage st(dir);
    m18::History hist(st);
    expect(hist.begin() ? "hist ready" : "hist fail", "hist ready");
    p.setHistory(&hist);
    p.setClock(simClock);
    p.setTimeSetter(simSetTime);
    p.setMetaProvider(simMeta);
    expect(run(p, "HSTAT"), "OK {\"count\":0,\"unsynced\":0", true);
    expect(run(p, "TIME 1762000000"), "OK 1762000000");
    expect(run(p, "TIME 1800000000"), "OK 1762000000");              // already set: unchanged
    std::string sc = run(p, "SCAN");
    expect(sc.find("\"history_id\":1}") != std::string::npos ? "stored id 1" : sc.substr(sc.size() - 40), "stored id 1");
    run(p, "SCAN");
    run(p, "SCAN");
    std::string l = run(p, "HLIST 0 2 new");
    expect(l, "OK {\"items\":[{\"synced\":false,\"cloud\":false,\"id\":1,\"ts\":1762000000,\"ts_src\":\"pc\",\"boot\":4242,", true);
    expect(l.find("\"next\":2,\"count\":3,\"unsynced\":3") != std::string::npos ? "paging" : l.substr(l.size() - 120), "paging");
    expect(l.find("\"loc\":\"Kunde Meier\"") != std::string::npos ? "loc" : "no loc", "loc");
    std::string g = run(p, "HGET 2");
    expect(g, "OK {\"meta\":{\"synced\":false,\"cloud\":false,\"id\":2", true);
    expect(g.find("\"scan\":{\"ok\":true") != std::string::npos && g.back() == '}' ? "get scan" : "bad get", "get scan");
    expect(run(p, "HACK 1"), "OK");
    expect(run(p, "HACK 99"), "ERR NOTFOUND");
    expect(run(p, "HLIST 0 50 new").find("\"id\":1,") == std::string::npos ? "acked hidden" : "acked shown", "acked hidden");
    expect(run(p, "HSTAT"), "OK {\"count\":3,\"unsynced\":2", true);
    // persistence: a fresh History on the same directory sees the same records
    m18::History again(st);
    again.begin();
    expect(again.count() == 3 && again.unsynced() == 2 ? "persisted" : "lost", "persisted");
    expect(run(p, "HDEL 3"), "OK");
    expect(run(p, "HCLEAR"), "OK 1");                                  // synced only -> record 1
    expect(run(p, "HSTAT"), "OK {\"count\":1,\"unsynced\":1", true);
    // rotation: limit 3 records, oldest imported ones go first
    hist.maxRecords = 3;
    run(p, "SCAN"); run(p, "SCAN");                                       // ids 4,5 -> 3 records (2,4,5)
    run(p, "HACK 4");
    run(p, "SCAN");                                                       // id 6 -> drops 4 (imported)
    std::string all = run(p, "HLIST 0 50 all");
    expect(all.find("\"id\":4,") == std::string::npos && all.find("\"id\":2,") != std::string::npos
           ? "rotation keeps unsynced" : all.substr(0, 200), "rotation keeps unsynced");
    // failed read-outs are not stored
    bat.present = false;
    run(p, "SCAN");
    expect(run(p, "HSTAT"), "OK {\"count\":3", true);
    bat.present = true;
    expect(run(p, "HGET abc"), "ERR ARGS");
    // cloud upload by the bridge: independent of the PC flag, survives a restart, safe for rotation
    {
      uint32_t first = hist.nextForCloud();
      expect(first == 2 ? "cloud: oldest first" : "next " + std::to_string(first), "cloud: oldest first");
      expect(hist.cloudAck(2) && hist.cloudAck(2) ? "cloud: ack (twice ok)" : "ack failed", "cloud: ack (twice ok)");
      expect(hist.nextForCloud() == 5 && hist.nextForCloud(5) == 6 ? "cloud: next" : "bad next", "cloud: next");
      run(p, "HACK 5");
      hist.cloudAck(5);
      std::string g5 = run(p, "HGET 5");
      expect(g5.find("\"synced\":true,\"cloud\":true,") != std::string::npos ? "cloud: both flags" : g5.substr(0, 80), "cloud: both flags");
      expect(run(p, "HSTAT").find("\"cloud_pending\":1,") != std::string::npos ? "cloud: pending count" : run(p, "HSTAT"), "cloud: pending count");
      m18::History h2(st);
      h2.begin();
      expect(h2.cloudPending() == 1 && h2.nextForCloud() == 6 && h2.unsynced() == 2 ? "cloud: persisted" : "lost cloud flags", "cloud: persisted");
      std::vector<std::string> files;
      st.list("/m18h", files);
      std::sort(files.begin(), files.end());
      std::string fl;
      for (auto& f : files) fl += f + " ";
      expect(fl == "00000002.c.json 00000005.sc.json 00000006.json " ? "cloud: file names" : fl, "cloud: file names");
      run(p, "SCAN");                                                   // id 7 -> drops 2 (in the cloud), not 6
      std::string all2 = run(p, "HLIST 0 50 all");
      expect(all2.find("\"id\":2,") == std::string::npos && all2.find("\"id\":6,") != std::string::npos
             ? "cloud: rotation drops uploaded first" : all2.substr(0, 200), "cloud: rotation drops uploaded first");
    }
    p.setHistory(nullptr);
    expect(run(p, "HSTAT"), "ERR NOSTORAGE", true);
    fs::remove_all(dir);
  }

  {  // OLED display: values taken from SCAN, screens drawn without overflowing
    uint32_t before = p.scanCount();
    run(p, "SCAN");
    expect(p.scanCount() == before + 1 ? "scan counted" : "not counted", "scan counted");
    m18::OledScan os = m18::parseOledScan(p.lastScanJson());
    expect(os.valid && os.ok ? "oled parse ok" : "oled parse fail", "oled parse ok");
    expect(os.packV > 15 && os.packV < 22 ? "pack_v" : std::to_string(os.packV), "pack_v");
    expect(os.model[0] && os.status[0] ? "model+status" : "missing", "model+status");
    m18::OledScan bad = m18::parseOledScan("{\"ok\":false,\"trace\":[\"a\\\"b\"],\"error\":\"Akku antwortet nicht\"}");
    expect(bad.valid && !bad.ok ? std::string(bad.error) : "bad parse", "Akku antwortet nicht");
    expect(m18::parseOledScan("{}").valid ? "empty valid" : "empty", "empty");
    const char* s = "ä°–x";
    int g1 = m18::oledGlyph(s), g2 = m18::oledGlyph(s), g3 = m18::oledGlyph(s), g4 = m18::oledGlyph(s);
    expect(g1 == 95 && g2 == 102 && g3 == '-' - 0x20 && g4 == 'x' - 0x20 && !*s ? "utf8" : "utf8 bad", "utf8");
    bool fontOk = sizeof(m18::OLED_FONT) / 5 == 104 && m18::OLED_MID.count == 104 && m18::OLED_BIG.count == 104 &&
                  m18::OLED_NUM.count == 104 && m18::OLED_NUM.h == m18::OLED_BAND;
    for (auto& g : m18::OLED_FONT) for (uint8_t col : g) if (col & 0x80) fontOk = false;   // 7 rows only
    expect(fontOk ? "font" : "font bad", "font");
    m18::OledCanvas c;
    m18::OledView v;
    v.wifi = m18::OledWifi::CONNECTED; v.rssi = -55; strcpy(v.ip, "192.168.178.42");
    v.scan = os;
    m18::renderOled(c, v);
    int lit = 0;
    for (uint8_t b : c.fb) lit += __builtin_popcount(b);
    expect(lit > 300 ? "drawn" : std::to_string(lit), "drawn");
    for (int m = 0; m <= 5; m++) {
      v.mode = (m18::OledMode)m; v.progress = 150; v.bootHeldMs = 6000; v.countdownMs = 9999; m18::renderOled(c, v);
      v.progress = -5; v.bootHeldMs = 0; v.countdownMs = 0; m18::renderOled(c, v);
    }
    v.mode = m18::OledMode::IDLE; v.scan = bad; m18::renderOled(c, v);
    lit = 0;
    for (uint8_t b : c.fb) lit += __builtin_popcount(b);
    expect(lit > 200 ? "fail screen" : std::to_string(lit), "fail screen");
    {  // proportional font: width matches what is drawn, nothing outside the line box
      m18::OledCanvas t;
      int w = m18::OledCanvas::textWidth(m18::OLED_MID, "Lese Akku …");
      int end = t.text(m18::OLED_MID, 0, 0, "Lese Akku …");
      int maxX = -1, maxY = -1;
      for (int y = 0; y < 64; y++) for (int x = 0; x < 128; x++) if (t.get(x, y)) { maxX = std::max(maxX, x); maxY = std::max(maxY, y); }
      expect(maxX == w - 1 && end >= w && maxY < m18::OLED_MID.h ? "font width" : "w " + std::to_string(w) + " drawn " + std::to_string(maxX), "font width");
    }
    {  // countdown ring: full at the start of a second, gone at its end
      m18::OledCanvas r1, r2;
      r1.arc(31.5f, 31.5f, 28.5f, 24, 0, 1);
      r2.arc(31.5f, 31.5f, 28.5f, 24, 0.99f, 1);
      int n1 = 0, n2 = 0;
      for (uint8_t b : r1.fb) n1 += __builtin_popcount(b);
      for (uint8_t b : r2.fb) n2 += __builtin_popcount(b);
      expect(n1 > 600 && n2 < 60 ? "ring" : std::to_string(n1) + "/" + std::to_string(n2), "ring");
    }
    {  // two-colour modules (rows 0-15 yellow, 16-63 blue): nothing drawn across the colour line,
       // the top band is used on every screen, and the score sits in it
      std::string bad;
      int screens = 0;
      oledViews(os, m18::parseOledScan("{\"ok\":false,\"error\":\"Akku antwortet nicht\"}"),
                [&](const char* name, const m18::OledView& view) {
        m18::OledCanvas cv;
        m18::renderOled(cv, view);
        screens++;
        int top = 0;
        for (int x = 0; x < 128; x++) {
          if (cv.get(x, m18::OLED_BAND - 1) && cv.get(x, m18::OLED_BAND)) { bad += std::string(name) + " (x " + std::to_string(x) + "); "; break; }
          for (int y = 0; y < m18::OLED_BAND; y++) top += cv.get(x, y);
        }
        if (!top) bad += std::string(name) + " (Kopfzeile leer); ";
      });
      expect(bad.empty() && screens > 20 ? "colour band" : bad, "colour band");
      m18::OledCanvas cv;
      m18::OledView view;
      view.scan = os;
      view.scan.health = 100;
      m18::renderOled(cv, view);
      int in = 0, below = 0;                              // score "100" at the left edge, only in rows 0-15
      for (int x = 0; x < 28; x++) {
        for (int y = 0; y < m18::OLED_BAND; y++) in += cv.get(x, y);
        for (int y = m18::OLED_BAND; y < 18; y++) below += cv.get(x, y);
      }
      expect(in > 80 && !below ? "score in band" : std::to_string(in) + "/" + std::to_string(below), "score in band");
    }
  }

  {  // firmware update check: board marker found in any chunking, also split across chunks
    std::string img(5000, '\x01');
    img += "key \"board\":\" (in code)";                        // the search key itself is in the image too
    img += std::string(3000, '\xff') + "\",\"build\":\"x\",\"board\":\"supermini\",\"led_pin\":48" + std::string(7000, '\0');
    bool allOk = true;
    for (size_t chunk : {(size_t)1, (size_t)2, (size_t)7, (size_t)13, (size_t)1436, (size_t)100000}) {
      m18::BoardScan b;
      for (size_t o = 0; o < img.size(); o += chunk)
        b.feed((const uint8_t*)img.data() + o, std::min(chunk, img.size() - o));
      if (std::string(b.found) != "supermini") allOk = false;
    }
    m18::BoardScan none;
    std::string junk(20000, 'a');
    none.feed((const uint8_t*)junk.data(), junk.size());
    expect(allOk && !none.found[0] ? "ota board" : "ota board bad", "ota board");
  }

  bat.present = false;                                                   // battery unplugged
  expect(run(p, "SCAN"), "ERR {\"ok\":false,\"blocks_ok\":0", true);
  expect(run(p, "RESET"), "ERR NOACK");
  expect(run(p, "READ 0x400A 10"), "ERR TIMEOUT");
  std::printf("%s (%d failures)\n", failures ? "FAILED" : "ALL PASSED", failures);
  return failures ? 1 : 0;
}

int serve(const char* histDir) {
  SimBattery bat;
  m18::Link link(bat);
  m18::Reader reader(link, bat);
  m18::CommandProcessor p(link, reader);
  HostStorage st(histDir);
  m18::History hist(st);
  hist.begin();
  p.setHistory(&hist);
  p.setClock(simClock);
  p.setTimeSetter(simSetTime);
  p.setMetaProvider(simMeta);
  p.setInfoExtra("\"boot\":4242,\"uptime_s\":200");
  static m18::EventLog evlog;                      // same event log + battery trace as the firmware
  evlog.begin(&st, 42);
  evlog.add("SYS", 0, "Simulator gestartet, Firmware %s", M18BRIDGE_VERSION);
  p.setLog(&evlog);
  reader.setTrace([](void*, const char* line) { evlog.addText("AKKU", 0, line); }, nullptr);
  std::printf("M18BRIDGE READY %s wifi=off ip=\n", M18BRIDGE_VERSION);
  std::fflush(stdout);
  std::string line;
  while (std::getline(std::cin, line)) {
    if (!line.empty() && line.back() == '\r') line.pop_back();
    if (line.empty()) continue;
    std::printf("%s\n", run(p, line.c_str()).c_str());
    std::fflush(stdout);
  }
  return 0;
}

// "./sim_bridge oled": prints the display screens as text (# = lit pixel), to check the layout.
static void printCanvas(const char* title, const m18::OledCanvas& c) {
  std::printf("%s\n+%s+\n", title, std::string(128, '-').c_str());
  for (int y = 0; y < 64; y++) {
    std::string row;
    for (int x = 0; x < 128; x++) row += c.get(x, y) ? '#' : ' ';
    std::printf("|%s|\n", row.c_str());
  }
  std::printf("+%s+\n\n", std::string(128, '-').c_str());
}

// "./sim_bridge oled [dir]": all display screens as text, or as PBM images into dir (for a preview).
int oledDemo(const char* dir) {
  SimBattery bat;
  m18::Link link(bat);
  m18::Reader reader(link, bat);
  m18::CommandProcessor p(link, reader);
  run(p, "SCAN");
  m18::OledScan good = m18::parseOledScan(p.lastScanJson());
  bat.present = false;
  run(p, "SCAN");
  m18::OledScan none = m18::parseOledScan(p.lastScanJson());
  int n = 0;
  auto out = [&](const char* name, const m18::OledView& v) {
    m18::OledCanvas c;
    m18::renderOled(c, v);
    if (!dir) { printCanvas(name, c); return; }
    char path[512];
    std::snprintf(path, sizeof(path), "%s/%02d.pbm", dir, n++);
    FILE* f = std::fopen(path, "w");
    if (!f) return;
    std::fprintf(f, "P1\n# %s\n128 64\n", name);
    for (int y = 0; y < 64; y++) {
      for (int x = 0; x < 128; x++) std::fputc(c.get(x, y) ? '1' : '0', f);
      std::fputc('\n', f);
    }
    std::fclose(f);
  };
  oledViews(good, none, out);
  if (!dir) {
    m18::OledCanvas c;
    c.text(m18::OLED_MID, 0, 0, "Akku äöüß ÄÖÜ 18,4 V …");
    c.textS(0, 20, "abcdefghijklmnopqrstuvwxyz 0123456789");
    c.textS(0, 30, "ABCDEFGHIJKLMNOPQRSTUVWXYZ äöüß °C …");
    c.text(0, 52, " !\"#$%&'()*+,-./0123456789:;<=>?");
    printCanvas("Zeichensätze", c);
  }
  return 0;
}

int main(int argc, char** argv) {
  if (argc > 1 && !std::strcmp(argv[1], "serve")) {
    std::string dir = argc > 2 ? argv[2] : (fs::temp_directory_path() / ("m18serve_" + std::to_string(::getpid()))).string();
    return serve(dir.c_str());
  }
  if (argc > 1 && !std::strcmp(argv[1], "oled")) return oledDemo(argc > 2 ? argv[2] : nullptr);
  return selftest();
}
