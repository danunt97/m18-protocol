# M18 Akku-Brücke (ESP32-S3)

Ein **ESP32-S3-N16R8** sitzt zwischen dem Akku und der PC-Software und ersetzt den 3,3-V-USB-Seriell-Adapter.

- **Liest den Akku selbst aus** und zeigt die Werte auf seiner eigenen Weboberfläche: Zustand, Zellspannungen, Zähler und Daten. Dafür braucht es keinen PC, ein Handy genügt.
- **WLAN-Einrichtung beim Kunden** läuft über die Weboberfläche. Beim ersten Start öffnet der ESP ein eigenes WLAN, und auf dem Handy erscheint die Einrichtungsseite automatisch (Captive Portal).
- **Die PC-Software findet die Brücke automatisch**, entweder im WLAN (Knopf „Suchen“) oder am USB-Port (Espressif-USB wird erkannt). Alternativ geht `http://<name>.local`.
- **Die PC-Datenbank (Web-GUI)** liest über die Brücke alle 184 Register mit dem unveränderten `m18.py`, per USB oder WLAN.

```
                  ┌────────── Handy/Browser: http://m18-bridge-xxxx.local (Auslesen, WLAN-Einrichtung)
                  │
 PC (GUI) ──USB oder WLAN──▶ ESP32-S3 ──UART 4800 8N2──▶ Pegelwandler ──▶ Akku J2
                               ▲                                              │
                               └────────────────── 1 kΩ ◀──────────────────── Akku J1
```

## Verdrahtung (ESP32-S3-DevKitC-1 N16R8)

| ESP32-S3 | Weg | Akku |
|---|---|---|
| `GPIO17` (TX) | Pegelwandler LV1 → HV1 | **J2** |
| `GPIO18` (RX) | über 1 kΩ | **J1** |
| `3V3` | Pegelwandler LV | – |
| – | Pegelwandler HV | **B+** (wie im Original-Schaltplan `../docs/wiring.png`) |
| `GND` | Pegelwandler GND | **B−** |
| `GPIO17` | **2,2 kΩ nach GND** | hält J2 beim Booten auf Low |

- **J2 muss Low sein, solange nicht kommuniziert wird.** Liegt J2 länger als ca. 0,5 s auf High, zählt der Akku
  eine „Dumb Charge“. Die Firmware zieht TX deshalb als Allererstes auf Low und nach 8 s ohne Befehl automatisch wieder.
  Der 2,2-kΩ-Pull-Down überbrückt die Bootphase. Er muss kleiner sein als der 10-kΩ-Pull-Up auf der LV-Seite des Pegelwandlers.
- Beim **N16R8** belegt der Octal-PSRAM die Pins GPIO35–37, und GPIO26–32 gehören dem Flash. Diese Pins nicht verwenden.
  17/18 sind frei. Andere Pins stellst du oben im Sketch ein (`PIN_TX`, `PIN_RX`).
- **Versorgung:** über USB, oder im [Aufsteckgehäuse](../hardware/aufsteckgehaeuse/README.md) aus dem Akku über einen
  Step-down-Wandler (HW-411/LM2596, **auf 5,0 V eingestellt**) an den 5V-Pin. **Nie** B+ (18–21 V) direkt anschließen.

## Variante: eigene Platine mit ESP32-S3 SuperMini

Für die eigene Platine mit ESP32-S3 SuperMini (nicht öffentlich) gibt es eine eigene Firmware-Variante (`BOARD_SUPERMINI`).
Die Logik bleibt gleich, nur Pins und Speicher sind anders:

