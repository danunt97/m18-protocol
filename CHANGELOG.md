# Changelog

## 1.18 – Kein Absturz mehr bei der WLAN-Suche
- **Behoben: Die Brücke startete neu, sobald sie nach WLANs suchte** (Netzliste auf der Einrichtungsseite). WLAN und Bluetooth
  teilen sich die Funkeinheit; läuft Bluetooth, verlangt ESP-IDF den Modem-Sleep des WLAN und bricht sonst hart ab
  („Should enable WiFi modem sleep when both WiFi and Bluetooth are enabled“). Die Firmware schaltete ihn seit Version 1.0 ab –
  seit Bluetooth (1.11) führte das zum Absturz. Mit gespeichertem WLAN konnte es auch beim Neuverbinden passieren.
  Der Modem-Sleep bleibt jetzt an. Am echten Akku geprüft: Netzsuche ohne Neustart, Hardware-Test über USB 16/16.

## 1.17 – SuperMini: Speicher, USB und Bluetooth am echten Akku getestet
- **Hardware-Test vom PC** (`esp32-bridge/test/hil_bridge.py`): prüft eine Brücke auf einem echten Akku über USB und Bluetooth LE –
  Befehle, Fehlerfälle, Wecken und Register lesen, Auslesen mit Fortschritt, Verlauf, Web-API, gesperrte Einstellungen, Parallelbetrieb,
  Neuverbinden, Neustart. Schreibt nichts in den Akku, ändert keine Einstellungen, löscht seine Messungen wieder.
- **Behoben (SuperMini): Messungen wurden nie gespeichert.** FAT lässt sich auf der 192-KB-Partition nicht anlegen (mit 4-KB-Sektoren
  zu wenige für `f_mkfs`), der Speicher meldete „keins“. Jetzt LittleFS auf derselben Partition (`ffat`, die Partitionstabelle bleibt).
- **Behoben: Der Verlauf hielt nur eine Messung.** Er hält 256 KB frei – mehr als die ganze SuperMini-Partition, also löschte jede neue
  Messung alle alten. SuperMini: 24 KB Reserve, Protokoll auf 10 Dateien (250 Zeilen) begrenzt → ca. 15–25 Messungen (je nach Akku 1 oder 2 Blöcke à 4 KB). Das Protokoll füllt
  seine letzte Datei auf, statt für jede Warnung eine neue anzulegen (auf LittleFS belegt jede Datei 4 KB), und läuft bei vollem
  Speicher nicht mehr im RAM über.
- **Behoben: einzelne `READ`/`NOTE` vom PC liefen meist in `ERR TIMEOUT`.** Der Akku beendet seine Sitzung nach einer kurzen Pause; ein
  Befehl, der einen USB-Rundweg später kommt, bekam keine Antwort. Die Brücke weckt den Akku dann selbst neu (und versucht es einmal
  mehr). `m18_bridge.py` und Konsolenbefehle funktionieren damit wieder.
- **Behoben: USB-Antworten kamen verspätet, abgeschnitten oder erst mit dem nächsten Befehl** (native USB, Core 2.0.17). Längere
  Antworten verloren mit dem 256-Byte-Puffer Bytes in der Mitte (jetzt 16 KB). Der USB-Treiber parkte nach einer kurzen Lücke in seiner
  Verbindungserkennung Antworten, bis der PC wieder etwas sendete, und hätte bei vollem Puffer endlos gewartet. Eigene Ausgabe: schreibt
  nur, was passt, stößt das Senden nach jeder Ausgabe an, Sicherheitsnetz alle 50 ms (`usb_kicks`, `usb_dropped` in `INFO`).
- **Bluetooth:** Die Brücke bleibt während einer Verbindung sichtbar, eine neue Verbindung trennt die ältere. Windows hält eine
  Verbindung auch nach dem Schließen des Programms offen – bisher fand das Handy die Brücke dann nicht mehr. Eine Verbindung ohne
  Befehle verhindert den Tiefschlaf nicht mehr (die App fragt alle 3 s ab und hält die Brücke so wach).
- **Bluetooth:** Akku-Befehle während eines Auslesens bekommen sofort `ERR BUSY`, statt die Hauptschleife bis zu 25 s warten zu lassen
  (Fortschritt, Webserver und USB standen so lange).
- **Fortschritt** beginnt bei 0 % statt kurz beim Endstand des letzten Auslesens.
- **`LOG` nach einem Neustart** zeigt auch die letzten 50 Zeilen davor, also warum neu gestartet wurde.