| | DevKitC-1 N16R8 | SuperMini (eigene Platine) |
|---|---|---|
| TX → J2 | GPIO17 (Pegelwandler) | **GPIO7** (NPN/PNP-Schalter auf B+, nicht invertierend) |
| RX ← J1 | GPIO18 (1 kΩ) | **GPIO6** (Trennstufe mit zwei NPN, nicht invertierend) |
| Status-LED | WS2812 an GPIO48/38 | WS2812 an GPIO48 **und** RGB-LED der Platine: rot GPIO13, grün GPIO11, blau GPIO12 (Pinfolge der Lumetheus-LED, gleiche Farben wie die WS2812, 4× heller angesteuert). Beim Einschalten kurz rot, grün, blau |
| Laden (vorbereitet) | – | CHG_EN an GPIO5, bleibt Low |
| Flash / PSRAM | 16 MB / 8 MB Octal | 4 MB / 2 MB Quad |
| Partitionen | 3 MB App, 9,9 MB FAT | 2 × 1,875 MB App, 192 KB LittleFS (ca. 15–25 Messungen + 250 Protokollzeilen, die Cloud speichert den Rest), [`partitions/supermini-4mb.csv`](partitions/supermini-4mb.csv). FAT geht auf 192 KB nicht (zu wenige 4-KB-Sektoren), die Partition heißt aber weiter `ffat` |
| Display (optional) | – | 0,96″-OLED SSD1306 an J1: SDA GPIO8, SCL GPIO9 (4,7-kΩ-Pull-ups auf der Platine), siehe [OLED-Anzeige](#oled-anzeige-eigene-platine) |

Im Web-Flasher gibt es dafür einen eigenen Knopf. Die Update-Datei für die Weboberfläche heißt `m18-bruecke-supermini-update.bin`.

Arduino IDE: in `m18_bridge.ino` die Zeile `// #define BOARD_SUPERMINI` aktivieren und `partitions/supermini-4mb.csv` als
`partitions.csv` neben die `.ino` kopieren. Dann *Board* „ESP32S3 Dev Module“, *Flash Size* „4MB“, *PSRAM* „QSPI PSRAM“,
*USB CDC On Boot* „Enabled“ einstellen. Das *Partition Scheme* ist egal, weil die `partitions.csv` Vorrang hat.
**Core 2.0.17 verwenden:** Mit Bluetooth, Cloud-Upload und Display ist die App mit Core 2.0.17 ca. 1,8 MB groß, mit Core 3.x ca. 2,0 MB –
das passt nicht in die 1,875-MB-App-Bereiche. Die CI baut den SuperMini deshalb mit 2.0.17, das DevKitC weiter mit 3.0.7.

## OLED-Anzeige (eigene Platine)

In der SuperMini-Variante zeigt ein **0,96″-OLED mit SSD1306** (128 × 64, I²C, Adresse 0x3C oder 0x3D, z. B. QIQIAZI) an der Buchse J1
(GND, VCC 3V3, SCL, SDA) den Zustand. Eine zusätzliche Bibliothek braucht es nicht. Module mit **SH1106** (meist 1,3″) zeigen ein verschobenes Bild und werden nicht unterstützt.

Schriften: große Ziffern und Überschriften in **Barlow Semi Condensed** (SIL Open Font License, als Bitmaps in
`m18_oled_fonts.h`, erzeugt mit `tools/gen_oled_fonts.py`), Kleingedrucktes in einer 5×7-Pixelschrift mit proportionalen Abständen.

**Zweifarbige Displays** (oben 16 Zeilen gelb, darunter blau – bei vielen 0,96″-Modulen üblich): Jeder Bildschirm hat seine Kopfzeile
(Titel bzw. Punkte und Schild) in den Zeilen 0–15, alles andere darunter; nichts reicht über die Farbgrenze. Auf einfarbigen Displays
sieht es genauso aus, nur ohne Farbwechsel.

| Bildschirm | Inhalt |
|---|---|
| **Countdown** | direkt nach dem Aufstecken (siehe [Automatisch auslesen](#automatisch-auslesen-beim-aufstecken)): oben „Akku auslesen“, darunter ein Ring mit großer Sekundenzahl 4 → 1. Der Ring verschwindet in jeder Sekunde einmal rundherum (im Uhrzeigersinn ab 12 Uhr), dahinter bleibt eine gepunktete Spur. Rechts „Abbrechen: BOOT drücken“, unten rechts WLAN- und Bluetooth-Symbol |
| **Lesen** | „Lese Akku“, Fortschritt groß in %, abgerundeter Balken mit laufenden Streifen |
| **Ergebnis** | oben der **Zustand in Punkten** („36/100“) und ein Schild GUT / MITTEL / SCHWACH / KRITISCH / UNBEKANNT, darunter Akkutyp (ohne Baujahre) und Temperatur, Pack-Spannung und Vollzyklen; unten zehn Punkte, einer je 10 Punkte Zustand |
| **Kein Akku / Fehler** | oben Kreis mit „!“ und „Kein Akku“ bzw. „Lesefehler“, darunter „Brücke richtig auf den Akku stecken.“ bzw. der Grund. „Kein Akku“ nur beim Auslesen per Knopf, App oder PC – das automatische Auslesen nach dem Einschalten bleibt ohne Akku still bei „Bereit“ |
| **Bereit** | vor dem ersten Lesen (z. B. an USB ohne Akku): Akku-Symbol, „Auf Akku stecken“, unten IP bzw. Name des Setup-WLANs |
| sonst | PC-Modus (USB-Sitzung), Firmware-Update mit Balken, BOOT gehalten („WLAN löschen?“ mit Ring), Hinweis „Schlafe in … s“ bzw. „Entsperrt m:ss“ unten als Pille |

- Symbole oben rechts: WLAN-Balken (verbindet: laufend), „AP“ im Einrichtungsmodus, Bluetooth-Rune wenn ein Handy verbunden ist, offenes Schloss wenn entsperrt.
- Das Ergebnis gilt auch für Auslesen vom PC. Schickt die Akku-Verwaltung `SHOW <status>`, steht ihre Bewertung im Schild.
- **Ohne Display** läuft die Firmware unverändert. Die Brücke sucht alle 10 s nach dem Display (Protokoll: „Display gefunden“ bzw. „Kein Display …“), `INFO` meldet `"display"`.
- Während Countdown, Lesen und Update wird etwa 16-mal pro Sekunde neu gezeichnet, sonst 5-mal. Gesendet werden nur geänderte Zeilen.
- Nach **2 min** ohne Nutzung wird das Display dunkel geschaltet, damit es weniger einbrennt. Im **Tiefschlaf** ist es aus (Display und Ladungspumpe, wenige µA).
- Vorschau ohne Hardware: `./sim_bridge oled` gibt alle Bildschirme als Text aus, `./sim_bridge oled <ordner>` als PBM-Bilder.
  Der Selbsttest prüft für jeden Bildschirm, dass nichts über die Farbgrenze zwischen Zeile 15 und 16 reicht.

## Automatisch auslesen beim Aufstecken

Im Aufsteckgehäuse und auf der eigenen Platine wird die Brücke aus dem Akku versorgt: **Aufstecken schaltet sie ein.**
Nach dem Einschalten (auch nach dem Aufwecken mit BOOT, der RESET-Taste oder einem Unterspannungs-Reset direkt beim Aufstecken,
höchstens zweimal) liest sie den Akku von selbst aus:

1. **4 Sekunden Countdown** – Display: Ring mit Sekunden, LED: weiß pulsierend im Sekundentakt. In der Zeit kommen WLAN und Bluetooth hoch.
   Ein Druck auf **BOOT** bricht ab, ebenso ein Akku-Befehl vom PC (USB) – der PC hat dann Vorrang.
2. **Lesen** wie über die Weboberfläche (Fortschritt auf Display und LED), das Ergebnis landet im Verlauf.
3. **Ergebnis** in Punkten auf dem Display, LED in der Ampelfarbe. Ist die Brücke mit einem Konto verknüpft und im WLAN, lädt sie es selbst hoch.
4. **App** (Bluetooth oder WLAN): Ist sie verbunden oder verbindet sie sich danach neu, folgt sie dem Countdown und dem Lesen und zeigt das
   Ergebnis sofort als neue Messung – mit Hochladen (angemeldet) und „Name & Gruppe“. Jede Messung hat eine `scan_id`; die App zeigt jede nur
   einmal als neu (gemerkt im Browser). Mehrere Akkus hintereinander: Brücke umstecken, die App verbindet sich wieder und zeigt den nächsten.

Nach einem Neustart aus Software (Update, Befehl, Absturz) oder über USB vom PC wird nicht automatisch gelesen. Abschalten: **Gerät → Automatisch auslesen**
(`POST /api/power` mit `autoscan=0|1`). Ohne Akku (z. B. an USB auf dem Tisch) findet das automatische Auslesen nichts: Das Display
bleibt bei „Bereit“, die LED wird nicht rot und `/api/last` behält die letzte Messung (Ereignislog: „kein Akku aufgesteckt“).
`INFO` und `/api/status` melden `auto_ms` (Restzeit des Countdowns) und `scan_id` (letzte Messung); `/api/last` enthält `scan_id`
und bei automatischen Messungen `"auto":true`.

## Status-LED (Onboard-RGB-LED)

Die WS2812-LED auf dem Board zeigt den Zustand. Ab Werk ist **GPIO48** eingestellt (DevKitC-1 v1.0 und die meisten
N16R8-Boards); bei DevKitC-1 v1.1 sitzt sie auf **GPIO38**. Pin und Helligkeit stellst du in der Weboberfläche unter
**Gerät → Status-LED** ein, ohne neu zu flashen. „Testen“ lässt die LED rot, grün, blau und weiß leuchten. Leuchtet dabei
nichts, ist der andere Pin der richtige.

| LED | Bedeutung |
|---|---|
| Grün (dauerhaft) | Im WLAN verbunden, bereit |
| Blau blinkend | Einrichtungsmodus (eigenes WLAN „M18-Bridge-XXXX“) |
| Lila | Verbindet gerade mit dem WLAN |
| Weiß pulsierend | Countdown vor dem automatischen Auslesen (nach dem Aufstecken) |
| Gelb pulsierend | Liest den Akku aus |
| Grün, 4 s | Auslesen erfolgreich |
| Rot blinkend, 4 s | Auslesen fehlgeschlagen |
| Weiß blinkend | Der PC liest gerade über die Brücke |
| Türkis blinkend | Einstellungen entsperrt (nach kurzem BOOT-Druck) |
| Lila schnell blinkend | Firmware-Update läuft |
| Rot schnell → rot dauerhaft | BOOT wird gehalten → nach 5 s werden die WLAN-Daten gelöscht |

## Zuverlässigkeit

| Maßnahme | Wirkung |
|---|---|
| J2 sofort beim Start Low, 2,2-kΩ-Pull-Down, Auto-Idle nach 8 s | Keine versehentlich gezählten „Dumb Charges“ |
| Ruhezustand über TX-Invertierung im UART statt UART aus/an | Kein Umhängen von Pins, gleiches Verhalten auf Core 2.x und 3.x |
| WLAN-Aufbau im Hintergrund | USB antwortet sofort nach dem Einschalten, auch während das WLAN verbindet |
| Bis zu 3 Reset-Versuche, Wiederholung und Resync pro Block | Ein verlorenes Byte bricht das Auslesen nicht ab |
| Abbruch nach 3 Blöcken ohne Antwort, wenn auch der Sync ausbleibt | Gezogener Akku → Fehlermeldung nach wenigen Sekunden statt Hängen |
| Nicht unterstützte Register überspringen | Ältere Akkus (z. B. 5 Ah XC) haben die Forge-Register 0x4000–0x401F / 0x6000–0x600C nicht. Die Brücke liest trotzdem alles andere aus (`blocks_unsupported` im Ergebnis). |
| Plausibilitätsprüfung | Unplausible Zellspannungen, fehlende Blöcke und Prüfsummenabweichungen erscheinen als Warnung |
| Auslesen über die Webseite in eigenem Task | Webserver, LED, USB und BOOT-Taste bleiben bedienbar |
| Mutex auf der Akku-Leitung | PC und Webseite können nie gleichzeitig senden. Der andere bekommt `ERR BUSY`, die PC-Software wartet automatisch. Über Bluetooth kommt `ERR BUSY` während eines Auslesens sofort, statt die Hauptschleife warten zu lassen. |
| Eigene USB-Ausgabe (native USB, Core 2.0.17) | Der USB-Treiber des Cores parkt nach einer kurzen Lücke in der Verbindungserkennung Antworten, bis der PC den nächsten Befehl schickt, und kann bei vollem Puffer endlos warten. Die Brücke schreibt nur, was in den Puffer passt, stößt das Senden nach jeder Ausgabe neu an und prüft alle 50 ms, ob etwas hängt (`usb_kicks`, `usb_dropped` in `INFO`). |
| Task-Watchdog (30 s) | Hängt die Hauptschleife, startet der ESP neu. Der Grund steht unter Gerät → „Letzter Neustart“. 30 s statt der üblichen 5 s, weil ein Handy, das mitten in einer Anfrage hängen bleibt, den Webserver bis zu ~10 s in einem Socket-Zugriff blockieren kann. |
| Unterspannungs-Erkennung | Nach einem Brownout-Neustart läuft das WLAN mit reduzierter Sendeleistung (8,5 statt 15 dBm), damit der ESP hochkommt statt in einer Neustart-Schleife zu hängen. Gerät → „Stromversorgung“ zeigt die Anzahl. |
| Heap-Wächter | Bei Speicherknappheit kontrollierter Neustart, wenn gerade nichts läuft |
| WLAN-Stromsparmodus aus, mDNS-Neustart bei neuer IP | Zuverlässige Erreichbarkeit und Suche |
| Asynchrone WLAN-Suche | Der WLAN-Scan blockiert nichts |
| USB: Sende-Timeout 0, Zeilenlänge begrenzt | Kein Hängen, wenn kein PC am USB lauscht |

Hinweis für die Kommandozeile: Nach 8 s ohne Befehl legt die Brücke J2 automatisch auf Low. Wer in der
interaktiven Shell zwischen `m.reset()` und `m.cmd(...)` länger wartet, bekommt `ERR IDLE`, dann einfach erneut `m.reset()`.
`read_id()`, `health()` und die GUI sind davon nicht betroffen.
| PC-Seite: automatische Wiederholung, USB wird nach Reset neu geöffnet | WLAN-Aussetzer oder ein ESP-Neustart brechen einen Lesevorgang nicht ab |

**Sperre für Einstellungen:** WLAN-Daten ändern oder löschen und Firmware aufspielen geht nur
- über das Einrichtungs-WLAN der Brücke, oder
- über USB, oder
- **2 Minuten nach einem kurzen Druck auf die BOOT-Taste** (LED türkis).

So kann niemand aus dem Kunden-WLAN die Brücke umkonfigurieren oder fremde Firmware aufspielen. Auslesen,
Akku-Test und LED-Einstellung bleiben frei.

### Neustart-Schleife, „Unterspannung (Brownout)“

Startet der ESP immer wieder neu und meldet `reset=Unterspannung (Brownout)` (im Log viele Zeilen `rst:0x3 (RTC_SW_SYS_RST)`),
bricht beim WLAN-Start die Versorgung ein. Der ESP32-S3 zieht dabei kurz mehrere 100 mA.

- Anderes, kurzes **USB-Kabel** und einen USB-Anschluss **direkt am PC** (kein passiver Hub, keine Frontbuchse) verwenden.
- Im Aufsteckgehäuse: Ausgang des HW-411 nachmessen, er muss **5,0 V** liefern (nicht 3,3 V). Sitzt die Sicherung fest?
- Lötbrücke „IN-OUT“ am Board offen lassen, sonst arbeiten USB und Wandler gegeneinander.

Die Firmware fängt das so weit wie möglich ab (reduzierte Sendeleistung nach einem Brownout), eine schwache Versorgung bleibt aber ein Risiko für das Auslesen.

## Firmware-Update ohne Arduino IDE

1. In der Arduino IDE *Sketch → Kompilierte Binärdatei exportieren*.
   Hochgeladen wird `m18_bridge.ino.bin`, nicht die Datei mit „merged“ oder „bootloader“ im Namen.
2. Am Gerät kurz **BOOT** drücken (LED türkis).
3. In der Weboberfläche unter **Gerät → Firmware-Update** die Datei wählen und auf **Firmware hochladen** klicken. Das Gerät startet danach neu.

Die Partition „16M Flash (3MB APP/9.9MB FATFS)“ hat zwei App-Bereiche. Ein abgebrochenes Update lässt die alte Firmware
lauffähig.

Die Brücke prüft das Update, bevor sie es aktiviert: Jedes Image dieser Firmware enthält seine Board-Kennung (`"board":"devkitc"`
bzw. `"supermini"`, ab 1.14). Ein Image für das **andere Board** lehnt sie ab („Falsche Firmware: Die Datei ist für den SuperMini …“),
denn es würde zwar starten, aber mit den falschen Pins nicht mit dem Akku sprechen. Dateien ohne Kennung (fremde Firmware, Versionen
vor 1.14) werden ebenfalls abgelehnt – die gehen nur über den Web-Flasher per USB. Läuft gerade ein Auslesen, kommt „Akku wird gerade
ausgelesen – Update gleich nochmal starten“ (früher wurde das Update dann still übersprungen und trotzdem neu gestartet).

## Flashen im Browser (ohne Arduino IDE)

**[akkuscan.app/flasher](https://akkuscan.app/flasher/)** in Chrome oder Edge öffnen, das Board per USB-C anstecken und auf
**Installieren** klicken.
- Bei der ersten Installation „Gerät löschen“ anhaken.
- **Bei Updates nicht** anhaken, sonst gehen WLAN-Daten und gespeicherte Messungen verloren.

Die Seite baut GitHub Actions bei jeder Firmware-Änderung neu (`.github/workflows/firmware.yml`). Die `.bin`-Dateien
hängen zusätzlich an jedem Release.

## Flashen (Arduino IDE 2)

1. *Datei → Einstellungen → Zusätzliche Boardverwalter-URLs*:
   `https://espressif.github.io/arduino-esp32/package_esp32_index.json`
2. *Boardverwalter*: „esp32 by Espressif Systems“ installieren (Version 3.x empfohlen, 2.0.x geht auch).
3. `esp32-bridge/m18_bridge/m18_bridge.ino` öffnen. Die `.h`-Dateien im selben Ordner werden mitkompiliert.
4. Unter *Werkzeuge* einstellen:

   | Einstellung | Wert |
   |---|---|
   | Board | **ESP32S3 Dev Module** |
   | Flash Size | **16MB (128Mb)** |
   | PSRAM | **OPI PSRAM** |
   | Partition Scheme | **16M Flash (3MB APP/9.9MB FATFS)** |
   | USB CDC On Boot | **Enabled** |
   | USB Mode | Hardware CDC and JTAG |

5. Board an die Buchse **„USB“** anschließen, Port wählen und **Hochladen** klicken.

Mit „USB CDC On Boot: Enabled“ funktionieren **beide** USB-Buchsen des DevKits für die PC-Software:
„USB“ (nativ) und „UART“ (CH343). Zusätzliche Bibliotheken sind nicht nötig.

Im seriellen Monitor (115200 Baud) erscheint `M18BRIDGE READY 1.5 host=m18-bridge-xxxx.local …`.
Ein Schnelltest: `PING`, dann `SCAN` (liest den Akku komplett aus und gibt JSON zurück).

## WLAN einrichten (beim Kunden)

1. Brücke einschalten. Ohne eingerichtetes WLAN öffnet sie das WLAN **`M18-Bridge-XXXX`** mit dem Passwort **`m18bridge`**.
2. Mit dem Handy verbinden. Die Einrichtungsseite öffnet sich automatisch; sonst http://192.168.4.1 aufrufen.
3. **Netzwerke suchen** → Kunden-WLAN antippen → Passwort eingeben → bei Bedarf den Gerätenamen ändern → **Verbinden**.
4. Die Seite zeigt **„Verbunden!“** mit Adresse (`http://m18-bridge-xxxx.local`) und IP. Der Einrichtungs-Hotspot
   schließt sich nach 90 s. Danach das Handy wieder ins normale WLAN bringen.

Weitere Fälle:

- **Gespeichertes WLAN nicht erreichbar** (z. B. Router aus): Nach 60 s öffnet die Brücke wieder den
  Einrichtungs-Hotspot. Solange niemand damit verbunden ist, versucht sie jede Minute, das gespeicherte WLAN zu erreichen.
- **Zurücksetzen:** im Tab WLAN auf „WLAN-Daten löschen“ tippen (dafür vorher kurz BOOT drücken) oder die **BOOT-Taste 5 s gedrückt halten**.
- **Später ein anderes WLAN:** Kurz BOOT drücken und innerhalb von 2 Minuten im Tab WLAN neu verbinden.
- **Über USB:** `WIFI MeinWLAN|MeinPasswort`, `HOST werkstatt-akku`, `RESTART`

## Akku direkt auf der Brücke auslesen

`http://m18-bridge-xxxx.local` öffnen → Tab **Akku** → **Akku auslesen** (ca. 7 s). Angezeigt werden:

- Zustand (Schätzung, gleiche Formel wie die PC-Datenbank) mit den einzelnen Abzügen
- Modell, E-Seriennummer, Notiz
- Pack-Spannung, Temperatur, Imbalance, Zellspannungen
- Vollzyklen, entladene Ah/Wh, Ladungen, Überhitzung, Unterspannung, Ladung bei Zelle < 2,5 V
- Herstell- und Ladedaten, Ladezeit, Zeit am Werkzeug

Die letzte Messung bleibt bis zum Neustart erhalten und ist als JSON abrufbar (`/api/last`).

Das Alter rechnet die Brücke mit der Internetzeit (NTP), ohne Internet mit der Uhr im Akku.

Für den **Verlauf und die Alterung über Zeit** gehört der Akku in die PC-Datenbank. Die Brücke zeigt nur die aktuelle Messung.

### Alle Werte

Unter dem Ergebnis steht die Karte **„Alle Werte aus dem Akku“**: jeder der 185 Werte, die auch die PC-Software liest, nach Gruppen sortiert.
Die Histogramme (Entladezeit nach Strom, Ladungen nach Spannung und Temperatur, Ladedauer) sind als Balken dargestellt.
Werte, die ein Akku nicht hat (z. B. Forge-Register bei älteren 5-Ah-Akkus), stehen als „nicht verfügbar“.
<img src="../docs/images/esp-alle-werte.png" alt="Alle Werte auf dem Handy" width="320">

Mit **„Alle Werte als CSV“** bzw. **„Rohdaten (JSON)“** lässt sich alles direkt auf dem Handy speichern, auch bei gespeicherten Messungen im Tab „Verlauf“.

Die Bezeichnungen kommen aus `m18.py` und werden mit `python esp32-bridge/tools/gen_regs.py` in `web_ui.h` übernommen
(danach `python esp32-bridge/tools/gen_app.py`, siehe unten).

## Ergebnis auf der LED

Nach jedem Auslesen zeigt die LED **30 Sekunden** das Ergebnis:

| LED | Bedeutung |
|---|---|
| Grün | Zustand gut |
| Gelb | beobachten |
| Rot | schwach, kritische Warnung oder eine Zelle unter 2,5 V |
| Rot blinkend | Auslesen fehlgeschlagen |

Das gilt auch, wenn der **PC** über die Brücke ausliest: Die Akku-Verwaltung schickt dann `SHOW <status>`, bewertet mit ihrer Datenbank inklusive der Warnungen.

## Energiesparmodus

Wird die Brücke aus dem Akku versorgt (Aufsteckgehäuse), zieht sie wach ca. 30–40 mA bei 18 V. Ein 5-Ah-Akku wäre damit in etwa
einer Woche leer. Deshalb geht sie nach einer einstellbaren Ruhezeit in den **Tiefschlaf**: Standard 30 min, einstellbar unter
*Gerät → Energiesparen* von „nie“ bis 4 Stunden.

- Als Benutzung zählen Webseite, USB-Befehle und ein Handy im Einrichtungs-WLAN. **Nicht** dazu zählen die UDP-Suche und Anfragen mit dem Header
  `X-M18-Background: 1`; den setzt der automatische Abgleich der PC-Software.
- Im Schlaf bleibt **J2 per Pin-Hold auf Low**, WLAN, LED und OLED sind aus.
- **Aufwecken:** BOOT-Taste drücken oder den Akku ab- und wieder anstecken. Unter *Gerät → Letzter Neustart* steht dann „Aufgewacht aus dem Energiesparmodus“.
- Step-down-Wandler und der Pull-up des Pegelwandlers an B+ ziehen auch im Schlaf noch einige mA. Nach Gebrauch abziehen oder einen Schalter einbauen.

## Messungen speichern und in die PC-Datenbank übernehmen

**Jede erfolgreiche Messung wird auf der Brücke gespeichert.** Das gilt für das Handy, die Weboberfläche und `SCAN`. Liest die PC-Software über die Brücke, speichert sie selbst in ihrer Datenbank (`SCAN NOSTORE`).
Gespeichert werden Zeitpunkt, optional Standort/Kunde und Kommentar (vor dem Auslesen eingeben), die dekodierten Werte
und **alle Rohregister**. Der Speicher reicht für mehrere tausend Messungen (FAT-Partition, ca. 3 KB pro Messung), beim SuperMini für ca. 15–25 (eine Messung belegt je nach Akku 4 oder 8 KB).
Wird er knapp, werden zuerst die ältesten schon übernommenen Messungen gelöscht.

**Übernehmen in die PC-Datenbank:**
1. `python gui/m18_gui.py` → **Auslesen** → Brücke verbinden (WLAN oder USB).
2. Die Karte **„Auf der Brücke gespeichert“** zeigt alle neuen Messungen. Auswählen und auf **Übernehmen** klicken.
3. Übernommene Messungen sind auf der Brücke als „übernommen“ markiert und werden nicht erneut angeboten.

Was beim Übernehmen passiert:
- Neue Akkus werden automatisch angelegt.
- Bei bekannten Akkus wird der Standort aktualisiert und der Kommentar mit Datum angehängt.
- Doppelte Messungen erkennt das Programm und überspringt sie.
- Warnungen (Zustandsabfall, Imbalance …) entstehen genau wie bei einer Messung am PC.

Ohne Netzwerkverbindung zwischen PC und Brücke: Im Tab **Verlauf** auf **„Alle als JSON exportieren“** tippen (z. B. am Handy),
dann in der PC-Software **Einstellungen → „Messungen der ESP32-Brücke importieren“**. Bereits vorhandene Messungen werden übersprungen.

Kommandozeile:

```bash
python m18_bridge.py --bridge m18-bridge-ab12.local --sync
```

**Zeitstempel ohne Internet:**
- Beim Auslesen über die Webseite schickt das Handy seine Uhrzeit mit.
- Beim Verbinden mit der PC-Software stellt der PC die Uhr der Brücke.
- Fehlt beides, errechnet der PC den Zeitpunkt aus der Laufzeit der Brücke (solange sie seit der Messung nicht neu gestartet ist).
  Sonst nimmt er die Uhr im Akku.

Die PC-Software dekodiert gespeicherte Messungen aus den **Rohregistern mit demselben Code wie eine Live-Messung**.
Für den Alterungsverlauf macht es also keinen Unterschied, ob am PC oder mit dem Handy gemessen wurde.

## Passwortschutz (optional)

In der Weboberfläche unter **Gerät → Zugriffsschutz** setzt du ein Passwort. Dafür vorher kurz BOOT drücken, oder über USB `PASS meinpasswort`.

- Danach fragen Browser **und** PC-Software danach. Der Benutzer ist immer `m18`.
- Die PC-Software merkt sich das Passwort lokal in ihrer Datenbank.
- Ab 8 Zeichen gilt das Passwort auch für das Einrichtungs-WLAN (statt `m18bridge`).
- Fehlversuche werden zunehmend verzögert.
- **Passwort vergessen:** BOOT 5 s halten setzt WLAN-Daten und Passwort zurück.
- Ausschalten: Feld leer lassen und speichern, oder `PASS OFF` über USB.

Über USB ist kein Passwort nötig, denn wer das Kabel einstecken kann, hat das Gerät ohnehin in der Hand.
HTTP-Basic-Auth ist im lokalen Netz unverschlüsselt; als Schutz gegen neugierige Mitbenutzer im Kunden-WLAN reicht es.

## Mit der PC-Software (Web-GUI) verwenden

`python gui/m18_gui.py` → **Auslesen** → Adapter wählen:

- **ESP32-Brücke (WLAN)**: Die GUI sucht automatisch. Ein Klick auf **Suchen** schickt einen UDP-Broadcast auf Port 18018,
  und alle Brücken im Netz melden sich. Alternativ trägst du `m18-bridge-xxxx.local` oder die IP direkt ein.
- **ESP32-Brücke (USB)**: Ein angeschlossener ESP32-S3 ist im Port-Menü als „ESP32-S3 (M18-Brücke)“ markiert und
  wird automatisch vorgewählt.

Danach **Verbinden** → **Akku auslesen** → speichern. Für WLAN braucht der PC nur die Python-Standardbibliothek,
für USB zusätzlich `pyserial`.

Sollte die Suche nichts finden (Firewall, Gäste-WLAN mit Client-Isolation), in der Windows-Firewall Python
für „Private Netzwerke“ erlauben oder die Adresse direkt eintragen.

**Kommandozeile:**

```bash
python m18_bridge.py --discover
```

```bash
python m18_bridge.py --bridge m18-bridge-ab12.local --health
```

```bash
python m18_bridge.py --bridge COM7
```

Die erste Zeile sucht Brücken im Netz. Die zweite gibt einen Health-Report aus. Die dritte öffnet eine interaktive Shell mit `m.scan()`, `m.health()` und `m.read_id()`.

## Eine App für WLAN und Bluetooth

Es gibt **eine** App: die Weboberfläche der Brücke. Sie läuft auf zwei Wegen und kann auf beiden dasselbe.

- **Im WLAN:** direkt von der Brücke (`http://192.168.4.1` im Einrichtungs-WLAN bzw. `http://m18-bridge-xxxx.local`).
- **Per Bluetooth:** als **Akku-App** unter **[akkuscan.app](https://akkuscan.app/)**.
  - **Android:** in **Chrome** öffnen (optional „Zum Startbildschirm hinzufügen“).
  - **iPhone:** Safari kann kein Bluetooth. Die kostenlose App **Bluefy – Web BLE Browser** installieren und die Seite darin öffnen.
  - **Verbinden** tippen, **M18-Bridge-…** wählen. Das Handy behält sein Internet, weil es nicht ins WLAN der Brücke wechselt.

Auf beiden Wegen: Akku auslesen (alle 185 Werte, Ablauf), Verlauf der Brücke, WLAN einrichten, LED, Energiesparen, Passwort, Protokoll, Cloud.
Nur das Firmware-Update und der Download des ganzen Protokolls gehen ausschließlich im WLAN.
Einstellungen ändern geht wie bisher nur im Einrichtungs-WLAN oder nach einem kurzen Druck auf die BOOT-Taste. Ist ein Passwort gesetzt, fragt die App danach.
Jeder Befehl über Bluetooth zählt als Nutzung (die App fragt alle 3 s den Status ab), so geht die Brücke bei offener App nicht in den
Tiefschlaf. Eine Verbindung ohne Befehle hält sie nicht wach – Windows lässt eine Bluetooth-Verbindung auch nach dem Schließen des
Programms offen.
Die Brücke bleibt auch während einer Verbindung sichtbar: Verbindet sich ein anderes Gerät, wird die ältere Verbindung getrennt
(die neueste hat Vorrang). Sonst fände das Handy die Brücke nicht, solange ein PC die Verbindung noch hält.

**Technik:**
- Bluetooth LE mit Nordic-UART-Dienst (`6e400001-b5a3-f393-e0a9-e50e24dcca9e`, RX `…0002` schreiben, TX `…0003` Benachrichtigungen),
  eine Textzeile pro Befehl wie über USB.
- Die Webseite ruft `/api/...` auf. Über Bluetooth beantwortet `webble/ble-shim.js` diese Aufrufe mit dem Befehl `API <GET|POST> <pfad> <k=v&...>`.
  Die Firmware hat für beide Wege nur **eine** Umsetzung (`apiHandle`).
- `webble/app.html` = `web_ui.h` + `ble-shim.js`, erzeugt mit `python esp32-bridge/tools/gen_app.py`. Dasselbe Skript schreibt
  `m18_bridge/web_ui_gz.h`: die Seite gzip-komprimiert (107 → 35 KB), so liegt sie in der Firmware und wird mit
  `Content-Encoding: gzip` ausgeliefert. **Nach jeder Änderung an `web_ui.h` das Skript ausführen.** Die Tests prüfen beides.
- Ältere Befehle für einfache Bluetooth-Werkzeuge (nRF Connect o. ä.): `AUTH <passwort>`, `META <standort>|<kommentar>`, `SCAN` (mit `PROG <prozent>`-Zeilen).

## Cloud (Supabase)

Alle Messungen landen auf Wunsch zentral in **Supabase**: alle Rohregister, also alle 185 Werte, dazu Ablauf, Standort, Kommentar und Zeitpunkt.
Details zur Datenbank stehen in [`supabase/README.md`](../supabase/README.md).

- **Konto:** Tab **Cloud**, Anmelden oder Konto anlegen (E-Mail, Passwort, Bestätigungs-Mail), Passwort vergessen, Konto löschen.
  Jedes Konto bekommt eine eigene Firma, später lassen sich Kollegen dazuholen.
- **Hochladen aus der App:** Nach jedem Auslesen wird die Messung hochgeladen. Ohne Internet (z. B. im Einrichtungs-WLAN) wartet sie in der App,
  das Symbol ↑ am Tab zeigt die Anzahl, und sie wird nachgeholt.
- **Meine Akkus:** alle Akkus der Firma mit letztem Zustand, Verlauf jedes Akkus, jede Messung komplett mit allen Werten.
- **Brücke verknüpfen** (Tab **Gerät → Cloud**, angemeldet, BOOT-Taste kurz drücken): Die Brücke bekommt einen eigenen Geräteschlüssel.
  Danach lädt sie ihre gespeicherten Messungen **selbst** hoch, sobald sie im WLAN Internet hat, auch ohne Handy.
  Sie arbeitet die Messungen der Reihe nach ab, verschlüsselt per HTTPS mit Prüfung des Server-Zertifikats.
  Hochgeladene Messungen werden markiert, die Übernahme in die PC-Datenbank bleibt davon unabhängig.
- Lädt dieselbe Messung von App und Brücke hoch, wird sie nur einmal gespeichert.
- Befehle: `CLOUD` (Status), `CLOUD SYNC`, `CLOUD OFF`, `CLOUD SET <url> <key> <token>` (setzt die App).

## Protokoll

Die Brücke schreibt mit, was sie und der Akku tun. Die Einträge stehen unter **Gerät → Protokoll**, lassen sich dort als Datei herunterladen
und sind über `LOG` bzw. `/api/log` auch für die PC-Software abrufbar. Nach einem Neustart zeigt `LOG` auch die letzten 50 Zeilen
vor dem Neustart (z. B. „Neustart: Befehl RESTART“).

```
B12 +3.1s SYS  Start: Firmware 1.10 (Build …), Grund: Watchdog, Unterspannungs-Neustarts: 0, Speicher 251 KB, …
B12 +5.8s WLAN WLAN verbunden: Werkstatt, http://m18-bridge-ab12.local (192.168.178.57), -61 dBm, Kanal 6
B12 +62.0s 2026-11-07 18:43:12Z PC   PC 192.168.178.20: SCAN NOSTORE -> OK 40-123456 5Ah XC (<= 2018)
B12 +55.2s 2026-11-07 18:43:05Z AKKU Wecken 1/3: keine Antwort auf Sync
B12 +60.9s 2026-11-07 18:43:11Z AKKU 1. Durchlauf: 19 ok, abgelehnt: 4000 400A 4014 …
```

- `B12` ist der 12. Start des Geräts, `+55.2s` die Zeit seit dem Start, danach die Uhrzeit (UTC), sobald die Uhr gestellt ist.
- **SYS**: Start mit Neustartgrund, Einstellungen, Updates, Neustarts, Tiefschlaf, alle 30 min eine Statuszeile (WLAN, Speicher).
- **WLAN**: Verbinden, Verbindung verloren und wieder da, Einrichtungs-WLAN auf und zu.
- **PC** / **WEB**: Befehle vom PC (USB oder WLAN, mit Adresse) und von der Webseite, falsche Passwörter. Häufige Abfragen (`PING`, `INFO`, `READ` …) nur bei Fehlern.
- **AKKU**: Ablauf jedes Auslesens: Weckversuche, abgelehnte oder fehlende Register, Wiederholungen, Ergebnis.
  Derselbe Ablauf steht auch im Ergebnis (`trace`), auf der Webseite unter „Ablauf beim Auslesen“ und im Protokoll der PC-Software.

Das Protokoll liegt im Flash (rund 1500 Zeilen, die ältesten werden gelöscht) und übersteht Neustarts. Warnungen und Fehler werden sofort gespeichert,
der Rest in Blöcken. Zeilen, die bei einem Absturz, Watchdog oder Unterspannung noch nicht im Flash waren, bleiben im RTC-Speicher erhalten
und werden beim nächsten Start als „wiederhergestellt“ eingetragen (nicht bei einem echten Stromausfall).

## Schnittstellen

**Textprotokoll** (USB 115200 Baud oder `POST /cmd`, eine Zeile pro Befehl, eine Antwortzeile pro Befehl):

| Befehl | Antwort | Bedeutung |
|---|---|---|
| `PING` | `OK M18BRIDGE 1.5` | Erkennung |
| `RESET` | `OK ACK` / `ERR NOACK [xx]` | TX 300 ms Low, 300 ms High, Sync 0xAA |
| `IDLE` / `HIGH` | `OK` | TX auf Low halten / UART aktiv |
| `READ <addr> <len>` | `OK <Antwortrahmen hex>` | Register lesen (wie `M18.cmd`). Der Akku beendet seine Sitzung nach einer kurzen Pause – kommt der Befehl später als ~20 ms nach dem letzten, weckt die Brücke ihn vorher selbst neu (`RESET` vorher bleibt nötig) |
| `NOTE <addr> <byte>` | `OK <hex>` | Ein Zeichen der Notiz schreiben, **nur 0x23–0x36** (weckt den Akku wie `READ`) |
| `SCAN [NOSTORE]` | `OK {json}` | Komplett auslesen, dekodieren, im Verlauf speichern (mit `NOSTORE` nicht speichern – so liest die PC-Software) |
| `TIME <unix>` | `OK <jetzt>` | Uhr stellen, falls nicht per NTP gestellt |
| `HSTAT` | `OK {count, unsynced, free_kb, …}` | Speicherstand |
| `HLIST <nach-id> [max] [new\|all]` | `OK {"items":[…],"next":id}` | Gespeicherte Messungen (seitenweise) |
| `HGET <id>` | `OK {"meta":{…},"scan":{…}}` | Eine Messung komplett |
| `HACK <id>` / `HDEL <id>` / `HCLEAR [all]` | `OK` | Als übernommen markieren / löschen / übernommene löschen |
| `LOG [n]` | `OK {"boot","total","lines":[...]}` | Letzte n Zeilen des Protokolls (max. 250) |
| `PASS <pw>` / `PASS OFF` | `OK` | Passwort setzen (nur USB oder entsperrt) |
| `SHOW good\|watch\|weak\|critical\|fail` | `OK` | Ergebnis 30 s auf der LED zeigen |
| `INFO` | `OK {json}` | Version, WLAN, IP, Speicher … |
| `WIFI ssid\|pass`, `WIFI OFF`, `HOST name`, `RESTART` | `OK …` | Einstellungen |

**HTTP:**

| Pfad | Inhalt |
|---|---|
| `GET /` | Weboberfläche |
| `POST /api/read` (t, loc, comment) | Auslesen starten (läuft im Hintergrund, wird gespeichert) |
| `GET /api/history?after=&max=&filter=new\|all` | Gespeicherte Messungen |
| `GET /api/history/item?id=`, `GET /api/history/stats` | Eine Messung / Speicherstand |
| `POST /api/history/delete` (id), `POST /api/history/clear` | Löschen |
| `POST /api/password` (pass) | Passwort setzen (nur entsperrt) |
| `POST /api/power` (sleep_min) | Ruhezeit bis zum Tiefschlaf (0 = nie) |
| `GET /api/log?n=150` | Letzte Zeilen des Protokolls (JSON) |
| `GET /api/log.txt` | Ganzes Protokoll aus dem Flash als Textdatei |
| `POST /api/log/clear` | Protokoll löschen (nur entsperrt) |
| `GET /api/last` | Letzte Messung (JSON) |
| `GET /api/info` | Gerätestatus |
| `GET /api/status` | Läuft ein Auslesen? Fortschritt in % |
| `GET /api/networks` | WLAN-Scan (asynchron, wiederholt abfragen bis `scanning:false`) |
| `POST /api/led` (pin, brightness), `POST /api/led/test` | Status-LED |
| `POST /api/update` | Firmware hochladen (nur entsperrt) |
| `GET /api/wifi`, `POST /api/wifi` (ssid, pass, host) | WLAN-Status / verbinden (nur entsperrt) |
| `POST /api/wifi/forget` | WLAN-Daten löschen (nur entsperrt) |
| `POST /cmd` | Textprotokoll (siehe oben) |

**Auffinden:**

- UDP-Broadcast `M18BRIDGE?` an Port 18018 → Antwort `M18BRIDGE 1.5 host=… ip=… http=80 mac=… auth=0|1 unsynced=N`
- mDNS `<name>.local`, Dienste `_http._tcp` und `_m18bridge._tcp`

Bewusst eingeschränkt: Die Brücke kann nur **lesen** und die **Notiz** schreiben – so wie `m18.py` mit
`read_id()`/`write_message()`. Zähler, Kalibrierung oder Firmware des Akkus fasst sie nicht an.
Die Weboberfläche hat keine Anmeldung. Jeder im selben WLAN kann den Akku auslesen.

## Dateien

| Datei | Inhalt |
|---|---|
| `m18_bridge/m18_bridge.ino` | Sketch: UART, USB, WLAN, Captive Portal, mDNS/UDP-Suche, Webserver, LED, BOOT-Taste |
| `m18_bridge/m18_proto.h` | Akku-Protokoll (Reset/Sync, Rahmen, Prüfsumme, Bitspiegelung) |
| `m18_bridge/m18_reader.h` | Direktes Auslesen und Dekodieren, Zustandsschätzung |
| `m18_bridge/m18_oled.h` | OLED-Anzeige: 5×7-Schrift, Bildspeicher, Formen (Ring, abgerundete Rechtecke), Bildschirme (der I²C-Treiber steht im Sketch) |
| `m18_bridge/m18_oled_fonts.h` | Barlow-Schriften als Bitmaps (erzeugt, nicht von Hand ändern) |
| `tools/gen_oled_fonts.py` | erzeugt `m18_oled_fonts.h` aus den Barlow-TTF-Dateien (Pillow) |
| `m18_bridge/m18_history.h` | Messungsspeicher (Datei pro Messung, Rotation, Übernahme-Markierung) |
| `m18_bridge/m18_commands.h` | Textprotokoll |
| `m18_bridge/web_ui.h` | Weboberfläche (HTML/JS, Quelle; in die Firmware kommt `web_ui_gz.h`) |
| `m18_bridge/web_ui_gz.h` | Weboberfläche gzip-komprimiert für den Flash (erzeugt mit `tools/gen_app.py`) |
| `m18_bridge/m18_ota.h` | Prüfung beim Firmware-Update: für welches Board ist das hochgeladene Image? |
| `test/sim_bridge.cpp` | PC-Test des Protokollkerns mit simuliertem Akku |
| `test/test_bridge.py` | Ende-zu-Ende-Test: `m18_bridge.py`, `m18.py` und GUI-Backend über USB (pty) und HTTP |
| `test/test_history.py` | Speichern → Übernehmen in die Datenbank, Zeitbestimmung, Datei-Import, Passwort |

## Tests ohne Hardware

**Selbsttest des Protokollkerns:**

```bash
g++ -std=c++17 -I esp32-bridge/m18_bridge esp32-bridge/test/sim_bridge.cpp -o sim_bridge
```

```bash
./sim_bridge test
```

Die OLED-Bildschirme als Text ansehen:

```bash
./sim_bridge oled
```

**Ende-zu-Ende-Test:**

```bash
python -m unittest esp32-bridge/test/test_bridge.py esp32-bridge/test/test_history.py -v
```

Die `.h`-Dateien sind reines C++ und laufen gleich auf dem ESP32 und auf dem PC. Der Sketch selbst
(WLAN/Webserver) lässt sich nur mit dem ESP32-Core bauen.