## 1.16 – OLED für zweifarbige Displays (gelb/blau)
- Viele 0,96″-Displays sind zweifarbig: Zeilen 0–15 gelb, darunter blau, dazwischen ein kleiner Spalt. In 1.15 lagen die große Punktzahl,
  der Countdown-Ring und das Fehlersymbol quer über der Farbgrenze (Zahl halb gelb, halb blau). Jetzt steht oben im gelben Band nur die
  Kopfzeile, alles andere im blauen Teil; nichts reicht über die Grenze (Simulator-Test für alle Bildschirme).
- **Ergebnis:** Punkte gelb oben links („36/100“, neue Ziffernschrift genau 16 Pixel hoch), daneben das Schild GUT / MITTEL / SCHWACH /
  KRITISCH. Im blauen Teil Akkutyp und Temperatur, Spannung und Vollzyklen, unten die zehn Punkte.
- **Countdown und „WLAN löschen?“:** Titel gelb, Ring mit Sekundenzahl im blauen Teil, daneben „Abbrechen: BOOT drücken“.
- **Kein Akku / Lesefehler:** Symbol und Titel gelb, Hinweis bzw. Fehlermeldung darunter auf bis zu vier Zeilen.
- Überschriften sitzen mittig im gelben Band; das Schild ist 16 statt 17 Pixel hoch (die unterste Zeile war blau).
- **Ohne Akku eingeschaltet** (nur USB, z. B. auf dem Tisch): Findet das automatische Auslesen nach dem Countdown keinen Akku, bleibt das
  Display bei „Bereit – Auf Akku stecken“ statt „Kein Akku erkannt“, die LED leuchtet nicht rot, und `/api/last` behält die letzte Messung
  (die App meldet keinen Fehler). Im Ereignislog steht „Automatisches Auslesen: kein Akku aufgesteckt“. Beim Auslesen per Knopf, App oder PC
  bleibt die Meldung „Kein Akku“.

## 1.15 – Aufstecken, Countdown, Ergebnis: neue OLED-Anzeige und automatisches Auslesen
- **Automatisch auslesen beim Aufstecken:** Die Brücke wird aus dem Akku versorgt, Aufstecken schaltet sie ein. Nach dem Einschalten
  (und nach dem Aufwecken mit BOOT) zählt sie 4 Sekunden herunter und liest den Akku dann von selbst aus. BOOT bricht ab, ein PC-Befehl
  über USB hat Vorrang. Abschaltbar unter **Gerät → Automatisch auslesen** (`/api/power` `autoscan=0|1`). LED im Countdown: weiß pulsierend.
- **App:** Ist sie per Bluetooth oder WLAN verbunden (oder verbindet sie sich danach neu), folgt sie Countdown und Lesen und zeigt das Ergebnis
  sofort als neue Messung – Hochladen (angemeldet) und „Name & Gruppe“ wie beim Auslesen per Knopf. Neu: `scan_id` in `/api/last`,
  `/api/status` und `INFO`, dazu `auto_ms` (Restzeit) und `"auto":true` bei automatischen Messungen. „Nächsten Akku scannen“ wartet auf die
  Brücke und übernimmt deren automatische Messung, statt eine zweite zu starten. Der Demo-Modus zeigt den neuen Ablauf.
- **OLED neu gestaltet:** Schriften aus Barlow Semi Condensed (SIL Open Font License) statt der 5×7-Pixelschrift für Zahlen und Überschriften.
  - Countdown: Ring mit großer Sekundenzahl, der Ring verschwindet in jeder Sekunde einmal rundherum.
  - Lesen: großer Prozentwert, abgerundeter Balken mit laufenden Streifen.
  - Ergebnis: **Zustand in Punkten** (0–100) groß, Schild GUT / MITTEL / SCHWACH / KRITISCH, Akkutyp, Spannung, Temperatur, Vollzyklen,
    unten zehn Punkte als Skala.
  - Kein Akku / Fehler mit Symbol, „Bereit“ mit Akku-Symbol, Symbole für WLAN, Bluetooth und Entsperrt.
  - Animationen mit ~16 Bildern pro Sekunde, sonst 5; nur geänderte Zeilen werden gesendet.
- `./sim_bridge oled <ordner>` schreibt alle Bildschirme als PBM-Bilder; `tools/gen_oled_fonts.py` erzeugt die Schriften.
- **Kleiner:** Die Weboberfläche liegt gzip-komprimiert im Flash (107 → 35 KB, `web_ui_gz.h` von `tools/gen_app.py`), der
  SuperMini lässt das LittleFS-Fallback weg (feste FAT-Partition). SuperMini-App 1,83 → 1,73 MB (238 KB Luft im 1,875-MB-Bereich).
- **Firmware-Update prüft das Board:** Ein Image für das andere Board (DevKitC ↔ SuperMini) oder ohne Board-Kennung wird abgelehnt,
  statt mit falschen Pins zu starten (`m18_ota.h`, Simulator-Test). Lief beim Start des Uploads ein Auslesen, wurde das Update bisher still
  übersprungen und trotzdem „installiert“ gemeldet und neu gestartet – jetzt kommt eine Fehlermeldung. Startet ein Update während des
  Countdowns, entfällt das automatische Auslesen.
- **Behoben:** LED und Display bewerteten jeden Akku als „schwach“, der irgendwann einmal tiefentladen geladen wurde (das Wort stand auch im
  Verschleißposten „N× tiefentladen geladen“) – jetzt nur bei einer Zelle, die gerade unter 2,5 V liegt.
- **Behoben:** Ein Akku ohne Bewertung (zu wenig Daten, Zustand „unknown“) erschien als GUT/grün – jetzt UNBEKANNT, LED weiß.
- Automatisches Auslesen auch nach der RESET-Taste und nach einem Unterspannungs-Reset direkt beim Aufstecken (wackelnde Kontakte, höchstens
  zweimal); Auslesen zählt als Benutzung (Display bleibt hell, Tiefschlaf-Zeit beginnt neu); Log-Eintrag, wenn es übersprungen wird.
- App: Wird der Countdown abgebrochen, zeigt sie „Auslesen abgebrochen“ statt der vorigen Messung als neue; tippt man während eines
  laufenden (automatischen) Auslesens auf „Akku auslesen“, hängt sie sich daran statt „Gerät ist beschäftigt“ zu melden.
- Der Farbtest der RGB-LED beim Einschalten (1.14) entfällt – der Countdown pulsiert weiß (alle drei Farben) und Start geht 0,75 s schneller.

## 1.14 – ESP32-S3 SuperMini mit OLED-Anzeige
- **Neue Board-Variante `BOARD_SUPERMINI`** für die eigene Platine mit ESP32-S3 SuperMini (4 MB Flash, 2 MB PSRAM):
  TX GPIO7, RX GPIO6, WS2812 an GPIO48 und eine 5-mm-RGB-LED (rot GPIO13, grün GPIO11, blau GPIO12), CHG_EN GPIO5 bleibt Low.
  Im Web-Flasher gibt es dafür einen eigenen Knopf „ESP32-S3 SuperMini“ (`manifest-supermini.json`, `m18-bruecke-supermini*.bin`).
- **OLED-Anzeige (optional):** 0,96″-SSD1306 an SDA GPIO8 / SCL GPIO9. Zeigt WLAN-Zustand, IP bzw. Setup-WLAN,
  das letzte Ausleseergebnis (Modell, Spannung, Zustand, Temperatur), Fortschritt beim Auslesen und Update. Ohne Display läuft alles wie bisher;
  im Tiefschlaf ist es aus. Eigener Treiber ohne Bibliothek (`m18_oled.h`), im Simulator testbar (`./sim_bridge oled`).
- **RGB-LED:** 4× heller angesteuert als die WS2812 (bei Helligkeit 40 war „verbunden“-Grün kaum zu sehen) und beim Einschalten ein kurzer
  Farbtest rot → grün → blau.
- **Neue Partitionstabelle für 4 MB** (`partitions/supermini-4mb.csv`): 2 × 1,875 MB App, 192 KB Messungsspeicher. Gebaut mit Core 2.0.17,
  weil die App mit Core 3.x nicht in den Bereich passt. **Wer schon eine ältere SuperMini-Testversion hat, muss einmal komplett mit „Gerät löschen“
  neu flashen** – ein Update über die Weboberfläche geht wegen der neuen Aufteilung nicht.
- DevKitC: unverändert (nur die INFO-Antwort meldet zusätzlich `"display"`).

## 1.13 – Flotte mit Gruppen, mehrere Akkus hintereinander
- **Tab „Flotte“** (vorher „Cloud“): alle Akkus in farbigen Ordnern, z. B. „Firmenbus 1“, „Büro“, „Lager“.
  Gruppen mit Name und Farbe anlegen, umbenennen, löschen (die Akkus darin bleiben erhalten); Akkus am Griff ⠿ per Drag & Drop
  verschieben – mit Maus und Finger. Ordner lassen sich auf- und zuklappen, Suche über Name, Seriennummer und Standort.
- In der Liste steht der **Name** des Akkus mit einem Symbol für Kapazität und Typ (5Ah XC, 8Ah HO, 12Ah HO, 6Ah FORGE …) statt der Seriennummer.
- **Nachträglich ändern:** Name, Gruppe, Standort und Notiz jedes Akkus; Standort und Kommentar jeder einzelnen Messung.
- **Mehrere Akkus hintereinander:** Nach dem Auslesen heißt der Knopf „Nächsten Akku scannen“. Das Modul startet beim Umstecken neu –
  die App verbindet sich per Bluetooth von selbst wieder (ohne Geräteauswahl) und liest sofort aus, sobald es wieder da ist.
  Gleicher Akku wie eben? Dann kommt ein Hinweis. Direkt nach dem Auslesen lassen sich Name und Gruppe vergeben.
- Hochladen in die Cloud läuft immer nur einmal gleichzeitig (zwei parallele Läufe konnten eine Messung aus der Warteschlange verlieren).
- Supabase: Tabelle `battery_groups`, Spalte `batteries.group_id` (Migration `20261113090000_fleet_groups.sql`).
- **Symbole:** Akkus als Akku-Pack je nach Bauform – kompakt (CP), XC, HO (höher) und FORGE (orange) – mit Kapazität (2Ah … 12Ah).
  Gruppen als farbige Kacheln mit Symbol: Bus/Transporter, Auto, LKW, Anhänger, Büro, Werkstatt, Lager, Baustelle, Zuhause,
  Werkzeugkoffer, Ladestation, Mitarbeiter, Defekt/Prüfen, Ordner. Das Symbol wird beim Tippen des Namens vorgeschlagen
  („Bus 2“ → Transporter, „Büro“ → Büro). Jede Gruppe zeigt, wie viele Akkus kritisch, schwach oder zu beobachten sind.
  (Migration `20261114090000_group_icons.sql`)
- **Konto rechts oben** wie auf anderen Webseiten: abgemeldet ein Knopf „Anmelden“, angemeldet ein runder Knopf mit Anfangsbuchstabe und Firmenname
  (am Handy nur der Buchstabe), dahinter ein Menü mit E-Mail, Firma, Upload-Stand, „Jetzt hochladen“, „Abmelden“ und „Konto löschen“.
  Die Konto-Karte unten in der Flotte entfällt; noch nicht hochgeladene Messungen zeigt ein kleines ↑-Zeichen am Knopf.
- **Gruppen bearbeiten** durch Antippen von Symbol oder Name: Name, Symbol und Farbe ändern oder die Gruppe löschen (öffnet als Fenster).
  Der Rest des Gruppenkopfs klappt die Gruppe auf und zu.
- **Neues Farbschema Schwarz / Rot / Weiß mit etwas Orange** für App, Startseite, Kaufseite, Flasher und Admin:
  schwarze Kopfleiste mit roter Linie, Tabs in Großbuchstaben, rote Markierung an den Kartentiteln, rote Hauptknöpfe, Orange für Hinweise.
  Akku-Symbole: CP grau, XC rot, HO orange, FORGE schwarz mit Orange. Gruppenfarben: Rot, Dunkelrot, Orange, Gelb, Weiß, Hellgrau,
  Graphit, Schwarz (Symbol automatisch schwarz oder weiß, je nach Hintergrund). Hell-Modus passend dazu.
- Kopfzeile der App mit dem Akkuscan-Logo und „Akkuscan“ statt des roten „M18“-Kästchens – damit die App nicht wie eine offizielle Herstellerseite wirkt.
- Neue Bilder der App auf Start- und Kaufseite; Texte sprechen von der „Flotte“ statt „Meine Akkus“.
- **Unbekannte Akku-Typen:** Die Firmware meldet sie als „Unbekannt (Typ 498)“ statt nur „Unbekannt“. Im Akku-Fenster der Flotte lässt sich
  der Typ dann von Hand festlegen (vom Etikett abgelesen); ein späterer Upload überschreibt einen bekannten Typ nicht mehr mit „Unbekannt“.
  Bestehende Einträge in der Datenbank bereinigt (Migration `20261115090000_battery_type_cleanup.sql`).
- Die Werks-Notiz „Undefined“ im Akku gilt nicht mehr als Notiz – sie wird weder angezeigt noch als Name vorgeschlagen.
- **Demo-Modus** unter **akkuscan.app/app/?demo** (`webble/demo.js`): ein simuliertes Modul „Akkuscan-Demo“ mit acht Beispiel-Akkus
  (CP, XC, HO, Forge – von neu bis kritisch) und eine Beispiel-Flotte mit Gruppen. Verbinden, „Nächsten Akku scannen“, alle Werte, Verlauf,
  Flotte, Gruppen und Drag & Drop funktionieren wie echt – ohne Modul, ohne Konto. Es wird nichts an die Cloud geschickt, und ein echtes
  Login im selben Browser bleibt unberührt (eigener Speicherbereich „demo.*“). Oranger Balken „DEMO … Demo beenden“.
  „Demo ansehen“ auf der Startseite, „Demo ausprobieren“ auf der Kaufseite und im Verbinden-Kasten der App.
- Konto-Menü: „Admin-Bereich“ für Admins (Link auf akkuscan.app/admin/).
- **Akku-Fenster in der Flotte neu aufgebaut:** oben die **Übersicht** (Zustand mit Ring, letzte Messung, Veränderung seit der ersten Messung,
  Vollzyklen, Zell-Spreizung, Anzahl Messungen) und eine klare Aussage zum Trend – z. B. „Hat in 3 Monaten 11 Punkte verloren (≈ 42 pro Jahr).
  Bei diesem Tempo in ca. 2 Monaten im Bereich ‚Schwach‘“ oder „Stabil“. Darunter das Diagramm **Zustand im Verlauf** mit den Bereichen
  Gut / Beobachten / Schwach / Kritisch (Punkt antippen zeigt Wert und Datum), darunter die **Messungen** als kompakte Liste.
  Name, Gruppe, Typ, Standort und Notiz stecken hinter dem Knopf **⋯** oben rechts („Name & Details bearbeiten“, „Letzte Messung im Detail“).
- Demo: Beispiel-Akkus mit realistischem Verlauf (abgenutzte Akkus verlieren sichtbar Punkte, neue kaum).
- **akkuscan.app zeigt immer die Startseite**, auch angemeldet (bisher ging es angemeldet sofort in die App). Angemeldet steht oben rechts
  „Meine Flotte“. Links aus Bestätigungs- und Passwort-Mails führen weiterhin direkt in die App. In der App führen Logo und Name zurück zur Startseite.

## Eigene Domain: akkuscan.app
- **https://akkuscan.app/** ist die Produktseite (Funktionen, So geht's, Für Betriebe, FAQ). Angemeldete Nutzer kommen von dort direkt ins Portal.
- Das Portal (App mit Bluetooth, Konto, Meine Akkus) liegt unter **/app/**, der Firmware-Flasher unter **/flasher/**, dazu **/impressum/** und **/datenschutz/** (Angaben werden noch ergänzt).
- „Anmelden“ und „Konto anlegen“ auf der Produktseite öffnen in der App direkt das passende Formular. Bestätigungs- und Passwort-Mails führen in die App.
- Produktseite überarbeitet: scharfe, unverzerrte Bilder der echten App (Handy: Auslesen und „Meine Akkus“, PC: Portal im Browserfenster).
  FAQ in einfacher Sprache für Kunden ohne IT-Kenntnisse.
- Neue Seite **/modul/** „Modul kaufen“: Preis (50 €), Lieferumfang, was das Modul kann, drei Schritte, Fragen zum Kauf und Kauf-Knöpfe zu eBay.
  Auf der Startseite steht der Kauf jetzt oben (Knopf in der Hauptüberschrift, Hinweis direkt darunter).
  eBay-Link und Preis stehen an einer Stelle: `webland/shop.js`.
- **Hosting bei Cloudflare Pages** (Projekt `akkuscan`) statt GitHub Pages – GitHub Pages erlaubt keine Seiten, die vor allem dem Verkauf dienen.
  Der Workflow veröffentlicht mit `wrangler pages deploy` (Secrets `CLOUDFLARE_API_TOKEN`, `CLOUDFLARE_ACCOUNT_ID`); die Domain zeigt per CNAME auf `akkuscan.pages.dev`.
- App: Kann der Browser kein Bluetooth, erklärt eine deutliche Meldung Schritt für Schritt, was zu tun ist – am iPhone mit Knopf direkt zu „Bluefy“ im App Store
  und „Adresse kopieren“, auf Android mit „In Chrome öffnen“, am PC/Mac mit dem Hinweis auf Chrome oder Edge. Ist Bluetooth ausgeschaltet, sagt die App das.
- **Passwort zurücksetzen** repariert: Der Link aus der Mail öffnet jetzt das Fenster „Neues Passwort festlegen“ (zweimal eingeben, mindestens 8 Zeichen)
  statt gleich angemeldet die Kontoseite zu zeigen. Abgelaufene oder schon benutzte Links führen mit einer klaren Meldung zu „Passwort vergessen“.
  Nach dem Bestätigen der Registrierung erscheint „E-Mail-Adresse bestätigt – willkommen!“.
- Der Kasten „Mit der Brücke verbinden“ erscheint im Tab Cloud nicht mehr (Konto und „Meine Akkus“ gehen ohne Modul), außer man tippt dort auf „Verbinden“.
- **Admin-Seite** unter akkuscan.app/admin/: Kennzahlen und Tagesverläufe (Besuche, Messungen, neue Konten, Seitenaufrufe), Akku-Zustand, Modelle, Firmware,
  meistbesuchte Seiten, Herkunft, Geräte und Browser; Tabellen für Konten, Messungen (mit allen Werten und Rohdaten), Akkus, Module und Besuche,
  jeweils durchsuchbar, sortierbar und als CSV; Konto löschen und Modul sperren. Zugang nur für Konten in `public.admins`.
- **Anonyme Besuchsstatistik** (`webland/track.js`) ohne Cookies, IP-Adresse oder Besucher-ID; Datenschutzerklärung ergänzt (und Cloudflare statt GitHub als Hosting).

## 1.12 – Eine App, Cloud als Rückgrat
- **Eine App für WLAN und Bluetooth:** Die Akku-App auf GitHub Pages ist jetzt die Weboberfläche der Brücke selbst, mit einem Bluetooth-Adapter (`webble/ble-shim.js`).
  Über Bluetooth geht damit alles wie im WLAN: Auslesen, Verlauf, WLAN einrichten, LED, Energiesparen, Passwort, Protokoll, Cloud.
  Die Firmware beantwortet alle `/api/...`-Funktionen über HTTP und über den Befehl `API …` mit derselben Umsetzung.
- **Cloud (Supabase):** Konto mit E-Mail und Passwort, eigene Firma, „Meine Akkus“ mit Verlauf und jeder Messung komplett (alle 185 Werte).
  Messungen werden nach dem Auslesen hochgeladen. Ohne Internet warten sie und werden nachgeholt. Konto löschen ist möglich.
- **Brücke lädt selbst hoch:** Nach dem Verknüpfen in der App überträgt die Brücke ihre gespeicherten Messungen per HTTPS, sobald sie im WLAN Internet hat.
  Der Messungsspeicher kennt dafür „in der Cloud“ neben „am PC übernommen“. Doppelte Uploads speichert die Datenbank nur einmal.
- Datenbank: Schema, Zugriffsregeln und Upload-Funktionen in `supabase/migrations/`, getestet mit Testkonten gegen das echte Projekt.

## 1.11 – Bluetooth und Handy-App
- **Bluetooth LE** in der Firmware (Nordic-UART-Dienst) mit denselben Textbefehlen wie USB und WLAN, dazu `AUTH`, `META` und `SCAN` mit Fortschritt.
  WLAN-Hotspot und Weboberfläche bleiben, Verbindungen und Auslesen per Bluetooth stehen im Protokoll.
- **Akku-App im Browser** (`webble/`, auf GitHub Pages unter `/app/`): Android in Chrome, iPhone in der kostenlosen App „Bluefy“.
  Auslesen mit Standort und Kommentar, alle Werte, Verlauf und Protokoll der Brücke, Passwortabfrage. Kein App Store und kein Entwicklerkonto nötig.
- Die Anzeige (Stil und Ergebnisdarstellung) ist ein gemeinsamer Block der Weboberfläche. Die App wird daraus erzeugt (`tools/gen_app.py`), dadurch sehen beide gleich aus.
- Web-Flasher-Seite verweist auf die App.

## 1.10 – Protokolle für Akku und System
- **Brücke:** Ereignisprotokoll im Flash. Es enthält Start mit Neustartgrund, Einstellungen, WLAN-Ereignisse, Befehle vom PC und von der Webseite (mit Absender),
  falsche Passwörter, Updates, Neustarts, Tiefschlaf und alle 30 min eine Statuszeile. Es übersteht Neustarts.
  Zeilen, die vor einem Absturz, Watchdog oder Brownout noch nicht im Flash waren, kommen aus dem RTC-Speicher zurück.
  Anzeige und Download unter Gerät → Protokoll, `LOG [n]`, `/api/log`, `/api/log.txt`.
- **Akku-Ablauf:** Jedes Auslesen protokolliert Weckversuche (mit der Antwort des Akkus), abgelehnte und fehlende Register,
  Wiederholungen und das Ergebnis. Steht im Protokoll, im Ergebnis (`trace`) und auf der Webseite („Ablauf beim Auslesen“).
- **PC-Software:** Protokolldatei `m18_protokoll.log` neben der Datenbank (rotierend). Der Akku-Ablauf der Brücke wird übernommen,
  Fehler stehen mit vollständiger Meldung drin. Neu: PC-Protokoll herunterladen, Brücken-Protokoll anzeigen, Diagnose-Datei.

## 1.9 – Auslesen vom PC über die Brücke robust und schnell
- Die PC-Software liest über die ESP32-Brücke jetzt mit **einem** Befehl (`SCAN NOSTORE`) statt mit rund 220 einzelnen Registerabfragen.
  Damit gelten auch beim Auslesen vom PC alle Härtungen der Brücke: mehrere Weckversuche, automatischer zweiter Durchlauf, Wiederholungen pro Block, nicht unterstützte Register (ältere 5-Ah-Akkus) werden übersprungen.
  Bisher wurde der Akku vom PC aus nur einmal geweckt; verpasste er das, lief jede einzelne Abfrage in eine Zeitüberschreitung.
- Das Ergebnis wird mit demselben Code dekodiert wie ein Auslesen über einen USB-Adapter. Die Messung landet nicht zusätzlich im Speicher der Brücke (`NOSTORE`), gespeichert wird wie gewohnt in der PC-Datenbank.
- `RESET` der Brücke versucht das Wecken bis zu dreimal.
- Ältere Firmware ohne Rohdaten im Ergebnis: Die PC-Software liest wie bisher Register für Register.

## 1.8 – Alle Werte auch auf dem Handy
- Die Weboberfläche der Brücke zeigt nach dem Auslesen **alle 185 Werte**, die der Akku liefert (dieselben Register wie die PC-Software): Grunddaten, aktuelle Messwerte, Zähler, Entladezeit nach Strom (10-A- und 5-A-Stufen), Ladungen nach Spannung und Temperatur, Ladedauer-Histogramme, unbekannte Register. Histogramme als Balken, deutsche Bezeichnungen, Registeradresse dazu.
- Werte, die ein Akku nicht liefert, stehen als „nicht verfügbar“.
- Export direkt vom Handy: „Alle Werte als CSV“ (Excel, mit Rohwerten) und „Rohdaten (JSON)“; auch für gespeicherte Messungen im Tab „Verlauf“.
- Die Tabelle wird aus `m18.py` erzeugt (`esp32-bridge/tools/gen_regs.py`); die Tests prüfen, dass sie aktuell ist.

## 1.7 – Ältere Akkus (5 Ah XC) direkt auf der Brücke
- Ältere Akkus kennen die 13 Forge-Registerblöcke (0x4000–0x401F, 0x6000–0x600C) nicht und lehnen sie ab bzw. antworten nicht. Die Brücke hat das bisher nach drei Blöcken als „Verbindung zum Akku abgebrochen“ gewertet. Jetzt gilt: Antwortet der Akku noch auf den Sync, ist der Block nur „nicht unterstützt“ und das Auslesen läuft weiter (wie bei m18.py, das „------“ zeigt).
- Nicht unterstützte Blöcke werden im zweiten Durchlauf nicht noch einmal mit Wiederholungen abgefragt; das spart Zeit. Neu im Ergebnis: `blocks_unsupported`.
- Liefert ein Akku keine Zellspannungen, erscheint ein Hinweis statt „Zellspannungen unplausibel“.
- PC: Zeitlimit für `SCAN` über die Brücke auf 90 s erhöht.
- Schlägt das Auslesen fehl, versucht es die Brücke nach 1,5 s Pause (J2 low) automatisch ein zweites Mal. Der Grund des ersten Fehlversuchs steht im Ergebnis (`attempts`, `first_error`) und auf der Webseite.

## 1.6 – Stabilität auf echter Hardware
- Watchdog-Neustart behoben: Ein Handy, das mitten in einer Anfrage hängen blieb, konnte den Webserver länger als die 5 s des Watchdogs blockieren. Der Watchdog der Hauptschleife steht jetzt auf 30 s.
- Unterspannung beim WLAN-Start: Die Brücke zählt Brownout-Neustarts, fährt danach das WLAN mit reduzierter Sendeleistung hoch und zeigt eine Warnung unter Gerät → „Stromversorgung“. Normale Sendeleistung jetzt 15 dBm (geringere Stromspitzen).
- Web-Flasher: Das Image ist nur noch ~1,3 MB statt 16 MB groß (leere Bytes am Ende abgeschnitten). Das Flashen dauert Sekunden statt Minuten und hängt nicht mehr lange bei 98 %.
- Statusmeldungen („Setup-WLAN …“, „M18BRIDGE READY …“) erscheinen auf beiden USB-Buchsen.

## 1.5 – Sicherung, LED-Ergebnis, Web-Flasher, Docker
- Aufsteckgehäuse: Sicherung T 500 mA im B+-Pfad (Stückliste, Verdrahtungsplan, Anleitung).
- LED zeigt nach dem Auslesen das Ergebnis 30 s lang (grün/gelb/rot), auch bei Messungen vom PC (`SHOW`).
- Firmware im Browser installieren (ESP Web Tools auf GitHub Pages); Firmware-Dateien hängen an jedem Release.
- Docker-Image (amd64/arm64, ghcr.io) und `docker-compose.yml` für den NAS.
- Automatischer Abgleich: Die Akku-Verwaltung übernimmt neue Messungen der Brücken selbstständig. Diese Abfragen halten die Brücke nicht wach.

## 1.4 – Aufsteckgehäuse und Energiesparen
- 3D-druckbares Aufsteckgehäuse (Bambu-3MF, STL, Fusion 360) mit Stückliste und Zusammenbau in `hardware/aufsteckgehaeuse/`.
- Versorgung aus dem Akku über einen Step-down-Wandler (HW-411/LM2596); der Verdrahtungsplan ist entsprechend ergänzt.
- Energiesparmodus der Brücke: Tiefschlaf nach einstellbarer Ruhezeit. J2 wird dabei per Pin-Hold auf Low gehalten, die BOOT-Taste weckt.

## 1.3 – Offline-Messungen und Passwort
- ESP32-Brücke speichert jede Messung im Flash: Zeit, Standort/Kunde, Kommentar und alle Rohregister.
- Neuer Tab „Verlauf“ auf der Brücke: Liste, Ansicht, Löschen, JSON-Export.
- PC-Software übernimmt die Messungen in die Datenbank. Doppelte werden erkannt und übersprungen, die Zeit stammt von NTP, Handy, PC oder der Laufzeit der Brücke.
- Import einer JSON-Exportdatei der Brücke in den Einstellungen.
- Optionaler Passwortschutz (Weboberfläche und PC-Zugriff). BOOT 5 s setzt ihn zurück.

## 1.2 – Status-LED und Härtung
- Onboard-RGB-LED: Pin und Helligkeit sind in der Weboberfläche einstellbar, mit Test-Knopf.
- Lesen mit Wiederholungen, Resync und schnellem Abbruch bei gezogenem Akku; Plausibilitätsprüfung.
- Auslesen im Hintergrund-Task, Mutex für die Akku-Leitung, Watchdog, Heap-Wächter.
- Einstellungen nur noch über das Einrichtungs-WLAN, USB oder nach einem BOOT-Tastendruck änderbar.
- Firmware-Update im Browser.
- J2-Ruhezustand über TX-Invertierung. USB ist sofort nach dem Start bereit.

## 1.1 – ESP32-S3-Brücke
- WLAN-Einrichtung mit Captive Portal, automatische Suche (UDP und mDNS).
- Direktes Auslesen auf der Brücke mit eigener Weboberfläche.
- Die GUI erkennt ESP32-S3 am USB und findet Brücken im WLAN.

## 1.0 – Akku-Verwaltung
- Webbasierte Akku-Verwaltung mit SQLite-Datenbank, Flottenübersicht und Alterungsdiagrammen.
- Warnungen, Standort und Kommentar je Akku.
- QR-Etiketten (P-touch/Brother QL), Berichte, CSV-Export, Demo-Modus.
