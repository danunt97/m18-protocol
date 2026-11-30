// Web interface of the M18 bridge (served from flash, no external resources).
// Tabs: Akku (direct read-out), WLAN (setup in the customer's network), Gerät (status, console).
#pragma once

static const char WEB_UI[] PROGMEM = R"HTML(<!doctype html>
<html lang="de"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Akkuscan</title>
<style>
:root{--bg:#0c0d0f;--panel:#16171a;--panel2:#101113;--raise:#222429;--line:#2c2e33;--text:#f5f5f5;--muted:#a2a6ad;--faint:#6d7279;
--accent:#e1251b;--accent-hi:#ff3a2e;--orange:#ff7a00;--good:#3ccf7a;--watch:#ffb000;--weak:#ff7a00;--crit:#ff3b3b;--info:#d9dbde;
--infobg:rgba(255,255,255,.06);--infoline:rgba(255,255,255,.2);color-scheme:dark}
@media (prefers-color-scheme:light){:root{--bg:#f2f2f3;--panel:#fff;--panel2:#f7f7f8;--raise:#ebebed;--line:#dadbde;--text:#111214;--muted:#585c63;--faint:#8b9097;
--accent:#d71a14;--accent-hi:#f02a1f;--orange:#e06800;--good:#0f8a4a;--watch:#a86f00;--weak:#c2510c;--crit:#c8102e;--info:#33363b;
--infobg:rgba(0,0,0,.04);--infoline:rgba(0,0,0,.16);color-scheme:light}}
*{box-sizing:border-box;margin:0;padding:0}[hidden]{display:none!important}
body{background:var(--bg);color:var(--text);font:14px/1.45 system-ui,"Segoe UI",sans-serif}
header{display:flex;align-items:center;gap:10px;padding:11px 16px;background:#000;color:#fff;border-bottom:3px solid var(--accent);flex-wrap:wrap}
.logo{width:32px;height:32px;flex:none}
header h1{font-size:17px;font-weight:800;letter-spacing:-.2px}header small{display:block;color:#9da1a8;font-size:11.5px;font-weight:400;letter-spacing:0}
header .btn{background:#1b1c1f;border-color:#34363b;color:#fff}header .btn.primary{background:var(--accent);border-color:var(--accent)}
.pill{margin-left:auto;font-size:12px;border-radius:20px;padding:3px 10px;background:var(--raise);color:var(--muted)}
.pill.ok{background:rgba(60,207,122,.14);color:var(--good)}.pill.ap{background:rgba(255,122,0,.15);color:var(--orange)}
header .pill{background:#1b1c1f;color:#c9ccd0}
nav{display:flex;gap:4px;padding:10px 16px 0;max-width:820px;margin:0 auto}
nav button{flex:1;background:transparent;border:0;border-bottom:3px solid transparent;color:var(--muted);padding:10px 6px 9px;font:inherit;font-weight:700;
  font-size:12.5px;text-transform:uppercase;letter-spacing:.7px;cursor:pointer}
nav button.on{color:var(--text);border-bottom-color:var(--accent)}nav button:hover{color:var(--text)}
main{max-width:820px;margin:0 auto;padding:14px 16px 40px}
.card{background:var(--panel);border:1px solid var(--line);border-radius:12px;padding:16px;margin-bottom:14px}
.card h2{font-size:12px;text-transform:uppercase;letter-spacing:1px;color:var(--text);font-weight:800;margin-bottom:10px;display:flex;align-items:center;gap:8px}
.card h2::before{content:"";flex:none;width:4px;height:14px;border-radius:1px;background:var(--accent)}
.btn{display:inline-flex;align-items:center;gap:8px;justify-content:center;background:var(--raise);border:1px solid var(--line);color:var(--text);
border-radius:8px;padding:9px 14px;font:inherit;cursor:pointer;text-decoration:none}
.btn.primary{background:var(--accent);border-color:var(--accent);color:#fff;font-weight:700;letter-spacing:.2px}.btn.primary:hover{background:var(--accent-hi);border-color:var(--accent-hi)}
.btn:hover{border-color:var(--faint)}.btn.big{padding:13px 22px;font-size:15px;width:100%}
.btn:disabled{opacity:.5}
input,select,textarea{width:100%;background:var(--panel2);border:1px solid var(--line);color:var(--text);border-radius:7px;padding:9px 10px;font:inherit}
label{display:block;color:var(--muted);font-size:12.5px;margin:10px 0 4px}
.hint{color:var(--muted);font-size:12.5px;margin-top:8px}.mono{font-family:ui-monospace,Consolas,monospace;font-size:12.5px}
.spin{width:16px;height:16px;border:2px solid rgba(255,255,255,.35);border-top-color:#fff;border-radius:50%;animation:s .8s linear infinite}@keyframes s{to{transform:rotate(360deg)}}
.hero{display:flex;gap:16px;align-items:center;flex-wrap:wrap}
.gauge{width:120px;height:120px;flex:none}.gauge .bg{stroke:var(--raise)}
.title b{font-size:18px;display:block}.title span{color:var(--muted)}
.badge{display:inline-block;border-radius:20px;padding:2px 9px;font-size:12px;font-weight:600;margin-top:4px}
.good{color:var(--good)}.watch{color:var(--watch)}.weak{color:var(--weak)}.crit{color:var(--crit)}.unknown{color:var(--muted)}
.badge.good{background:rgba(60,207,122,.13)}.badge.watch{background:rgba(255,176,0,.14)}.badge.weak{background:rgba(255,122,0,.15)}.badge.unknown{background:var(--raise)}
.stats{display:grid;grid-template-columns:repeat(auto-fit,minmax(120px,1fr));gap:8px;margin-top:14px}
.stat{background:var(--panel2);border:1px solid var(--line);border-radius:8px;padding:9px 11px}
.stat .k{color:var(--muted);font-size:12px}.stat .v{font-size:19px;font-weight:600;font-variant-numeric:tabular-nums}.stat .v small{font-size:12px;color:var(--muted);font-weight:400}
.cell{display:grid;grid-template-columns:54px 1fr 70px;gap:10px;align-items:center;margin:7px 0}
.track{display:block;height:12px;background:var(--raise);border-radius:6px;overflow:hidden}.fill{display:block;height:100%;background:linear-gradient(90deg,#1f7a3f,var(--good));border-radius:6px}
.cell .cv{text-align:right;font-variant-numeric:tabular-nums}.cell .lab{color:var(--muted)}
.row{display:flex;justify-content:space-between;gap:10px;padding:6px 0;border-bottom:1px solid var(--line)}.row:last-child{border:0}.row span:first-child{color:var(--muted)}
.part .p{color:var(--weak);font-weight:600}.part small{display:block;color:var(--faint)}
.nets{display:flex;flex-direction:column;gap:6px;margin-top:10px}
.net{display:flex;justify-content:space-between;align-items:center;background:var(--panel2);border:1px solid var(--line);border-radius:8px;padding:9px 11px;cursor:pointer}
.net:hover{border-color:var(--faint)}.bars{color:var(--muted);font-size:12px}
.box{border-radius:8px;padding:12px 14px;border:1px solid;margin-top:12px}
.box.ok{background:rgba(60,207,122,.12);border-color:rgba(60,207,122,.4)}.box.err{background:rgba(255,59,59,.12);border-color:rgba(255,59,59,.45)}
.box.info{background:var(--infobg);border-color:var(--infoline)}
.big-url{font-size:17px;font-weight:650;word-break:break-all}
pre{background:var(--panel2);border:1px solid var(--line);border-radius:8px;padding:10px;white-space:pre-wrap;word-break:break-all;font-size:12px;max-height:260px;overflow:auto}
.prog{height:6px;background:var(--raise);border-radius:3px;overflow:hidden;margin-top:10px}.prog i{display:block;height:100%;width:0;background:var(--accent);transition:width .3s}
.warn{color:var(--watch)}input[type=range]{padding:0}
.fleetbar{display:flex;gap:8px;align-items:center;margin-bottom:8px}.fleetbar input{flex:1}.fleetbar .btn{white-space:nowrap}
.grp{background:var(--panel);border:1px solid var(--line);border-left:6px solid var(--gc);border-radius:12px;margin-bottom:12px;transition:box-shadow .15s}
.grp.drop{box-shadow:0 0 0 3px var(--gc)}
.ghd{display:flex;align-items:center;gap:10px;padding:12px 12px 12px 10px;cursor:pointer;user-select:none}
.gtile{flex:none;width:40px;height:40px;border-radius:11px;display:grid;place-items:center;color:#fff;box-shadow:inset 0 -2px 0 rgba(0,0,0,.2),0 0 0 1px rgba(255,255,255,.08)}
.ghd .gchip{display:inline-block;margin-left:6px;border-radius:20px;padding:0 7px;font-size:11.5px;font-weight:600;vertical-align:1px}
.gchip.crit{color:var(--crit);background:rgba(255,59,59,.14)}.gchip.weak{color:var(--weak);background:rgba(255,122,0,.15)}.gchip.watch{color:var(--watch);background:rgba(255,176,0,.14)}
.gicons{display:grid;grid-template-columns:repeat(auto-fill,minmax(78px,1fr));gap:6px}
.gic{display:flex;flex-direction:column;align-items:center;gap:4px;background:var(--panel2);border:2px solid transparent;border-radius:10px;padding:7px 2px;color:var(--muted);font:inherit;font-size:11px;cursor:pointer;line-height:1.2;text-align:center}
.gic .gtile{width:34px;height:34px;border-radius:9px}.gic.on{border-color:var(--text);color:var(--text)}.ghd b{font-size:16px}.ghd .n{color:var(--muted);font-size:12.5px;margin-left:4px}
.ghd .chev{color:var(--muted);width:18px;text-align:center}.ghd .btn{padding:5px 10px}
.gbody{padding:0 10px 10px;display:flex;flex-direction:column;gap:6px}.grp.closed .gbody{display:none}
.bat{display:flex;align-items:center;gap:10px;background:var(--panel2);border:1px solid var(--line);border-radius:10px;padding:7px 10px 7px 4px;cursor:pointer}
.bat:hover{border-color:var(--faint)}
.bat .h{touch-action:none;cursor:grab;color:var(--faint);padding:10px 4px 10px 6px;font-size:20px;line-height:1;user-select:none}
.bat .bi{flex:none;width:40px;height:51px}
.bat .t{flex:1;min-width:0}.bat .t b{display:block;font-size:15.5px;white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
.bat .t b.noname{color:var(--muted);font-weight:500;font-style:italic}.bat .t span{color:var(--muted);font-size:12px}
.bat.dragging{opacity:.35}.bat.ghost{position:fixed;z-index:100;pointer-events:none;box-shadow:0 14px 34px rgba(0,0,0,.55);border-color:var(--faint);margin:0}
.swatches{display:flex;gap:10px;flex-wrap:wrap;margin-top:4px}.sw{width:36px;height:36px;border-radius:50%;border:3px solid var(--panel);box-shadow:0 0 0 1px var(--line);cursor:pointer}
.sw.on{box-shadow:0 0 0 3px var(--text)}
.sheet{position:fixed;inset:0;z-index:60;background:rgba(0,0,0,.55);display:flex;align-items:flex-end;justify-content:center}
.sheet>div{background:var(--bg);width:100%;max-width:820px;max-height:92vh;overflow:auto;border-radius:16px 16px 0 0;padding:16px 16px 28px;border:1px solid var(--line)}
.sheet .shd{display:flex;align-items:center;gap:12px;margin-bottom:12px}.sheet .shd b{font-size:19px;display:block}.sheet .shd .btn{margin-left:auto}
#acct{position:relative;display:flex}
.abtn{display:inline-flex;align-items:center;gap:7px;border-radius:999px;padding:3px 11px 3px 3px;background:#1b1c1f;border:1px solid #34363b;color:#fff;font:inherit;cursor:pointer;position:relative}
.abtn:hover{border-color:var(--faint)}.abtn .av{width:30px;height:30px;border-radius:50%;background:var(--accent);color:#fff;display:grid;place-items:center;font-weight:700;font-size:14px}
.abtn .nm{max-width:130px;overflow:hidden;text-overflow:ellipsis;white-space:nowrap;font-size:13px}
.abtn .adot{position:absolute;top:-4px;left:20px;background:var(--orange);color:#000;border-radius:10px;font-size:10.5px;font-weight:700;padding:0 5px;line-height:16px}
@media(max-width:560px){.abtn .nm{display:none}.abtn{padding:3px}}
.amenu{position:absolute;right:0;top:calc(100% + 8px);width:290px;max-width:calc(100vw - 20px);background:var(--panel);border:1px solid var(--line);border-radius:14px;
  box-shadow:0 18px 44px rgba(0,0,0,.5);padding:14px;z-index:70}
.amenu .who{display:flex;gap:10px;align-items:center;margin-bottom:10px}.amenu .who .av{flex:none;width:40px;height:40px;border-radius:50%;background:var(--accent);color:#fff;display:grid;place-items:center;font-weight:700;font-size:18px}
.amenu .who b{display:block;word-break:break-all;font-size:14px}.amenu .who span{color:var(--muted);font-size:12.5px}
.amenu .btn{width:100%;justify-content:flex-start;margin-top:6px}.amenu .row{font-size:13px}
.ghd .gsym[data-ge]{cursor:pointer;border-radius:12px;transition:transform .12s}.ghd .gsym[data-ge]:hover{transform:scale(1.06)}
.ghd .gtxt{flex:1;min-width:0;display:flex;flex-direction:column;gap:2px}
.ghd .gname{display:inline-flex;align-items:center;gap:7px;max-width:100%;align-self:flex-start;border-radius:8px;padding:1px 6px;margin:0 -6px}
.ghd .gname b{overflow:hidden;text-overflow:ellipsis;white-space:nowrap}.ghd .gname[data-ge]{cursor:pointer}
.ghd .gname[data-ge]:hover{background:rgba(255,255,255,.06)}.ghd .gname .pen{color:var(--faint);font-size:13px}
.ghd .gsub{display:flex;flex-wrap:wrap;align-items:center;gap:4px 0}.ghd .gsub .n{margin-left:0}
.qname{border-color:rgba(255,122,0,.5)}.qname .two{gap:10px}
.sheet .shd .bi{flex:none;width:54px;height:69px}
.shtools{display:flex;gap:6px;align-self:flex-start}.btn.icon{width:38px;height:38px;padding:0;font-size:18px;line-height:1;border-radius:50%}
.sheet .shd .btn{margin-left:0}
.bmenu{display:flex;flex-direction:column;gap:6px;background:var(--panel);border:1px solid var(--line);border-radius:12px;padding:8px;margin:-4px 0 12px}
.bmenu .btn{justify-content:flex-start}
.bov{display:grid;grid-template-columns:auto 1fr;gap:16px;align-items:center}@media(max-width:520px){.bov{grid-template-columns:1fr}}
.bhero{display:flex;align-items:center;gap:14px}.bhero .gauge{width:96px;height:96px}
.bstats{display:grid;grid-template-columns:repeat(2,1fr);gap:8px}.bstats .stat{padding:8px 10px}.bstats .v{font-size:18px}
.trend{font-size:13.5px;line-height:1.45;border-left:3px solid var(--line);padding:2px 0 2px 10px;margin:8px 0 0}
.trend.good{border-color:var(--good)}.trend.watch{border-color:var(--watch)}.trend.crit{border-color:var(--crit)}
.trend.good,.trend.watch,.trend.crit{color:var(--text)}
.tchart{position:relative;overflow:hidden}.tchart svg{display:block;max-width:100%}
.ttip{position:absolute;pointer-events:none;background:#000;color:#fff;border:1px solid var(--line);border-radius:8px;padding:5px 8px;font-size:12px;line-height:1.35;white-space:nowrap}
.mlist{display:flex;flex-direction:column}.mrow{display:flex;align-items:center;gap:10px;padding:7px 2px;border-top:1px solid var(--line);cursor:pointer;font-size:13px}
.mrow:first-child{border-top:0}.mrow:hover{background:rgba(255,255,255,.03)}.mrow .badge{margin:0;min-width:38px;text-align:center}
.mrow .mt{flex:1;min-width:0;overflow:hidden;text-overflow:ellipsis;white-space:nowrap}.mrow .hint{font-size:12px}.mrow .chev{color:var(--faint)}.badge.crit{background:rgba(255,59,59,.14)}
.two{display:grid;grid-template-columns:1fr 1fr;gap:14px}@media(max-width:640px){.two{grid-template-columns:1fr}}
details.rg{border-top:1px solid var(--line)}details.rg summary{cursor:pointer;padding:10px 0;font-weight:600}
.reg{display:grid;grid-template-columns:1fr auto;gap:10px;padding:5px 0;border-top:1px solid var(--line);align-items:center}
.reg.h{grid-template-columns:minmax(96px,38%) 1fr auto}.reg .lab{color:var(--muted)}
.reg .lab small{display:block;color:var(--faint);font-size:10.5px;font-family:ui-monospace,Consolas,monospace}
.reg .rv{text-align:right;font-variant-numeric:tabular-nums;word-break:break-word}.faint{color:var(--faint)}
</style></head><body>
<header><svg class="logo" viewBox="0 0 512 512" aria-hidden="true"><rect width="512" height="512" rx="110" fill="#e1251b"/><rect x="150" y="150" width="212" height="250" rx="22" fill="none" stroke="#fff" stroke-width="28"/><rect x="210" y="104" width="92" height="46" rx="10" fill="#fff"/><path d="M266 196 214 286h46l-14 74 54-92h-46z" fill="#fff"/></svg><h1>Akkuscan<small id="hostline">…</small></h1><span class="pill" id="pill">…</span><span id="acct"></span></header>
<nav><button data-tab="akku" class="on">Akku</button><button data-tab="verlauf">Verlauf <span id="newcount" class="pill ok" style="padding:0 7px;margin:0" hidden></span></button><button data-tab="cloud">Flotte <span id="qcount" class="pill" style="padding:0 7px;margin:0" hidden></span></button><button data-tab="wlan">WLAN</button><button data-tab="geraet">Gerät</button></nav>
<main>
<section id="tab-akku">
  <div class="card">
    <div class="two" style="gap:10px;margin-bottom:12px"><div><label style="margin-top:0">Standort / Kunde (optional)</label><input id="loc" maxlength="60" placeholder="z. B. Kunde Meier, Halle 2"></div>
      <div><label style="margin-top:0">Kommentar (optional)</label><input id="comment" maxlength="200" placeholder="z. B. Akku 3 aus Koffer"></div></div>
    <button class="btn primary big" id="readbtn">Akku auslesen</button>
    <div class="prog" id="prog" hidden><i></i></div>
    <p class="hint" id="readhint">Brücke auf den Akku stecken: Sie liest ihn nach 4 Sekunden von selbst aus, das Ergebnis erscheint hier.
      Oder auf „Akku auslesen“ tippen (dauert ca. 7 Sekunden).</p></div>
  <div id="result"></div>
</section>
<section id="tab-verlauf" hidden>
  <div class="card"><h2>Gespeicherte Messungen</h2><div id="hstats">…</div>
    <div style="display:flex;gap:8px;flex-wrap:wrap;margin-top:12px">
      <button class="btn" id="hexport">Alle als JSON exportieren</button><button class="btn" id="hclear">Übernommene löschen</button></div>
    <p class="hint">Jede erfolgreiche Messung wird auf der Brücke gespeichert. Die PC-Software übernimmt sie in die Datenbank
      (Auslesen → Brücke verbinden → „Übernehmen“) – oder die JSON-Datei dort unter Einstellungen importieren.</p></div>
  <div class="card"><div id="hlist"></div><button class="btn" id="hmore" hidden style="margin-top:10px">Ältere laden</button></div>
  <div id="hview"></div>
</section>
<section id="tab-cloud" hidden>
  <div id="cloudbox"></div><div id="cloudview"></div>
</section>
<div class="sheet" id="sheet" hidden><div id="sheetin"></div></div>
<section id="tab-wlan" hidden>
  <div class="card"><h2>Verbindung</h2><div id="wifistate">…</div></div>
  <div class="card"><h2>Mit WLAN verbinden</h2><div id="lockbox"></div>
    <button class="btn" id="scanbtn">Netzwerke suchen</button><div class="nets" id="nets"></div>
    <form id="wifiform"><label>Netzwerk (SSID)</label><input name="ssid" id="ssid" required autocomplete="off">
      <label>Passwort</label><input name="pass" id="pass" type="password" autocomplete="off">
      <label>Gerätename im Netzwerk</label><input name="host" id="host" pattern="[a-zA-Z0-9-]{1,30}">
      <p class="hint">Danach erreichbar unter <b class="mono" id="hostpreview"></b> – die PC-Software findet das Gerät auch automatisch.</p>
      <button class="btn primary big" style="margin-top:12px">Verbinden</button></form>
    <div id="wifiprogress"></div></div>
  <div class="card"><h2>Zurücksetzen</h2><button class="btn" id="forget">WLAN-Daten löschen</button>
    <p class="hint">Alternativ die BOOT-Taste 5 Sekunden gedrückt halten. Danach startet der Einrichtungsmodus (WLAN „M18-Bridge-…“).</p></div>
</section>
<section id="tab-geraet" hidden>
  <div class="card"><h2>Cloud</h2><div id="cloudlink"><p class="hint" style="margin-top:0">…</p></div></div>
  <div class="two"><div class="card"><h2>Status</h2><div id="devinfo"></div></div>
  <div class="card"><h2>Verbindungstest</h2><button class="btn" id="testbtn">Akku testen</button>
    <p class="hint">Sendet Reset und prüft, ob der Akku mit 0xAA antwortet.</p><div id="testres"></div></div></div>
  <div class="two"><div class="card"><h2>Status-LED</h2>
    <label>LED-Pin</label><select id="ledpin"><option value="48">GPIO 48 (DevKitC-1 v1.0, die meisten N16R8)</option>
      <option value="38">GPIO 38 (DevKitC-1 v1.1)</option><option value="-1">aus</option><option value="custom">anderer Pin …</option></select>
    <input id="ledcustom" type="number" min="1" max="48" placeholder="GPIO-Nummer" hidden style="margin-top:6px">
    <label>Helligkeit</label><input id="ledbright" type="range" min="0" max="255">
    <div style="display:flex;gap:8px;margin-top:10px"><button class="btn" id="ledtest">Testen (rot, grün, blau, weiß)</button><button class="btn primary" id="ledsave">Speichern</button></div>
    <p class="hint">Grün = im WLAN · Blau blinkt = Einrichtungsmodus · Gelb = liest Akku · Grün kurz = gelesen · Rot blinkt = Fehler ·
      Weiß blinkt = PC liest über die Brücke · Türkis = Einstellungen entsperrt · Lila = Firmware-Update</p></div>
  <div class="card"><h2>Firmware-Update</h2><div id="otalock"></div>
    <input type="file" id="fwfile" accept=".bin"><button class="btn primary" id="fwbtn" style="margin-top:10px">Firmware hochladen</button>
    <div class="prog" id="fwprog" hidden><i></i></div><div id="fwres"></div>
    <p class="hint">.bin aus der Arduino IDE: <i>Sketch → Kompilierte Binärdatei exportieren</i> (die Datei ohne „bootloader“/„merged“ im Namen).</p></div></div>
  <div class="card"><h2>Automatisch auslesen</h2>
    <label style="display:flex;gap:10px;align-items:flex-start;font-weight:normal"><input type="checkbox" id="autoscan" style="width:auto;margin-top:3px">
      <span>Beim Aufstecken auf einen Akku automatisch auslesen (4-Sekunden-Countdown auf dem Display, BOOT-Taste bricht ab)</span></label>
    <p class="hint">Die Brücke wird aus dem Akku versorgt – Aufstecken schaltet sie ein. Das Ergebnis wird gespeichert, erscheint in der App
      und wird hochgeladen, wenn die Brücke oder die App mit einem Konto verbunden ist.</p></div>
  <div class="card"><h2>Energiesparen</h2><div id="sleepstate"></div>
    <label>Tiefschlaf nach Ruhe von</label><select id="sleepmin"><option value="0">nie</option><option value="10">10 Minuten</option>
      <option value="30">30 Minuten</option><option value="60">1 Stunde</option><option value="240">4 Stunden</option></select>
    <button class="btn" id="sleepsave" style="margin-top:10px">Speichern</button>
    <p class="hint">Im Aufsteckgehäuse wird die Brücke aus dem Akku versorgt. Wach zieht sie ca. 30–40 mA – nach der eingestellten
      Ruhezeit schläft sie (J2 bleibt auf Low). <b>Aufwecken: BOOT-Taste drücken.</b> Der Spannungswandler zieht auch im Schlaf noch
      einige mA – Gehäuse nach Gebrauch abziehen oder einen Schalter einbauen.</p></div>
  <div class="card"><h2>Zugriffsschutz</h2><div id="passstate"></div>
    <label>Neues Passwort (leer lassen = Schutz aus)</label><input id="newpass" type="password" autocomplete="new-password" maxlength="63">
    <label>Wiederholen</label><input id="newpass2" type="password" autocomplete="new-password" maxlength="63">
    <button class="btn primary" id="passbtn" style="margin-top:10px">Speichern</button>
    <p class="hint">Schützt Weboberfläche und PC-Zugriff (Benutzer „m18“). Ab 8 Zeichen gilt es auch für das Einrichtungs-WLAN.
      Vergessen? BOOT-Taste 5 s halten setzt WLAN und Passwort zurück.</p></div>
  <div class="card"><h2>Protokoll</h2>
    <p class="hint" style="margin-top:0">Was Brücke und Akku getan haben: Start, WLAN, Befehle vom PC, jedes Auslesen mit Ablauf
      (Wecken, abgelehnte Register, Wiederholungen), Updates, Neustarts. Bleibt nach einem Neustart erhalten.</p>
    <div style="display:flex;gap:8px;flex-wrap:wrap;margin:8px 0">
      <button class="btn" id="logref">Aktualisieren</button><a class="btn" href="/api/log.txt" download>Komplett herunterladen</a>
      <button class="btn" id="logclr">Löschen</button>
      <label style="display:flex;align-items:center;gap:6px;margin:0"><input type="checkbox" id="logwarn" style="width:auto"> nur Warnungen/Fehler</label></div>
    <pre id="logbox" style="max-height:420px">…</pre></div>
  <div class="card"><h2>Befehle</h2><textarea id="cmd" rows="4">PING
RESET
READ 0x400A 10
IDLE</textarea><button class="btn" id="cmdbtn" style="margin-top:8px">Senden</button><pre id="cmdres" hidden></pre>
    <p class="hint">PING · RESET · IDLE · READ &lt;addr&gt; &lt;len&gt; · NOTE &lt;addr&gt; &lt;byte&gt; · SCAN · INFO · HSTAT · HLIST · HGET &lt;id&gt;</p></div>
</section>
</main>
<script>
const $=s=>document.querySelector(s),$$=s=>[...document.querySelectorAll(s)];
const esc=v=>v==null?"":String(v).replace(/[&<>"']/g,c=>({"&":"&amp;","<":"&lt;",">":"&gt;",'"':"&quot;","'":"&#39;"}[c]));
const nf=(v,d=0)=>v==null?"–":Number(v).toLocaleString("de-DE",{minimumFractionDigits:d,maximumFractionDigits:d});
const fd=s=>s?new Date(s+"T00:00:00Z").toLocaleDateString("de-DE"):"–";
/*REGS-BEGIN (generated by esp32-bridge/tools/gen_regs.py)*/
const REG_GROUPS=[["Grunddaten",false,""],["Aktuelle Messwerte",false,""],["Zähler und Zeiten",false,""],["Entladezeit nach Strom (10-A-Stufen)",true,"s"],["Entladezeit nach Strom (5-A-Stufen)",true,"s"],["Ladungen nach Akkuspannung",true,""],["Ladungen nach Temperatur",true,""],["Einfache Ladungen nach Dauer",true,""],["Redlink-Ladungen nach Dauer",true,""],["Weitere Werte (Bedeutung unbekannt)",false,""]];
const REGS=[[0,2,"u","Zelltyp",0],[2,2,"u","Unbekannt (immer 0)",0],[4,5,"s","Typ und Seriennummer",0],[13,4,"u","Unbekannt (4. Code?)",0],[17,4,"d","Herstelldatum",0],[21,4,"d","Erste Ladung (Forge)",0],[25,4,"d","Letzte Ladung (Forge)",0],[35,20,"a","Notiz",0],[55,4,"d","Datum im Akku",0],[105,2,"u","Unbekannt (immer 2)",0],[123,1,"u","Unbekannt (immer 0)",0],[16384,4,"u","Unbekannt (Forge)",1],[16394,10,"c","Zellspannungen",1],[16404,2,"T","Temperatur (Fühler, nicht Forge)",1],[16406,2,"u","Unbekannt (Forge)",1],[16409,2,"u","Unbekannt (Forge)",1],[16411,2,"u","Unbekannt (Forge)",1],[16413,2,"u","Unbekannt (Forge)",1],[16415,2,"F","Temperatur (Forge)",1],[24576,2,"u","Unbekannt (Forge)",1],[24578,2,"u","Unbekannt (Forge)",1],[24580,4,"u","Unbekannt (Forge)",1],[24584,4,"u","Unbekannt (Forge)",1],[24588,2,"u","Unbekannt (Forge)",1],[36864,4,"d","Erste Ladung (gerundet)",2],[36868,4,"d","Letzte Werkzeugnutzung (gerundet)",2],[36872,4,"d","Letzte Ladung (gerundet)",2],[36876,4,"d","Unbekanntes Datum (meist leer)",2],[36880,2,"u","Tage seit Erstladung",2],[36882,4,"u","Entladung gesamt (As)",2],[36886,4,"u","Entladung gesamt (Ws)",2],[36890,4,"u","Ladungen gesamt",2],[36894,2,"u","Einfache Ladungen (ohne Redlink)",2],[36896,2,"u","Redlink-Ladungen",2],[36898,2,"u","Abgeschlossene Ladungen (?)",2],[36900,4,"t","Ladezeit gesamt",2],[36904,4,"t","Zeit voll im Ladegerät",2],[36908,2,"u","Unbekannt (weiterer Tiefentlade-Zähler?)",2],[36910,2,"u","Ladung begonnen mit Zelle < 2,5 V",2],[36912,2,"u","Leer gefahren",2],[36914,2,"u","Überhitzung am Werkzeug (> 10 A)",2],[36916,2,"u","Überstrom (?)",2],[36918,2,"u","Unterspannungs-Ereignisse",2],[36920,2,"u","Unterspannung kurz (4 LEDs blinken?)",2],[36922,2,"u","10–20 A",3],[36924,2,"u","20–30 A",3],[36926,2,"u","30–40 A",3],[36928,2,"u","40–50 A",3],[36930,2,"u","50–60 A",3],[36932,2,"u","60–70 A",3],[36934,2,"u","70–80 A",3],[36936,2,"u","80–90 A",3],[36938,2,"u","90–100 A",3],[36940,2,"u","100–110 A",3],[36942,2,"u","110–120 A",3],[36944,2,"u","120–130 A",3],[36946,2,"u","130–140 A",3],[36948,2,"u","140–150 A",3],[36950,2,"u","150–160 A",3],[36952,2,"u","160–170 A",3],[36954,2,"u","170–180 A",3],[36956,2,"u","180–190 A",3],[36958,2,"u","190–200 A",3],[36960,2,"u","200–210 A",3],[36962,2,"u","5–10 A",4],[36964,2,"u","10–15 A",4],[36966,2,"u","15–20 A",4],[36968,2,"u","20–25 A",4],[36970,2,"u","25–30 A",4],[36972,2,"u","30–35 A",4],[36974,2,"u","35–40 A",4],[36976,2,"u","40–45 A",4],[36978,2,"u","45–50 A",4],[36980,2,"u","50–55 A",4],[36982,2,"u","55–60 A",4],[36984,2,"u","60–65 A",4],[36986,2,"u","65–70 A",4],[36988,2,"u","70–75 A",4],[36990,2,"u","75–80 A",4],[36992,2,"u","80–85 A",4],[36994,2,"u","85–90 A",4],[36996,2,"u","90–95 A",4],[36998,2,"u","95–100 A",4],[37000,2,"u","100–105 A",4],[37002,2,"u","105–110 A",4],[37004,2,"u","110–115 A",4],[37006,2,"u","115–120 A",4],[37008,2,"u","120–125 A",4],[37010,2,"u","125–130 A",4],[37012,2,"u","130–135 A",4],[37014,2,"u","135–140 A",4],[37016,2,"u","140–145 A",4],[37018,2,"u","145–150 A",4],[37020,2,"u","150–155 A",4],[37022,2,"u","155–160 A",4],[37024,2,"u","160–165 A",4],[37026,2,"u","165–170 A",4],[37028,2,"u","170–175 A",4],[37030,2,"u","175–180 A",4],[37032,2,"u","180–185 A",4],[37034,2,"u","185–190 A",4],[37036,2,"u","190–195 A",4],[37038,2,"u","195–200 A",4],[37040,2,"u","über 200 A",4],[37042,2,"u","Beginn bei < 17 V",5],[37044,2,"u","Beginn bei 17–18 V",5],[37046,2,"u","Beginn bei 18–19 V",5],[37048,2,"u","Beginn bei 19–20 V",5],[37050,2,"u","Beginn bei über 20 V",5],[37052,2,"u","Ende bei < 17 V",5],[37054,2,"u","Ende bei 17–18 V",5],[37056,2,"u","Ende bei 18–19 V",5],[37058,2,"u","Ende bei 19–20 V",5],[37060,2,"u","Ende bei über 20 V",5],[37062,2,"u","Beginn −30 … −20 °C",6],[37064,2,"u","Beginn −20 … −10 °C",6],[37066,2,"u","Beginn −10 … 0 °C",6],[37068,2,"u","Beginn 0 … +10 °C",6],[37070,2,"u","Beginn +10 … +20 °C",6],[37072,2,"u","Beginn +20 … +30 °C",6],[37074,2,"u","Beginn +30 … +40 °C",6],[37076,2,"u","Beginn +40 … +50 °C",6],[37078,2,"u","Beginn +50 … +60 °C",6],[37080,2,"u","Beginn +60 … +70 °C",6],[37082,2,"u","Beginn +70 … +80 °C",6],[37084,2,"u","Beginn ab +80 °C",6],[37086,2,"u","Ende −30 … −20 °C",6],[37088,2,"u","Ende −20 … −10 °C",6],[37090,2,"u","Ende −10 … 0 °C",6],[37092,2,"u","Ende 0 … +10 °C",6],[37094,2,"u","Ende +10 … +20 °C",6],[37096,2,"u","Ende +20 … +30 °C",6],[37098,2,"u","Ende +30 … +40 °C",6],[37100,2,"u","Ende +40 … +50 °C",6],[37102,2,"u","Ende +50 … +60 °C",6],[37104,2,"u","Ende +60 … +70 °C",6],[37106,2,"u","Ende +70 … +80 °C",6],[37108,2,"u","Ende ab +80 °C",6],[37110,2,"u","0 min – 15 min",7],[37112,2,"u","15 min – 29 min",7],[37114,2,"u","29 min – 44 min",7],[37116,2,"u","44 min – 58 min",7],[37118,2,"u","58 min – 1:13 h",7],[37120,2,"u","1:13 h – 1:27 h",7],[37122,2,"u","1:27 h – 1:42 h",7],[37124,2,"u","1:42 h – 1:57 h",7],[37126,2,"u","1:57 h – 2:11 h",7],[37128,2,"u","2:11 h – 2:26 h",7],[37130,2,"u","2:26 h – 2:40 h",7],[37132,2,"u","2:40 h – 2:55 h",7],[37134,2,"u","2:55 h – 3:09 h",7],[37136,2,"u","3:09 h – 3:24 h",7],[37138,2,"u","0 min – 17 min",8],[37140,2,"u","17 min – 34 min",8],[37142,2,"u","34 min – 51 min",8],[37144,2,"u","51 min – 1:08 h",8],[37146,2,"u","1:08 h – 1:25 h",8],[37148,2,"u","1:25 h – 1:42 h",8],[37150,2,"u","1:42 h – 1:59 h",8],[37152,2,"u","1:59 h – 2:17 h",8],[37154,2,"u","2:17 h – 2:34 h",8],[37156,2,"u","2:34 h – 2:51 h",8],[37158,2,"u","2:51 h – 3:08 h",8],[37160,2,"u","3:08 h – 3:25 h",8],[37162,2,"u","3:25 h – 3:42 h",8],[37164,2,"u","3:42 h – 3:59 h",8],[37166,2,"u","Abgeschlossene Ladung (?)",9],[37168,2,"u","Unbekannt",9],[37170,2,"u","Unbekannt",9],[37172,2,"u","Unbekannt",9],[37174,2,"u","Unbekannt",9],[37176,2,"u","Unbekannt",9],[37178,2,"u","Unbekannt",9],[37180,2,"u","Unbekannt",9],[37182,2,"u","Unbekannt",9],[37184,2,"u","Unbekannt",9],[37186,2,"u","Unbekanntes Histogramm (Temperatur?)",9],[37188,2,"u","Unbekanntes Histogramm",9],[37190,2,"u","Unbekanntes Histogramm",9],[37192,2,"u","Unbekanntes Histogramm",9],[37194,2,"u","Unbekanntes Histogramm",9],[37196,2,"u","Unbekanntes Histogramm",9],[37198,2,"u","Unbekanntes Histogramm",9],[37200,2,"u","Unbekanntes Histogramm",9],[40960,6,"x","Unbekannt (Block 0xA000, Rohdaten)",9]];
/*REGS-END*/
/* every register the battery delivered, decoded from the raw blocks ("mem") like m18.py read_id() */
const dur=s=>s==null?"–":s<60?s+" s":s<3600?Math.floor(s/60)+" min "+String(s%60).padStart(2,"0")+" s":
  Math.floor(s/3600)+" h "+String(Math.floor(s%3600/60)).padStart(2,"0")+" min";
const hex4=a=>"0x"+a.toString(16).toUpperCase().padStart(4,"0");
function regBytes(mem){const b={};for(const k in mem||{}){const a=parseInt(k,16),h=mem[k];
  for(let i=0;i<h.length/2;i++)b[a+i]=parseInt(h.substr(2*i,2),16);}return b;}
function regVal(b,r){const a=r[0],n=r[1],t=r[2],x=[];
  for(let i=0;i<n;i++){if(b[a+i]===undefined)return null;x.push(b[a+i]);}
  let u=0;for(const v of x)u=u*256+v;
  switch(t){
    case"u":return{v:u,s:nf(u)};
    case"d":return{v:u,s:u>1104537600?new Date(u*1000).toLocaleString("de-DE",{dateStyle:"medium",timeStyle:"short",timeZone:"UTC"})+" UTC":"–"};
    case"t":return{v:u,s:dur(u)};
    case"a":{const t=x.map(c=>c>=32&&c<127?String.fromCharCode(c):" ").join("").replace(/[- ]+$/,"");return{v:t,s:t||"–"};}
    case"s":{const ty=x[0]*256+x[1],sn=x[2]*65536+x[3]*256+x[4];return{v:ty+"-"+sn,s:"Typ "+ty+" · Nr. "+sn};}
    case"T":{if(!u)return{v:0,s:"–"};const r=1e4+(u-0x180)*1e4/(0x22E-0x180),m=-15/1e4,c=m*r+(50-m*1e4);return{v:+c.toFixed(1),s:nf(c,1)+" °C"};}
    case"F":{if(!u)return{v:0,s:"–"};const c=x[0]+x[1]/256;return{v:+c.toFixed(2),s:nf(c,1)+" °C"};}
    case"c":{const c=[0,1,2,3,4].map(i=>x[2*i]*256+x[2*i+1]);return{v:c.join("/"),s:c.map(v=>nf(v/1000,3)).join(" · ")+" V"};}
    default:{const h=x.map(v=>v.toString(16).padStart(2,"0")).join("").toUpperCase();return{v:h,s:h||"–"};}}}
const regStore={};let regKey=0;
function allRegs(d){if(!d||!d.mem)return"";const b=regBytes(d.mem);let got=0;
  const html=REG_GROUPS.map((g,gi)=>{const name=g[0],hist=g[1],unit=g[2];
    const rows=REGS.filter(r=>r[4]==gi).map(r=>[r,regVal(b,r)]);
    const nums=rows.map(x=>x[1]&&typeof x[1].v=="number"?x[1].v:0),max=Math.max(1,...nums),sum=nums.reduce((a,c)=>a+c,0);
    const body=rows.map(([r,v])=>{if(v)got++;
      const txt=!v?'<span class="faint">nicht verfügbar</span>':esc(unit=="s"&&typeof v.v=="number"?dur(v.v):v.s);
      const bar=hist?`<span class="track"><span class="fill" style="width:${v&&v.v?Math.max(2,v.v/max*100):0}%"></span></span>`:"";
      return `<div class="reg${hist?" h":""}"><span class="lab">${esc(r[3])}<small>${hex4(r[0])}</small></span>${bar}<span class="rv">${txt}</span></div>`;}).join("");
    return `<details class="rg"${gi<3?" open":""}><summary>${esc(name)}${hist?` <span class="hint">· gesamt ${unit=="s"?dur(sum):nf(sum)}</span>`:""}</summary>${body}</details>`;}).join("");
  const k="r"+(++regKey);regStore[k]=d;
  return `<div class="card"><h2>Alle Werte aus dem Akku · ${got} von ${REGS.length}</h2>${html}
    <p class="hint">„nicht verfügbar“ = dieser Akku liefert den Wert nicht (z. B. Forge-Register bei älteren Akkus).</p>
    <div style="display:flex;gap:8px;margin-top:10px"><button class="btn" onclick="regCsv('${k}')">Alle Werte als CSV</button>
    <button class="btn" onclick="regJson('${k}')">Rohdaten (JSON)</button></div></div>`;}
function regSave(name,text,type){const a=document.createElement("a");a.href=URL.createObjectURL(new Blob([text],{type}));
  a.download=name;document.body.appendChild(a);a.click();setTimeout(()=>{URL.revokeObjectURL(a.href);a.remove();},500);}
function regCsv(k){const d=regStore[k];if(!d)return;const b=regBytes(d.mem),q=v=>'"'+String(v).replace(/"/g,'""')+'"';
  const lines=[["Gruppe","Register","Bezeichnung","Wert","Rohwert"].join(";")];
  for(const r of REGS){const v=regVal(b,r),raw=[];for(let i=0;i<r[1];i++)if(b[r[0]+i]!==undefined)raw.push(b[r[0]+i].toString(16).padStart(2,"0"));
    lines.push([q(REG_GROUPS[r[4]][0]),hex4(r[0]),q(r[3]),q(v?(r[2]=="u"||r[2]=="t"?v.v:v.s):""),raw.join("").toUpperCase()].join(";"));}
  regSave("m18-"+d.eserial+"-alle-werte.csv","\ufeff"+lines.join("\r\n"),"text/csv");}
function regJson(k){const d=regStore[k];if(d)regSave("m18-"+d.eserial+".json",JSON.stringify(d,null,1),"application/json");}
/* result view (summary, cells, all values, trace) */
function gauge(v,st){const r=48,c=2*Math.PI*r,f=v==null||v<0?0:Math.min(100,v)/100;
  return `<svg class="gauge" viewBox="0 0 120 120"><circle cx="60" cy="60" r="${r}" fill="none" stroke-width="10" class="bg"/>
  <circle cx="60" cy="60" r="${r}" fill="none" stroke-width="10" stroke-linecap="round" class="${st}" style="stroke:currentColor"
  stroke-dasharray="${c*f} ${c}" transform="rotate(-90 60 60)"/><text x="60" y="66" text-anchor="middle" font-size="28" font-weight="650" fill="currentColor">${v==null||v<0?"–":v}</text>
  <text x="60" y="84" text-anchor="middle" font-size="10" fill="#959ba3">von 100</text></svg>`;}
const STL={good:"Gut",watch:"Beobachten",weak:"Schwach",unknown:"Unbekannt"};
function hms(s){if(s==null)return"–";const h=Math.floor(s/3600),m=Math.floor(s%3600/60);return h+" h "+String(m).padStart(2,"0")+" min";}
function traceBox(d,open){const t=d&&d.trace||[];if(!t.length)return"";
  return `<details class="card"${open?" open":""}><summary style="cursor:pointer;font-weight:600">Ablauf beim Auslesen (${t.length} Schritte)</summary>
    <pre style="margin-top:10px">${esc(t.join("\n"))}</pre></details>`;}
function render(d,when){
  if(!d){$("#result").innerHTML="";return;}
  if(!d.ok){$("#result").innerHTML=`<div class="card"><div class="box err"><b>Auslesen fehlgeschlagen:</b> ${esc(d.error||"unbekannt")}<br>
    <span class="hint">Akku richtig aufgesteckt? Verkabelung J1/J2/B− prüfen. (${d.blocks_ok||0}/${d.blocks_total||0} Blöcke${d.attempts>1?", 2 Versuche":""}${d.first_error&&d.first_error!=d.error?", 1. Versuch: "+esc(d.first_error):""})</span></div></div>`+traceBox(d,true);return;}
  const c=d.counters||{},cells=d.cells_mv||[],lo=Math.min(...cells),hi=Math.max(...cells);
  const warns=(d.warnings||[]).length?`<div class="card"><div class="box err" style="margin:0">${d.warnings.map(w=>"⚠ "+esc(w)).join("<br>")}</div></div>`:"";
  const retryNote=d.attempts>1?`<div class="card"><div class="box info" style="margin:0">Erst im 2. Versuch gelesen. 1. Versuch: ${esc(d.first_error||"?")}</div></div>`:"";
  $("#result").innerHTML=warns+retryNote+`
  <div class="card"><div class="hero">${gauge(d.health,d.status)}
    <div class="title"><b>${esc(d.model)}</b><span class="mono">E-Seriennr. ${esc(d.eserial)}</span>${d.note&&d.note!="Undefined"?`<br><span>Notiz: „${esc(d.note)}“</span>`:""}
    <br><span class="badge ${d.status}">${STL[d.status]||d.status}</span> <span class="hint">Zustand (Schätzung)</span></div></div>
    <div class="stats">
      <div class="stat"><div class="k">Pack</div><div class="v">${nf(d.pack_v,2)}<small> V</small></div></div>
      <div class="stat"><div class="k">Temperatur</div><div class="v">${nf(d.temp_c,1)}<small> °C</small></div></div>
      <div class="stat"><div class="k">Imbalance</div><div class="v ${d.imbalance_mv>=100?"crit":d.imbalance_mv>=50?"watch":""}">${nf(d.imbalance_mv)}<small> mV</small></div></div>
      <div class="stat"><div class="k">Vollzyklen</div><div class="v">${nf(d.cycles)}</div></div>
      <div class="stat"><div class="k">Entladen</div><div class="v">${nf(d.discharge_ah)}<small> Ah</small></div></div>
      <div class="stat"><div class="k">Ladungen</div><div class="v">${nf(c.total_charges)}</div></div>
      <div class="stat"><div class="k">Überhitzung</div><div class="v ${c.overheat?"watch":""}">${nf(c.overheat)}</div></div>
      <div class="stat"><div class="k">Unterspannung</div><div class="v">${nf(c.lowvolt)}</div></div>
      <div class="stat"><div class="k">Ladung Zelle &lt; 2,5 V</div><div class="v ${c.lowv_charges?"crit":""}">${nf(c.lowv_charges)}</div></div>
    </div></div>
  <div class="two">
    <div class="card"><h2>Zellspannungen</h2>${cells.map((v,i)=>`<div class="cell"><span class="lab">Zelle ${i+1}</span>
      <span class="track"><span class="fill" style="width:${Math.max(4,Math.min(100,(v/1000-3)/1.2*100))}%"></span></span>
      <span class="cv ${v==lo||v==hi?"":""}">${nf(v/1000,3)} V</span></div>`).join("")}</div>
    <div class="card"><h2>Abzüge vom Zustand</h2>${(d.health_parts||[]).map(p=>`<div class="row part"><span>${esc(p.label)}<small>${esc(p.detail)}</small></span><span class="p">${p.penalty>0?"−"+nf(p.penalty,1):"0"}</span></div>`).join("")}</div>
  </div>
  <div class="two">
    <div class="card"><h2>Daten</h2>
      <div class="row"><span>Hergestellt</span><span>${fd(d.manufactured)}</span></div>
      <div class="row"><span>Erste Ladung</span><span>${fd(d.first_charge)}</span></div>
      <div class="row"><span>Letzte Ladung</span><span>${fd(d.last_charge)}</span></div>
      <div class="row"><span>Letzte Werkzeugnutzung</span><span>${fd(d.last_tool_use)}</span></div>
      <div class="row"><span>Tage seit Erstladung</span><span>${nf(c.days)}</span></div></div>
    <div class="card"><h2>Nutzung</h2>
      <div class="row"><span>Redlink / einfache Ladungen</span><span>${nf(c.redlink_charges)} / ${nf(c.dumb_charges)}</span></div>
      <div class="row"><span>Ladezeit gesamt</span><span>${hms(c.charge_time_s)}</span></div>
      <div class="row"><span>Zeit am Werkzeug (&gt; 10 A)</span><span>${hms(c.tool_time_s)}</span></div>
      <div class="row"><span>Entladen (Energie)</span><span>${nf(d.discharge_wh)} Wh</span></div>
      <div class="row"><span>Leer gefahren / Überstrom</span><span>${nf(c.discharge_to_empty)} / ${nf(c.overcurrent)}</span></div></div>
  </div>
  ${allRegs(d)}${traceBox(d,false)}
  <p class="hint">${when?"Ausgelesen "+when+" · ":""}${d.blocks_ok}/${d.blocks_total} Blöcke in ${nf(d.duration_ms/1000,1)} s${d.retries?` · ${d.retries} Wiederholungen`:""}</p>`;}
let INFO={};
async function logLoad(){const el=$("#logbox");if(!el)return;try{const d=await j("/api/log?n=250");
  let l=d.lines||[];if($("#logwarn").checked)l=l.filter(x=>/WARNUNG|FEHLER/.test(x));
  el.textContent=l.length?l.join("\n"):"(keine Einträge)";el.scrollTop=el.scrollHeight;}catch(e){el.textContent="Protokoll nicht abrufbar";}}
async function j(url,opt){const r=await fetch(url,opt);return r.json();}
function tab(name){$$("nav button").forEach(b=>b.classList.toggle("on",b.dataset.tab==name));$$("main>section").forEach(s=>s.hidden=s.id!="tab-"+name);
  if(name=="wlan")wifiState();if(name=="geraet"){devInfo();logLoad();cloudLinkLoad();}if(name=="cloud")cloudView();if(name=="verlauf"){histStats();histLoad(true);}}
$$("nav button").forEach(b=>b.onclick=()=>tab(b.dataset.tab));

async function info(){try{INFO=await j("/api/info");}catch(e){return;}
  const w=INFO.wifi,p=$("#pill");
  p.className="pill "+(w=="sta"?"ok":"ap");
  p.textContent=w=="sta"?"WLAN: "+INFO.ssid:"Einrichtungsmodus";
  $("#hostline").textContent=(w=="sta"?"http://"+INFO.host+" · "+INFO.ip:"WLAN „"+INFO.ap+"“ · "+INFO.ap_ip);
  if(!$("#host").value){$("#host").value=INFO.host.replace(".local","");hostPreview();}
  try{const hs=await j("/api/history/stats");$("#newcount").hidden=!hs.unsynced;$("#newcount").textContent=hs.unsynced||"";}catch(e){}
  const allowed=INFO.setup_client||INFO.unlocked;
  const lock=allowed?(INFO.unlocked?`<div class="box ok">Einstellungen entsperrt (noch ${INFO.unlock_s} s).</div>`:""):
    `<div class="box info">🔒 Änderungen sind gesperrt. Kurz die <b>BOOT-Taste</b> am Gerät drücken – dann 2 Minuten entsperrt (LED türkis).</div>`;
  $("#lockbox").innerHTML=lock;$("#otalock").innerHTML=lock;
  $$("#wifiform input,#wifiform button,#forget,#fwbtn,#fwfile,#newpass,#newpass2,#passbtn").forEach(e=>e.disabled=!allowed);
  $("#passstate").innerHTML=(INFO.auth?'<div class="box ok" style="margin-top:0">🔒 Passwortschutz ist aktiv.</div>':'<div class="box info" style="margin-top:0">Kein Passwort gesetzt – jeder im WLAN kann die Brücke nutzen.</div>')+lock;
  return INFO;}
function hostPreview(){$("#hostpreview").textContent="http://"+($("#host").value||"m18-bridge")+".local";}
$("#host").oninput=hostPreview;

const sleep=ms=>new Promise(r=>setTimeout(r,ms));
/* Read-outs. The bridge reads by itself when it is put on a battery (power-on: 4-second countdown on its display), or the
   button starts one. Either way we follow it over /api/status and treat each result once as new ("scan_id"): show it,
   upload it (logged in) and offer name and group. Several batteries in a row: move the bridge, the app reconnects and the
   next result appears by itself. */
let NEXT=false,WAITING=false,LASTSER=null,FOLLOW=false;
function seenIds(){return ls.get("m18.seen")||[];}
function markSeen(id){if(!id)return;const s=seenIds();if(!s.includes(id)){s.push(id);ls.set("m18.seen",s.slice(-60));}}
function freshId(id){return !!id&&!/-0$/.test(id)&&!seenIds().includes(id);}
async function moduleUp(){try{const r=await fetch("/api/info",window.AbortSignal&&AbortSignal.timeout?{signal:AbortSignal.timeout(4000)}:{});return r.ok;}catch(e){return false;}}
async function waitModule(){const b=$("#readbtn");WAITING=true;
  b.innerHTML='<span class="spin"></span> Warte auf die Brücke … (tippen zum Abbrechen)';
  $("#readhint").textContent="Brücke auf den nächsten Akku stecken – sie liest ihn von selbst aus, das Ergebnis erscheint hier.";
  while(WAITING){if(await moduleUp())break;await sleep(1500);}
  const ok=WAITING;WAITING=false;return ok;}
/* A new read-out: show it, upload it, offer name and group. agoMs = how long ago the bridge finished it. */
function handleRead(d,agoMs){
  render(d,new Date(Date.now()-(agoMs||0)).toLocaleTimeString("de-DE"));
  if(d&&d.scan_id)markSeen(d.scan_id);
  cloudAfterRead(d,{ts:Math.floor((Date.now()-(agoMs||0))/1000),ts_src:window.M18_BLE?"app":"browser",loc:$("#loc").value,comment:$("#comment").value});
  const ok=!!(d&&d.ok);
  $("#readhint").textContent=ok?(d.auto?"Beim Aufstecken automatisch gelesen. ":"")+"Nächster Akku: Brücke umstecken – sie liest ihn von selbst aus, die Verbindung baut sich wieder auf."
    :"Auslesen hat nicht geklappt – Brücke richtig aufgesteckt? Dann auf „Akku auslesen“ tippen.";
  if(ok&&LASTSER&&d.eserial==LASTSER)$("#result").insertAdjacentHTML("afterbegin",'<div class="box info" style="margin:0 0 14px">Das ist derselbe Akku wie eben ('+esc(d.eserial)+'). Schon auf den nächsten Akku umgesteckt?</div>');
  if(ok){LASTSER=d.eserial;quickName(d);}
  $("#comment").value="";info();
  return ok;}
/* Follows a pending (countdown) or running read-out on the bridge until its result is there.
   startId = scan_id before it started: if it is still the same at the end, nothing was read (countdown cancelled,
   or the automatic read-out found no battery - the bridge then keeps the old result). */
async function follow(startId){if(FOLLOW)return false;FOLLOW=true;
  const b=$("#readbtn"),pg=$("#prog");b.disabled=true;pg.hidden=false;pg.firstChild.style.width="0%";let ok=false,ago=0;
  try{for(let i=0;i<300;i++){let st;try{st=await j("/api/status");}catch(e){await sleep(800);continue;}
      if(st.auto_ms>0){b.innerHTML='<span class="spin"></span> Auslesen startet in '+Math.ceil(st.auto_ms/1000)+' s …';pg.firstChild.style.width="0%";}
      else if(st.reading){b.innerHTML='<span class="spin"></span> Lese Akku …';pg.firstChild.style.width=st.progress+"%";}
      else{ago=st.done_ms_ago||0;break;}
      await sleep(400);}
    const d=await j("/api/last");
    if(startId!==undefined&&d&&(d.scan_id===startId||(!d.scan_id&&d.ok===undefined))){
      $("#readhint").textContent="Nichts ausgelesen: abgebrochen (BOOT-Taste oder PC) oder kein Akku aufgesteckt. Auf „Akku auslesen“ tippen, um es nochmal zu versuchen.";}
    else ok=handleRead(d,ago);}
  catch(e){$("#result").innerHTML=`<div class="card"><div class="box err">Keine Antwort vom Gerät.</div></div>`;}
  finally{FOLLOW=false;b.disabled=false;NEXT=ok||NEXT;b.textContent=NEXT?"Nächsten Akku scannen":"Akku auslesen";pg.hidden=true;}
  return true;}
/* Did the bridge start (or finish) a read-out we have not shown? Then show it - also when the phone connects later. */
async function autoCheck(){if(FOLLOW||WAITING||!INFO)return false;
  if(INFO.auto_ms>0||(INFO.reading&&INFO.scan_id!==undefined)){tab("akku");follow(INFO.scan_id);return true;}
  if(freshId(INFO.scan_id)){let d,st;try{[d,st]=await Promise.all([j("/api/last"),j("/api/status")]);}catch(e){return false;}
    if(!d||!freshId(d.scan_id)){if(d)markSeen(INFO.scan_id);return false;}  /* no result kept (automatic read-out without battery) */
    tab("akku");NEXT=!!d.ok||NEXT;$("#readbtn").textContent=NEXT?"Nächsten Akku scannen":"Akku auslesen";
    handleRead(d,st&&st.done_ms_ago||0);return true;}
  return false;}
async function doRead(){const b=$("#readbtn");b.disabled=true;b.innerHTML='<span class="spin"></span> Lese Akku …';let startId;
  try{try{localStorage.setItem("m18.loc",$("#loc").value);localStorage.setItem("m18.comment",$("#comment").value);}catch(e){}
    try{startId=(await j("/api/status")).scan_id;}catch(e){}
    const body=new URLSearchParams({t:Math.floor(Date.now()/1000),loc:$("#loc").value,comment:$("#comment").value});
    const r=await fetch("/api/read",{method:"POST",body});
    if(r.status==409){                                         /* already reading (e.g. by itself after plugging in): follow it */
      if(startId===undefined){$("#readhint").textContent="Gerät ist beschäftigt (PC liest gerade über die Brücke) – gleich nochmal versuchen.";return;}}}
  catch(e){$("#result").innerHTML=`<div class="card"><div class="box err">Keine Antwort vom Gerät.</div></div>`;return;}
  finally{b.disabled=false;b.textContent=NEXT?"Nächsten Akku scannen":"Akku auslesen";}
  await follow(startId);}
$("#readbtn").onclick=async()=>{
  if(WAITING){WAITING=false;return;}                           /* second tap while waiting = cancel */
  if(NEXT&&!(await moduleUp())){if(!(await waitModule())){$("#readbtn").textContent="Nächsten Akku scannen";$("#readhint").textContent="Abgebrochen.";return;}
    await info();if(await autoCheck())return;}                 /* it reads by itself after being put on the battery */
  await doRead();};
/* After a read (logged in): give the battery a name and put it into a group right away. */
async function quickName(d){if(!SESS||RECOVERY||!d||!d.eserial)return;
  const box=document.createElement("div");box.className="card qname";box.innerHTML='<p class="hint" style="margin:0">Name und Gruppe werden geladen …</p>';
  $("#result").prepend(box);
  try{await cloudFlush();const org=await sbOrg();
    const [bs,gs]=await Promise.all([sb(`/rest/v1/batteries?org_id=eq.${org.id}&eserial=eq.${encodeURIComponent(d.eserial)}&select=id,name,group_id,comment`),
      sb(`/rest/v1/battery_groups?org_id=eq.${org.id}&select=id,name,color&order=sort,created_at`)]);
    const b=bs[0];if(!b){box.innerHTML='<p class="hint" style="margin:0">Noch nicht hochgeladen – Name und Gruppe kannst du später in der <b>Flotte</b> vergeben.</p>';return;}
    box.innerHTML=`<h2>Name &amp; Gruppe in der Flotte</h2><div class="two"><div><label style="margin-top:0">Name</label>
      <input id="qn" maxlength="60" placeholder="z. B. Bus 1 – Akku 3" value="${esc(b.name||(d.note&&d.note!="Undefined"?d.note:"")||"")}"></div>
      <div><label style="margin-top:0">Gruppe</label><select id="qg"><option value="">Ohne Gruppe</option>${gs.map(g=>`<option value="${g.id}" ${g.id==b.group_id?"selected":""}>${esc(g.name)}</option>`).join("")}</select></div></div>
      <button class="btn primary" id="qsave" style="margin-top:10px">Speichern</button> <span class="hint" id="qmsg"></span>`;
    $("#qsave").onclick=async()=>{$("#qsave").disabled=true;
      try{await sb(`/rest/v1/batteries?id=eq.${b.id}`,{method:"PATCH",body:{name:$("#qn").value.trim()||null,group_id:$("#qg").value||null}});$("#qmsg").textContent="✓ Gespeichert";}
      catch(e){$("#qmsg").textContent="Fehler: "+e.message;}finally{$("#qsave").disabled=false;}};}
  catch(e){box.innerHTML='<p class="hint" style="margin:0">Name und Gruppe kannst du später in der <b>Flotte</b> vergeben ('+esc(e.message)+').</p>';}}

/* ---------- WLAN ---------- */
async function wifiState(){const s=await j("/api/wifi");let h="";
  if(s.state=="connected"||s.state=="sta")h=`<div class="box ok">Verbunden mit <b>${esc(s.ssid)}</b> (${s.rssi} dBm)<br>
    Adresse: <span class="big-url">http://${esc(s.host)}</span><br><span class="mono">IP ${esc(s.ip)}</span></div>`;
  else if(s.state=="connecting")h=`<div class="box info"><span class="spin" style="display:inline-block;vertical-align:middle"></span> Verbinde mit ${esc(s.ssid)} …</div>`;
  else h=`<div class="box info">Einrichtungsmodus: Dieses Gerät hat ein eigenes WLAN <b>${esc(s.ap)}</b> geöffnet.
    ${s.ssid?`<br>Gespeichertes WLAN „${esc(s.ssid)}“ ist nicht erreichbar.`:"<br>Noch kein WLAN eingerichtet."}</div>`;
  if(s.error)h+=`<div class="box err">${esc(s.error)}</div>`;
  $("#wifistate").innerHTML=h;return s;}
$("#scanbtn").onclick=async()=>{const b=$("#scanbtn");b.disabled=true;b.innerHTML='<span class="spin"></span> Suche …';
  try{let r={scanning:true};for(let i=0;i<30&&r.scanning;i++){r=await j("/api/networks");if(r.scanning)await sleep(700);}
    const l=r.networks||[];$("#nets").innerHTML=l.length?l.map(n=>`<div class="net" data-ssid="${esc(n.ssid)}"><span>${n.secure?"🔒 ":""}${esc(n.ssid)}</span>
    <span class="bars">${n.rssi>-60?"▂▄▆█":n.rssi>-70?"▂▄▆":n.rssi>-80?"▂▄":"▂"} ${n.rssi} dBm</span></div>`).join(""):'<p class="hint">Keine Netzwerke gefunden.</p>';
    $$(".net").forEach(n=>n.onclick=()=>{$("#ssid").value=n.dataset.ssid;$("#pass").focus();});}
  finally{b.disabled=false;b.textContent="Erneut suchen";}};
$("#wifiform").onsubmit=async e=>{e.preventDefault();const body=new URLSearchParams(new FormData(e.target));
  $("#wifiprogress").innerHTML=`<div class="box info"><span class="spin" style="display:inline-block;vertical-align:middle"></span> Verbinde mit ${esc($("#ssid").value)} … (bis zu 20 s)</div>`;
  const resp=await fetch("/api/wifi",{method:"POST",body});
  if(!resp.ok){const e=await resp.json().catch(()=>({}));$("#wifiprogress").innerHTML=`<div class="box err">${esc(e.error||"Fehler")}</div>`;return;}
  const host=($("#host").value||"m18-bridge")+".local";
  for(let i=0;i<30;i++){await new Promise(r=>setTimeout(r,1000));let s;
    try{s=await j("/api/wifi");}catch(err){continue;}
    if(s.state=="connected"||s.state=="sta"){$("#wifiprogress").innerHTML=`<div class="box ok"><b>✓ Verbunden!</b><br>
      Das Gerät ist jetzt im WLAN „${esc(s.ssid)}“ erreichbar unter<br><span class="big-url">http://${esc(s.host)}</span><br>
      <span class="mono">IP-Adresse: ${esc(s.ip)}</span><br><br>Verbinde dein Handy/Laptop wieder mit deinem normalen WLAN.
      Der Einrichtungs-Hotspot schließt sich in ${s.ap_closes_in||90} Sekunden. Die PC-Software findet die Brücke über „Suchen“.</div>`;info();wifiState();return;}
    if(s.state=="failed"){$("#wifiprogress").innerHTML=`<div class="box err">Verbindung fehlgeschlagen: ${esc(s.error||"")}. Passwort prüfen und erneut versuchen.</div>`;return;}}
  $("#wifiprogress").innerHTML=`<div class="box info">Keine Rückmeldung mehr – vermutlich hat das Gerät den Funkkanal gewechselt.
    Verbinde dich wieder mit deinem WLAN und öffne <span class="big-url">http://${esc(host)}</span>.</div>`;};
$("#forget").onclick=async()=>{if(!confirm("WLAN-Daten löschen und neu starten?"))return;const r=await fetch("/api/wifi/forget",{method:"POST"});
  if(!r.ok){const e=await r.json().catch(()=>({}));$("#wifistate").innerHTML=`<div class="box err">${esc(e.error||"Fehler")}</div>`;return;}
  $("#wifistate").innerHTML='<div class="box info">Gelöscht – das Gerät startet im Einrichtungsmodus neu.</div>';};

/* ---------- Gerät ---------- */
async function devInfo(){const i=await info();if(!i)return;ledInit();sleepInit();
  $("#devinfo").innerHTML=[["Firmware",i.version],["Gerätename",i.host],["IP",i.ip||"–"],["WLAN",i.wifi=="sta"?i.ssid+" ("+i.rssi+" dBm)":"Einrichtungsmodus ("+i.ap+")"],
   ["MAC",i.mac],["Akku-Leitung",i.line=="idle"?"Ruhe (J2 low)":"aktiv"],["Laufzeit",hms(i.uptime_s)],["Letzter Neustart",i.reset_reason],
   ["Stromversorgung",i.brownouts?"⚠ "+i.brownouts+"× Unterspannung seit dem Einschalten"+(i.tx_low?", WLAN-Sendeleistung reduziert":"")+" – USB-Kabel/-Anschluss bzw. Step-down prüfen":"in Ordnung"],
   ["Freier Speicher",nf(i.heap_kb)+" KB (min. "+nf(i.min_heap_kb)+") · PSRAM "+nf(i.psram_kb)+" KB"],
   ["Uhrzeit",i.time||"nicht synchronisiert"],["Build",i.build]].map(r=>`<div class="row"><span>${r[0]}</span><span class="mono">${esc(r[1])}</span></div>`).join("");}
async function cmd(text){return (await fetch("/cmd",{method:"POST",headers:{"Content-Type":"text/plain"},body:text})).text();}
$("#testbtn").onclick=async()=>{$("#testres").innerHTML='<p class="hint">…</p>';const r=await cmd("RESET\nIDLE");
  $("#testres").innerHTML=r.startsWith("OK ACK")?'<div class="box ok">✓ Akku antwortet (Sync 0xAA)</div>':`<div class="box err">✗ Keine Antwort – Verkabelung prüfen<br><span class="mono">${esc(r)}</span></div>`;};
/* ---------- Verlauf ---------- */
let hNext=0,hItems=[];
function fdt(ts){return ts?new Date(ts*1000).toLocaleString("de-DE",{dateStyle:"short",timeStyle:"short"}):"Zeit unbekannt";}
async function histStats(){const s=await j("/api/history/stats");
  if(s.ok===false||!s.ready){$("#hstats").innerHTML='<div class="box err" style="margin-top:0">Kein Speicher verfügbar – Partition Scheme „16M Flash (3MB APP/9.9MB FATFS)“ wählen.</div>';return s;}
  $("#hstats").innerHTML=`<div class="row"><span>Messungen</span><span>${nf(s.count)}</span></div>
    <div class="row"><span>Noch nicht in der PC-Datenbank</span><span class="${s.unsynced?"warn":""}">${nf(s.unsynced)}</span></div>
    <div class="row"><span>Speicher frei</span><span>${nf(s.free_kb/1024,1)} von ${nf(s.total_kb/1024,1)} MB</span></div>`;return s;}
function histRow(m){return `<div class="net" data-id="${m.id}"><span><b>${esc(m.note||m.eserial||"?")}</b> <span class="mono">${esc(m.model||"")}</span><br>
  <span class="hint" style="margin:0">${fdt(m.ts)}${m.loc?" · 📍 "+esc(m.loc):""}${m.comment?" · "+esc(m.comment):""}</span></span>
  <span style="text-align:right"><b class="${m.health>=80?"good":m.health>=60?"watch":"weak"}">${m.health??"–"}</b><br>
  <span class="bars">${m.synced?"✓ übernommen":"neu"}</span></span></div>`;}
async function histLoad(reset){
  if(reset){hNext=0;hItems=[];}
  // newest first: page through all ids once (ascending), then show reversed
  let after=hNext,guard=0;const page=[];
  do{const r=await j("/api/history?after="+after+"&max=100&filter=all");if(r.ok===false)break;page.push(...r.items);after=r.next;guard++;}while(after&&guard<40);
  hItems=page.reverse();
  $("#hlist").innerHTML=hItems.length?hItems.map(histRow).join(""):'<p class="hint">Noch keine Messungen gespeichert.</p>';
  $$("#hlist .net").forEach(n=>n.onclick=()=>histView(n.dataset.id));}
async function histView(id){const r=await j("/api/history/item?id="+id);if(r.ok===false)return;
  const m=r.meta;render(r.scan,fdt(m.ts));const res=$("#result").innerHTML;$("#result").innerHTML="";
  $("#hview").innerHTML=`<div class="card"><h2>Messung #${m.id} · ${fdt(m.ts)}${m.loc?" · "+esc(m.loc):""}</h2>${m.comment?`<p>${esc(m.comment)}</p>`:""}
    <button class="btn" id="hdel">Diese Messung löschen</button></div>`+res;
  $("#hdel").onclick=async()=>{if(!confirm("Messung #"+m.id+" löschen?"))return;await fetch("/api/history/delete",{method:"POST",body:new URLSearchParams({id:m.id})});
    $("#hview").innerHTML="";histStats();histLoad(true);};
  $("#hview").scrollIntoView({behavior:"smooth"});}
$("#hexport").onclick=async()=>{const b=$("#hexport");b.disabled=true;const recs=[];
  try{for(let i=0;i<hItems.length;i++){b.textContent="Exportiere "+(i+1)+"/"+hItems.length+" …";const r=await j("/api/history/item?id="+hItems[i].id);if(r.meta)recs.push(r);}
    const blob=new Blob([JSON.stringify({format:"m18-bridge-export",version:1,device:INFO.host,exported:new Date().toISOString(),records:recs})],{type:"application/json"});
    const a=document.createElement("a");a.href=URL.createObjectURL(blob);a.download="m18-bruecke-"+new Date().toISOString().slice(0,10)+".json";a.click();}
  finally{b.disabled=false;b.textContent="Alle als JSON exportieren";}};
$("#hclear").onclick=async()=>{if(!confirm("Alle bereits in die PC-Datenbank übernommenen Messungen von der Brücke löschen?"))return;
  const r=await j("/api/history/clear",{method:"POST"});alert(r.deleted+" Messungen gelöscht");histStats();histLoad(true);};
/* ---------- Passwort ---------- */
$("#passbtn").onclick=async()=>{const a=$("#newpass").value,b=$("#newpass2").value;
  if(a!==b){alert("Die Passwörter stimmen nicht überein");return;}
  const r=await fetch("/api/password",{method:"POST",body:new URLSearchParams({pass:a})});const e=await r.json().catch(()=>({}));
  if(!r.ok){alert("Fehler: "+(e.error||r.status));return;}
  alert(a?"Passwort gesetzt. Der Browser fragt gleich danach (Benutzer „m18“).":"Passwortschutz ausgeschaltet.");$("#newpass").value=$("#newpass2").value="";location.reload();};
/* Energiesparen */
function sleepInit(){if(INFO.autoscan!=null)$("#autoscan").checked=!!INFO.autoscan;$("#autoscan").closest(".card").hidden=INFO.autoscan==null;
  if(INFO.sleep_min==null)return;$("#sleepmin").value=String(INFO.sleep_min);
  if(![...$("#sleepmin").options].some(o=>o.value==String(INFO.sleep_min))){const o=document.createElement("option");o.value=o.textContent=INFO.sleep_min;$("#sleepmin").appendChild(o);$("#sleepmin").value=String(INFO.sleep_min);}
  $("#sleepstate").innerHTML=INFO.sleep_min?`<p class="hint" style="margin:0 0 6px">Schläft in ca. ${Math.ceil(INFO.sleep_in_s/60)} min, wenn niemand die Brücke benutzt.</p>`:"";}
$("#autoscan").onchange=async()=>{const r=await fetch("/api/power",{method:"POST",body:new URLSearchParams({autoscan:$("#autoscan").checked?"1":"0"})});
  if(!r.ok)alert("Fehler");devInfo();};
$("#sleepsave").onclick=async()=>{const r=await fetch("/api/power",{method:"POST",body:new URLSearchParams({sleep_min:$("#sleepmin").value})});
  alert(r.ok?"Gespeichert":"Fehler");devInfo();};
/* LED */
function ledPinValue(){const v=$("#ledpin").value;return v=="custom"?$("#ledcustom").value:v;}
function ledInit(){if(INFO.led_pin==null)return;const p=String(INFO.led_pin);
  if([...$("#ledpin").options].some(o=>o.value==p))$("#ledpin").value=p;else{$("#ledpin").value="custom";$("#ledcustom").hidden=false;$("#ledcustom").value=p;}
  $("#ledbright").value=INFO.led_brightness;}
$("#ledpin").onchange=()=>{$("#ledcustom").hidden=$("#ledpin").value!="custom";};
$("#ledtest").onclick=()=>fetch("/api/led/test",{method:"POST",body:new URLSearchParams({pin:ledPinValue()})});
$("#ledsave").onclick=async()=>{const r=await fetch("/api/led",{method:"POST",body:new URLSearchParams({pin:ledPinValue(),brightness:$("#ledbright").value})});
  const e=await r.json().catch(()=>({}));alert(r.ok?"LED-Einstellung gespeichert":"Fehler: "+(e.error||r.status));};
$("#ledbright").onchange=()=>fetch("/api/led",{method:"POST",body:new URLSearchParams({brightness:$("#ledbright").value})});
/* Firmware update */
$("#fwbtn").onclick=()=>{const f=$("#fwfile").files[0];if(!f){alert("Bitte zuerst die .bin-Datei wählen");return;}
  if(!confirm("Firmware "+f.name+" ("+Math.round(f.size/1024)+" KB) aufspielen? Das Gerät startet danach neu."))return;
  const x=new XMLHttpRequest(),fd=new FormData(),pg=$("#fwprog");fd.append("firmware",f,f.name);pg.hidden=false;
  x.upload.onprogress=e=>{if(e.lengthComputable)pg.firstChild.style.width=(e.loaded/e.total*100)+"%";};
  x.onload=()=>{let r={};try{r=JSON.parse(x.responseText);}catch(e){}
    $("#fwres").innerHTML=r.ok?'<div class="box ok">✓ Update erfolgreich – Gerät startet neu. Seite in ca. 15 s neu laden.</div>'
      :`<div class="box err">Update fehlgeschlagen: ${esc(r.error||x.status)}</div>`;};
  x.onerror=()=>{$("#fwres").innerHTML='<div class="box err">Verbindung abgebrochen.</div>';};
  x.open("POST","/api/update");x.send(fd);};
$("#cmdbtn").onclick=async()=>{const p=$("#cmdres");p.hidden=false;p.textContent="…";p.textContent=await cmd($("#cmd").value);};
$("#logref").onclick=logLoad;$("#logwarn").onchange=logLoad;
$("#logclr").onclick=async()=>{if(!confirm("Protokoll der Brücke löschen?"))return;const r=await fetch("/api/log/clear",{method:"POST"});
  if(!r.ok){const e=await r.json().catch(()=>({}));alert(e.error||"Fehler");}logLoad();};

try{$("#loc").value=localStorage.getItem("m18.loc")||"";}catch(e){}

/* ---------- Cloud (Supabase): Konto, Flotte mit Gruppen, Hochladen, Brücke verknüpfen ---------- */
const SB={url:"https://seccxaldsjhukavoilnm.supabase.co",key:"sb_publishable_KSiLpnnPHzgOvS3cTPnl_A_OVknKkj1",
  app:"https://akkuscan.app/app/"};
const ls={get(k){try{return JSON.parse(localStorage.getItem(k));}catch(e){return null;}},
  set(k,v){try{v==null?localStorage.removeItem(k):localStorage.setItem(k,JSON.stringify(v));}catch(e){}}};
let SESS=ls.get("m18.sb.sess"),ORG=ls.get("m18.sb.org"),CMSG="",RECOVERY=false,ISADMIN=null;   /* RECOVERY: opened from a password mail */
async function sbRaw(path,opt={}){const h={apikey:SB.key,"Content-Type":"application/json"};if(opt.token)h.Authorization="Bearer "+opt.token;
  let r;try{r=await fetch(SB.url+path,{method:opt.method||"GET",headers:h,body:opt.body?JSON.stringify(opt.body):undefined});}
  catch(e){throw new Error("Keine Internetverbindung");}
  const t=await r.text();let d=null;try{d=t?JSON.parse(t):null;}catch(e){d=t;}
  if(!r.ok)throw new Error(sbErr(d)||("HTTP "+r.status));return d;}
function sbErr(d){const m=d&&(d.msg||d.message||d.error_description||d.error);if(!m)return"";
  const de={"Invalid login credentials":"E-Mail oder Passwort falsch","Email not confirmed":"E-Mail-Adresse noch nicht bestätigt – bitte den Link in der Mail öffnen",
    "User already registered":"Für diese E-Mail gibt es schon ein Konto","email rate limit exceeded":"Zu viele E-Mails – bitte später nochmal versuchen"};
  for(const k in de)if(String(m).indexOf(k)>=0)return de[k];return String(m);}
function setSess(d){ISADMIN=null;SESS=d?{at:d.access_token,rt:d.refresh_token,exp:Date.now()/1000+(+d.expires_in||3600)-60,
    email:(d.user&&d.user.email)||(SESS&&SESS.email)||""}:null;ls.set("m18.sb.sess",SESS);if(!d){ORG=null;ls.set("m18.sb.org",null);}}
async function sbToken(){if(!SESS)return null;if(Date.now()/1000<SESS.exp)return SESS.at;
  try{setSess(await sbRaw("/auth/v1/token?grant_type=refresh_token",{method:"POST",body:{refresh_token:SESS.rt}}));return SESS.at;}
  catch(e){if(e.message!="Keine Internetverbindung")setSess(null);throw e;}}
async function sb(path,opt={}){const token=await sbToken();if(!token)throw new Error("Nicht angemeldet");return sbRaw(path,{...opt,token});}
async function sbOrg(){if(ORG)return ORG;const o=await sb("/rest/v1/orgs?select=id,name&order=created_at&limit=1");ORG=o[0]||null;ls.set("m18.sb.org",ORG);return ORG;}
function cq(){return ls.get("m18.sb.queue")||[];}
function cloudBadge(){const n=cq().length,e=$("#qcount");if(e){e.hidden=!n;e.textContent=n?"↑"+n:"";}acctRender();}
async function cloudAfterRead(d,meta){if(!d||!d.ok||!d.mem)return;const q=cq();q.push({scan:d,meta,src:window.M18_BLE?"app-ble":"app-wlan"});
  ls.set("m18.sb.queue",q.slice(-200));cloudBadge();if(SESS)cloudFlush();}
let FLUSHING=null;                     /* one upload run at a time – two parallel runs could drop a queued read-out */
function cloudFlush(){return FLUSHING||(FLUSHING=cloudFlushRun().finally(()=>{FLUSHING=null;}));}
async function cloudFlushRun(){let q=cq(),sent=0;if(!SESS||!q.length){cloudBadge();return sent;}
  try{const org=await sbOrg();if(!org)throw new Error("keine Firma gefunden");
    while(q.length){const it=q[0];const r=await sb("/rest/v1/rpc/app_ingest",{method:"POST",body:{p_org:org.id,p_payload:{scan:it.scan,meta:it.meta},p_source:it.src}});
      if(!r||(!r.ok&&!/gültige/.test(r.error||"")))throw new Error((r&&r.error)||"Fehler");q.shift();ls.set("m18.sb.queue",q);sent++;}
    CMSG="";}catch(e){CMSG="Noch nicht hochgeladen: "+e.message+" – wird später erneut versucht.";}
  cloudBadge();if($("#tab-cloud")&&!$("#tab-cloud").hidden)cloudHead();return sent;}
function cloudInit(){
  const h=new URLSearchParams(location.hash.replace(/^#/,""));          /* link from a confirmation / password mail */
  if(h.get("access_token")){setSess({access_token:h.get("access_token"),refresh_token:h.get("refresh_token"),expires_in:h.get("expires_in")});
    history.replaceState(null,"",location.pathname+location.search);
    RECOVERY=h.get("type")=="recovery";
    if(!RECOVERY)CMSG=h.get("type")=="signup"?"E-Mail-Adresse bestätigt – willkommen! Du bist jetzt angemeldet.":"";
    sb("/auth/v1/user").then(u=>{SESS.email=u.email;ls.set("m18.sb.sess",SESS);
      if(RECOVERY){const e=$("#cnpmail");if(e)e.textContent=u.email;}else cloudHead();}).catch(()=>{});
    setTimeout(()=>tab("cloud"),300);}
  else if(h.get("error")||h.get("error_description")){const d=(h.get("error_code")||"")+" "+(h.get("error_description")||"");
    history.replaceState(null,"",location.pathname+location.search);
    const expired=/expired|invalid|otp/i.test(d);
    CMSG=expired?"Dieser Link ist abgelaufen oder wurde schon benutzt. Bitte hier einfach einen neuen anfordern."
                :"Das hat leider nicht geklappt ("+(h.get("error_description")||h.get("error"))+"). Bitte nochmal versuchen.";
    setTimeout(()=>{tab("cloud");if(!SESS)cloudLogin(expired?"reset":"login");},200);}
  else if(location.hash=="#konto"||location.hash=="#registrieren"){const reg=location.hash=="#registrieren";   /* links from akkuscan.app */
    history.replaceState(null,"",location.pathname+location.search);
    setTimeout(()=>{tab("cloud");if(!SESS&&reg)cloudLogin("signup");},200);}
  cloudBadge();setTimeout(cloudFlush,1500);setInterval(cloudFlush,120000);addEventListener("online",cloudFlush);}
function cbox(html){$("#cloudbox").innerHTML=html;}
function cloudHead(){acctRender();if(!SESS){cloudLogin();return;}if(RECOVERY){if(!$("#cnp"))cloudPwForm();return;}
  cbox(CMSG?`<div class="box info" style="margin:0 0 14px;display:flex;gap:10px;align-items:flex-start"><span style="flex:1">${esc(CMSG)}</span><a href="#" id="cmsgx" style="color:inherit;text-decoration:none">✕</a></div>`:"");
  if($("#cmsgx"))$("#cmsgx").onclick=e=>{e.preventDefault();CMSG="";cloudHead();};
  if(!ORG)sbOrg().then(()=>acctRender()).catch(()=>{});}
/* Account top right, like on any website: "Anmelden" when logged out, otherwise a round button with a menu. */
function acctRender(){const a=$("#acct");if(!a)return;
  if(!SESS||RECOVERY){a.innerHTML=SESS?"":'<button class="btn" id="alogin">Anmelden</button>';
    if($("#alogin"))$("#alogin").onclick=()=>{CMSG="";tab("cloud");cloudLogin("login");setTimeout(()=>{const m=$("#cmail");if(m)m.focus();},60);};return;}
  if($("#amenu"))return;                                       /* do not close an open menu */
  const n=cq().length,e=SESS.email||"";
  a.innerHTML=`<button class="abtn" id="abtn" aria-haspopup="true" aria-label="Konto">${n?`<span class="adot">↑${n}</span>`:""}<span class="av">${esc((e[0]||"?").toUpperCase())}</span><span class="nm">${esc(ORG?ORG.name:e)}</span></button>`;
  $("#abtn").onclick=ev=>{ev.stopPropagation();acctMenu();};}
function acctMenu(){if($("#amenu")){$("#amenu").remove();return;}const n=cq().length,e=SESS.email||"";
  $("#acct").insertAdjacentHTML("beforeend",`<div class="amenu" id="amenu" role="menu"><div class="who"><span class="av">${esc((e[0]||"?").toUpperCase())}</span>
      <span style="min-width:0"><b>${esc(e)}</b><span>${esc(ORG?ORG.name:"")}</span></span></div>
    <div class="row"><span>Warten auf Upload</span><span>${n?n+" Messung"+(n>1?"en":""):"nichts – alles hochgeladen"}</span></div>
    ${n?'<button class="btn primary" id="cqsend">Jetzt hochladen</button>':""}
    <button class="btn" id="aflotte">Meine Flotte</button><a class="btn" id="aadmin" href="https://akkuscan.app/admin/" target="_blank" rel="noopener" hidden>Admin-Bereich</a>
    <button class="btn" id="clogout">Abmelden</button>
    <button class="btn" id="cdel" style="color:var(--crit)">Konto löschen</button></div>`);
  const close=()=>{const m=$("#amenu");if(m)m.remove();document.removeEventListener("click",outside);acctRender();};
  const showAdmin=()=>{const l=$("#aadmin");if(l)l.hidden=!ISADMIN;};showAdmin();
  if(ISADMIN==null)sb("/rest/v1/rpc/is_admin",{method:"POST",body:{}}).then(v=>{ISADMIN=v===true;showAdmin();}).catch(()=>{});
  const outside=ev=>{if(!ev.target.closest("#amenu"))close();};setTimeout(()=>document.addEventListener("click",outside),0);
  if($("#cqsend"))$("#cqsend").onclick=async()=>{$("#cqsend").disabled=true;await cloudFlush();close();cloudView();};
  $("#aflotte").onclick=()=>{close();tab("cloud");};
  $("#clogout").onclick=async()=>{close();try{await sbRaw("/auth/v1/logout",{method:"POST",token:SESS.at});}catch(x){}setSess(null);cloudView();acctRender();};
  $("#cdel").onclick=async()=>{close();if(!confirm("Konto und alle Daten deiner Firma in der Cloud endgültig löschen?"))return;
    if(!confirm("Wirklich? Das lässt sich nicht rückgängig machen."))return;
    try{await sb("/rest/v1/rpc/delete_my_account",{method:"POST",body:{}});setSess(null);ls.set("m18.sb.queue",null);cloudView();acctRender();}
    catch(x){alert("Löschen fehlgeschlagen: "+x.message);}};}
function cloudLogin(mode){mode=mode||"login";
  const f=mode=="signup"?`<label>Firma / Name</label><input id="cfirm" maxlength="100" placeholder="z. B. Elektro Huber">`:"";
  cbox(`<div class="card"><h2>${mode=="signup"?"Konto anlegen":mode=="reset"?"Passwort vergessen":"Anmelden"}</h2>
    <p class="hint" style="margin-top:0">Mit einem Konto landen alle Messungen in der Cloud – von jedem Handy, jeder Brücke und dem PC an einem Ort.
      Ohne Internet (z. B. im Einrichtungs-WLAN der Brücke) werden Messungen gemerkt und später hochgeladen.</p>
    ${f}<label>E-Mail</label><input id="cmail" type="email" autocomplete="email" value="${esc(ls.get("m18.sb.mail")||"")}">
    ${mode=="reset"?"":`<label>Passwort</label><input id="cpw" type="password" autocomplete="${mode=="signup"?"new-password":"current-password"}">`}
    ${mode=="signup"?'<label>Passwort wiederholen</label><input id="cpw2" type="password" autocomplete="new-password"><p class="hint">Mindestens 8 Zeichen.</p>':""}
    <button class="btn primary big" id="cgo" style="margin-top:14px">${mode=="signup"?"Konto anlegen":mode=="reset"?"Link zum Zurücksetzen senden":"Anmelden"}</button>
    <div id="cmsg">${CMSG?`<div class="box info">${esc(CMSG)}</div>`:""}</div>
    ${mode=="login"?`<div style="border-top:1px solid var(--line);margin-top:18px;padding-top:14px;text-align:center">
      <div class="hint" style="margin:0 0 8px">Noch kein Konto?</div>
      <button class="btn big" data-m="signup" style="font-weight:650">Neues Konto anlegen</button></div>`
     :`<div style="border-top:1px solid var(--line);margin-top:18px;padding-top:14px;text-align:center">
      <button class="btn big" data-m="login" style="font-weight:650">${mode=="signup"?"Ich habe schon ein Konto – Anmelden":"Zurück zum Anmelden"}</button></div>`}
    ${mode!="reset"?'<p class="hint" style="margin-top:12px;text-align:center"><a href="#" data-m="reset" style="color:inherit">Passwort vergessen?</a></p>':""}</div>`);
  $$("#cloudbox [data-m]").forEach(a=>a.onclick=e=>{e.preventDefault();CMSG="";cloudLogin(a.dataset.m);});
  const msg=(t,ok)=>$("#cmsg").innerHTML=`<div class="box ${ok?"ok":"err"}">${esc(t)}</div>`;
  $("#cgo").onclick=async()=>{const mail=$("#cmail").value.trim();ls.set("m18.sb.mail",mail);if(!mail){msg("Bitte E-Mail eingeben");return;}
    const b=$("#cgo");b.disabled=true;
    try{if(mode=="login"){setSess(await sbRaw("/auth/v1/token?grant_type=password",{method:"POST",body:{email:mail,password:$("#cpw").value}}));
        CMSG="";await sbOrg().catch(()=>{});await cloudFlush();cloudView();return;}
      if(mode=="signup"){if($("#cpw").value.length<8){msg("Passwort: mindestens 8 Zeichen");return;}
        if($("#cpw").value!=$("#cpw2").value){msg("Passwörter stimmen nicht überein");return;}
        const r=await sbRaw("/auth/v1/signup?redirect_to="+encodeURIComponent(SB.app),{method:"POST",
          body:{email:mail,password:$("#cpw").value,data:{org_name:$("#cfirm").value.trim()}}});
        if(r&&r.access_token){setSess(r);cloudView();return;}
        CMSG="Fast fertig: Wir haben dir eine E-Mail an "+mail+" geschickt. Bitte den Link darin öffnen, danach hier anmelden.";cloudLogin("login");return;}
      await sbRaw("/auth/v1/recover?redirect_to="+encodeURIComponent(SB.app),{method:"POST",body:{email:mail}});
      msg("Wenn es ein Konto für diese Adresse gibt, kommt gleich eine E-Mail mit einem Link zum Zurücksetzen.",true);}
    catch(e){msg(e.message);}finally{b.disabled=false;}};}
/* "Set a new password" – shown when the page was opened from a password-reset mail, before anything else. */
function cloudPwForm(){cbox(`<div class="card"><h2>Neues Passwort festlegen</h2>
    <p class="hint" style="margin-top:0">Für <b id="cnpmail">${esc((SESS&&SESS.email)||"dein Konto")}</b>. Danach bist du gleich angemeldet.</p>
    <label>Neues Passwort</label><input id="cnp" type="password" autocomplete="new-password">
    <label>Neues Passwort wiederholen</label><input id="cnp2" type="password" autocomplete="new-password">
    <p class="hint">Mindestens 8 Zeichen.</p>
    <button class="btn primary big" id="cnpgo" style="margin-top:10px">Passwort speichern</button><div id="cnpmsg"></div></div>`);
  setTimeout(()=>{const i=$("#cnp");if(i)i.focus();},50);
  const err=t=>$("#cnpmsg").innerHTML=`<div class="box err">${esc(t)}</div>`;
  $("#cnpgo").onclick=async()=>{const p=$("#cnp").value;
    if(p.length<8){err("Das Passwort braucht mindestens 8 Zeichen.");return;}
    if(p!=$("#cnp2").value){err("Die beiden Passwörter stimmen nicht überein.");return;}
    const b=$("#cnpgo");b.disabled=true;
    try{await sb("/auth/v1/user",{method:"PUT",body:{password:p}});RECOVERY=false;CMSG="Dein Passwort wurde geändert. Du bist jetzt angemeldet.";cloudView();}
    catch(e){err(/different from the old|same/i.test(e.message)?"Das neue Passwort muss sich vom alten unterscheiden.":
      /expired|invalid|jwt/i.test(e.message)?"Der Link ist abgelaufen. Bitte unter „Passwort vergessen?“ einen neuen anfordern.":e.message);}
    finally{b.disabled=false;}};}
const fdt2=s=>s?new Date(s).toLocaleString("de-DE",{dateStyle:"short",timeStyle:"short"}):"–";
const SRCN={"app-ble":"App (Bluetooth)","app-wlan":"App (WLAN)",bridge:"Brücke",pc:"PC"};
/* ---- Flotte: batteries in coloured groups ("Firmenbus 1", "Büro" …), moved by drag & drop or in the battery sheet */
const GCOL=["#e1251b","#9e1118","#ff7a00","#ffb000","#f2f2f2","#a9adb3","#4a4d53","#111214"];
const ink=c=>{const m=/^#?([0-9a-f]{6})$/i.exec(c||"");if(!m)return"#fff";const v=parseInt(m[1],16),l=(.299*(v>>16)+.587*(v>>8&255)+.114*(v&255))/255;return l>.62?"#111214":"#fff";};
let FLEET={groups:[],bats:[]},FQ="";const OPEN=ls.get("m18.fleet.open")||{};
/* Symbols: groups (van, car, office …) as coloured tiles; batteries as a pack by build (compact/XC/HO/FORGE) with capacity. */
const GICON = {
  folder: ["Ordner", '<path d="M3 7.5A2 2 0 0 1 5 5.5h4l2 2h8a2 2 0 0 1 2 2V17a2 2 0 0 1-2 2H5a2 2 0 0 1-2-2z"/>'],
  van: ["Bus / Transporter", '<path d="M2.5 16.5V8a2 2 0 0 1 2-2H14l4.5 4.5h1A2 2 0 0 1 21.5 12.5v4h-1.7"/><path d="M14 6v4.5h4.5"/><path d="M2.5 11h8"/><circle cx="7" cy="17" r="2"/><circle cx="17" cy="17" r="2"/><path d="M9 17h6"/>'],
  car: ["Auto", '<path d="M3 16.5v-4L5.6 8h10.2l3.4 4.5h.8a1.5 1.5 0 0 1 1.5 1.5v2.5h-1.6"/><path d="M3 12.5h16.2"/><path d="M10.6 8v4.5"/><circle cx="7" cy="17" r="2"/><circle cx="17" cy="17" r="2"/><path d="M9 17h6M3 16.5h2"/>'],
  truck: ["LKW", '<path d="M2.5 16.5V5.5h11v11"/><path d="M13.5 9h4l3.5 3.8v3.7h-1.5"/><circle cx="6.5" cy="17" r="2"/><circle cx="17" cy="17" r="2"/><path d="M8.5 17H15M2.5 16.5h2"/>'],
  trailer: ["Anhänger", '<rect x="3" y="6.5" width="14" height="9" rx="1.5"/><path d="M17 13.5h4.5"/><circle cx="10" cy="17.5" r="2"/><path d="M6 10h8"/>'],
  office: ["Büro", '<path d="M4.5 20.5V5a1 1 0 0 1 1-1h8a1 1 0 0 1 1 1v15.5"/><path d="M14.5 9.5h4a1 1 0 0 1 1 1v10"/><path d="M2.5 20.5h19"/><path d="M8 8h3.5M8 11.5h3.5M8 15h3.5"/><path d="M9 20.5v-2.5h1.5v2.5"/>'],
  workshop: ["Werkstatt", '<path d="M14.6 3.6a4.4 4.4 0 0 0-4.9 6l-6 6a1.9 1.9 0 0 0 2.7 2.7l6-6a4.4 4.4 0 0 0 6-4.9l-2.6 2.6-2.4-.5-.5-2.4z"/>'],
  warehouse: ["Lager", '<path d="M3 20.5V9.2L12 4l9 5.2v11.3"/><path d="M6.5 20.5V12h11v8.5"/><path d="M6.5 15h11M6.5 18h11"/>'],
  site: ["Baustelle", '<path d="M10 4h4l4.2 15H5.8z"/><path d="M8.2 10.5h7.6M7 15h10"/><path d="M3 19.5h18"/>'],
  home: ["Zuhause", '<path d="M3.5 11 12 4.5l8.5 6.5"/><path d="M5.5 9.7v10.3h13V9.7"/><path d="M10 20v-5.5h4V20"/>'],
  toolbox: ["Werkzeugkoffer", '<rect x="3" y="8" width="18" height="11.5" rx="2"/><path d="M9 8V6a1 1 0 0 1 1-1h4a1 1 0 0 1 1 1v2"/><path d="M3 13.5h18"/><path d="M9.5 12v3M14.5 12v3"/>'],
  charge: ["Ladestation", '<path d="M13 3 6.5 13H11l-1 8 6.5-10H12z"/>'],
  person: ["Mitarbeiter", '<circle cx="12" cy="8" r="3.8"/><path d="M4.5 20.5c1.3-3.8 4.2-5.8 7.5-5.8s6.2 2 7.5 5.8"/>'],
  repair: ["Defekt / Prüfen", '<path d="M12 4.2 21 19.5H3z"/><path d="M12 10v4.5"/><circle cx="12" cy="17" r=".6" fill="currentColor"/>'],
  inbox: ["Ohne Gruppe", '<path d="M3 13.5 5.8 6h12.4l2.8 7.5V19a1.5 1.5 0 0 1-1.5 1.5h-15A1.5 1.5 0 0 1 3 19z"/><path d="M3 13.5h5l1.3 2.2h5.4l1.3-2.2h5"/>']
};
const gIcon = (k, size) => `<svg viewBox="0 0 24 24" width="${size || 24}" height="${size || 24}" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true">${(GICON[k] || GICON.folder)[1]}</svg>`;

function batKind(b) {
  const m = String(b.model || ""); let cap = b.capacity_ah != null ? +b.capacity_ah : null;
  if (cap == null) { const x = m.match(/(\d+(?:[.,]\d+)?)\s*Ah/i); if (x) cap = +x[1].replace(",", "."); }
  const type = /forge/i.test(m) ? "FORGE" : /\bHO\b|high.?output/i.test(m) ? "HO" : /\bXC\b/i.test(m) ? "XC" : /\bCP\b/i.test(m) ? "CP"
    : cap == null ? "" : cap <= 3 ? "CP" : cap <= 6 ? "XC" : "HO";
  return { cap: cap != null ? (Math.round(cap * 10) / 10).toString().replace(".", ",") : "?", type };
}
function batIcon(b) {
  const k = batKind(b), T = { CP: ["#a9adb3", "#111214", 30], XC: ["#e1251b", "#fff", 38], HO: ["#ff7a00", "#111214", 46], FORGE: ["#0b0b0c", "#ff7a00", 44], "": ["#a9adb3", "#111214", 38] }[k.type];
  const [ac, tc, h] = T, y = 54 - h, uid = "g" + Math.random().toString(36).slice(2, 8), small = k.cap.length > 2, f = k.type == "FORGE";
  return `<svg class="bi" viewBox="0 0 44 56" aria-hidden="true"><defs><linearGradient id="${uid}" x1="0" y1="0" x2="0" y2="1">
      <stop offset="0" stop-color="${f ? "#2a2b2e" : "#3d4046"}"/><stop offset="1" stop-color="${f ? "#0f0f10" : "#1c1e21"}"/></linearGradient></defs>
    <rect x="11" y="${y - 5}" width="22" height="7" rx="2" fill="#26282c" stroke="#55595f" stroke-width="1"/>
    <rect x="15" y="${y - 3.2}" width="14" height="2" rx="1" fill="${f ? "#ff7a00" : "#e1251b"}"/>
    <rect x="3.5" y="${y}" width="37" height="${h}" rx="6.5" fill="url(#${uid})" stroke="${f ? "#ff7a00" : "#55595f"}" stroke-width="${f ? 1.4 : 1}"/>
    <rect x="3.5" y="${y + h - 7}" width="37" height="7" rx="3" fill="${ac}"/><rect x="3.5" y="${y + h - 9}" width="37" height="3" fill="${ac}"/>
    ${f ? `<rect x="3.5" y="${y + h - 9.6}" width="37" height="1.2" fill="#ff7a00"/>` : ""}
    <text x="22" y="${y + h - 13 - (h > 34 ? 4 : 0)}" text-anchor="middle" font-family="system-ui,sans-serif" font-weight="800" font-size="${small ? 12 : 15}" fill="#fff">${k.cap}<tspan font-size="${small ? 7 : 8.5}" font-weight="700" dx="0.5">Ah</tspan></text>
    ${k.type ? `<text x="22" y="${y + h - 2.1}" text-anchor="middle" font-family="system-ui,sans-serif" font-weight="800" font-size="${f ? 5.6 : 6.2}" letter-spacing=".6" fill="${tc}">${k.type}</text>` : ""}</svg>`;
}
/* battery types for setting an unknown one by hand (label on the battery) */
const BTYPES=[["1.5Ah CP",1.5],["2Ah CP",2],["3Ah XC",3],["4Ah XC",4],["5Ah XC",5],["6Ah XC",6],["9Ah HD",9],["3Ah HO",3],["5.5Ah HO",5.5],["6Ah HO",6],
  ["8Ah HO",8],["12Ah HO",12],["6Ah Forge",6],["8Ah Forge",8],["12Ah Forge",12]];
const GKEYS=["folder","van","car","truck","trailer","office","workshop","warehouse","site","home","toolbox","charge","person","repair"];
function guessIcon(n){n=String(n||"").toLowerCase();
  return /bus|transporter|sprinter|kasten|van/.test(n)?"van":/lkw|truck|laster/.test(n)?"truck":/anhänger|haenger|hänger/.test(n)?"trailer":/auto|pkw|wagen|kfz/.test(n)?"car"
    :/büro|buero|office/.test(n)?"office":/werkstatt|halle/.test(n)?"workshop":/lager|regal|depot/.test(n)?"warehouse":/baustelle|projekt|kunde/.test(n)?"site"
    :/zuhause|privat|home|haus/.test(n)?"home":/koffer|kiste|box/.test(n)?"toolbox":/lade|laden|station/.test(n)?"charge":/defekt|prüf|pruef|reparatur|kaputt|aussortiert/.test(n)?"repair"
    :/mitarbeiter|monteur|kollege|team/.test(n)?"person":null;}
const gTile=(icon,col,sz)=>`<span class="gtile" style="background:${esc(col)};color:${ink(col)}">${gIcon(icon,sz||22)}</span>`;
function gSum(list){const n={crit:0,weak:0,watch:0};list.forEach(b=>{if(n[b.last_status]!=null)n[b.last_status]++;});
  return [["crit","kritisch"],["weak","schwach"],["watch","beobachten"]].filter(x=>n[x[0]]).map(x=>`<span class="gchip ${x[0]}">${n[x[0]]} ${x[1]}</span>`).join("");}
const batName=b=>b.name?`<b>${esc(b.name)}</b>`:`<b class="noname">Ohne Namen · ${esc(b.model||b.eserial)}</b>`;
function batRow(b){return `<div class="bat" data-b="${b.id}"><span class="h" title="Ziehen">⠿</span>${batIcon(b)}
  <span class="t">${batName(b)}<span>${b.location?esc(b.location)+" · ":""}${b.last_measured_at?fdt2(b.last_measured_at):"noch nie gemessen"} · ${b.readings} Messung${b.readings==1?"":"en"}</span></span>
  <span class="badge ${b.last_status||"unknown"}">${b.last_health!=null?b.last_health:"–"}</span></div>`;}
async function cloudView(){cloudHead();const v=$("#cloudview");if(!SESS||RECOVERY){v.innerHTML="";return;}
  if(!v.innerHTML)v.innerHTML='<div class="card"><p class="hint" style="margin:0">Flotte wird geladen …</p></div>';
  try{const [gs,bs]=await Promise.all([sb("/rest/v1/battery_groups?select=id,org_id,name,color,icon,sort&order=sort,created_at"),
      sb("/rest/v1/battery_overview?select=*&order=name.asc.nullslast,last_measured_at.desc.nullslast")]);
    FLEET={groups:gs,bats:bs};fleetRender();}
  catch(e){v.innerHTML=`<div class="card"><div class="box err">${esc(e.message)}</div></div>`;}}
function fleetRender(){const v=$("#cloudview"),{groups,bats}=FLEET,q=FQ.trim().toLowerCase();
  const hit=b=>!q||[b.name,b.eserial,b.model,b.location,b.comment].join(" ").toLowerCase().includes(q);
  const sec=g=>{const id=g?g.id:"none",list=bats.filter(b=>(b.group_id||"none")==id&&hit(b)),open=OPEN[id]!==false,col=g?g.color:"#4a4d53";
    if(q&&!list.length)return"";
    const ed=g?` data-ge="${g.id}" title="Name, Symbol und Farbe ändern"`:"";
    return `<div class="grp${open?"":" closed"}" data-g="${id}" style="--gc:${esc(col)}"><div class="ghd" data-tog="${id}">
      <span class="gsym"${ed}>${gTile(g?g.icon||"folder":"inbox",col)}</span>
      <span class="gtxt"><span class="gname"${ed}><b>${esc(g?g.name:"Ohne Gruppe")}</b>${g?'<span class="pen">✎</span>':""}</span>
        <span class="gsub"><span class="n">${list.length} Akku${list.length==1?"":"s"}</span>${gSum(list)}</span></span>
      <span class="chev">${open?"▾":"▸"}</span></div>
      <div class="gbody">${list.map(batRow).join("")||`<p class="hint" style="margin:2px 4px 6px">${g?"Leer – Akkus am Griff ⠿ hierher ziehen.":"Alle Akkus sind einer Gruppe zugeordnet."}</p>`}</div></div>`;};
  const loose=bats.some(b=>!b.group_id);
  v.innerHTML=`<div class="card" style="padding:12px"><div class="fleetbar"><input id="fq" type="search" placeholder="Suchen: Name, Seriennummer, Standort …" value="${esc(FQ)}">
      <button class="btn primary" id="gnew">+ Gruppe</button></div>
      <p class="hint" style="margin:6px 2px 0">${bats.length} Akku${bats.length==1?"":"s"} in ${groups.length} Gruppe${groups.length==1?"":"n"}. Akku am Griff <b>⠿</b> auf eine Gruppe ziehen. Gruppe bearbeiten: Symbol oder Namen antippen.</p></div>
    ${bats.length?"":'<div class="card"><p class="hint" style="margin:0">Noch keine Akkus. Nach dem nächsten Auslesen erscheinen sie hier.</p></div>'}
    ${loose?sec(null):""}${groups.map(sec).join("")}${loose?"":sec(null)}`;
  $("#fq").oninput=e=>{FQ=e.target.value;const pos=e.target.selectionStart;fleetRender();const i=$("#fq");i.focus();try{i.setSelectionRange(pos,pos);}catch(x){}};
  $("#gnew").onclick=()=>groupForm(null);
  $$("#cloudview [data-tog]").forEach(h=>h.onclick=e=>{if(e.target.closest("[data-ge]"))return;const id=h.dataset.tog;OPEN[id]=OPEN[id]===false;ls.set("m18.fleet.open",OPEN);fleetRender();});
  $$("#cloudview [data-ge]").forEach(bt=>bt.onclick=()=>groupForm(groups.find(g=>g.id==bt.dataset.ge)));
  $$("#cloudview .bat").forEach(n=>n.onclick=e=>{if(e.target.closest(".h"))return;batSheet(n.dataset.b);});
  fleetDrag();}
function groupForm(g){let col=g?g.color:GCOL[FLEET.groups.length%GCOL.length],icon=g?g.icon||"folder":"folder",picked=!!g;
  sheet(`<div class="shd" id="gform"><span id="gprev">${gTile(icon,col,24)}</span><span style="min-width:0"><b>${g?"Gruppe bearbeiten":"Neue Gruppe"}</b></span>
      <button class="btn" id="gx">Schließen</button></div><div class="card"><label style="margin-top:0">Name</label>
    <input id="gname" maxlength="60" placeholder="z. B. Firmenbus 1, Büro, Lager" value="${esc(g?g.name:"")}">
    <label>Symbol</label><div class="gicons">${GKEYS.map(k=>`<button type="button" class="gic${k==icon?" on":""}" data-i="${k}" title="${esc(GICON[k][0])}">${gTile(k,col,20)}<span>${esc(GICON[k][0])}</span></button>`).join("")}</div>
    <label>Farbe</label><div class="swatches">${GCOL.map(c=>`<span class="sw${c==col?" on":""}" data-c="${c}" style="background:${c}"></span>`).join("")}</div>
    <div style="display:flex;gap:8px;flex-wrap:wrap;margin-top:14px"><button class="btn primary" id="gsave">${g?"Speichern":"Gruppe anlegen"}</button>
      <button class="btn" id="gcancel">Abbrechen</button>${g?'<button class="btn" id="gdel" style="margin-left:auto;color:var(--crit)">Gruppe löschen</button>':""}</div>
    <div id="gmsg"></div></div>`);
  const paint=()=>{$$("#sheet .gtile").forEach(t=>{t.style.background=col;t.style.color=ink(col);});$$("#sheet .gic").forEach(x=>x.classList.toggle("on",x.dataset.i==icon));$("#gprev").innerHTML=gTile(icon,col,24);};
  $$("#sheet .sw").forEach(sw=>sw.onclick=()=>{col=sw.dataset.c;$$("#sheet .sw").forEach(x=>x.classList.toggle("on",x==sw));paint();});
  $$("#sheet .gic").forEach(b=>b.onclick=()=>{icon=b.dataset.i;picked=true;paint();});
  const gi=$("#gname");gi.oninput=()=>{if(picked)return;const k=guessIcon(gi.value);if(k&&k!=icon){icon=k;paint();}};if(!g)gi.focus();
  $("#gx").onclick=sheetClose;
  const err=t=>$("#gmsg").innerHTML=`<div class="box err">${esc(t)}</div>`;
  $("#gcancel").onclick=sheetClose;
  $("#gsave").onclick=async()=>{const name=gi.value.trim();if(!name){err("Bitte einen Namen eingeben.");return;}$("#gsave").disabled=true;
    try{if(g)await sb(`/rest/v1/battery_groups?id=eq.${g.id}`,{method:"PATCH",body:{name,color:col,icon}});
      else{const org=await sbOrg();await sb("/rest/v1/battery_groups",{method:"POST",body:{org_id:org.id,name,color:col,icon,sort:FLEET.groups.length}});}
      sheetClose();cloudView();}catch(e){err(e.message);$("#gsave").disabled=false;}};
  gi.onkeydown=e=>{if(e.key=="Enter")$("#gsave").click();};
  if(g)$("#gdel").onclick=async()=>{const n=FLEET.bats.filter(b=>b.group_id==g.id).length;
    if(!confirm(`Gruppe „${g.name}“ löschen?`+(n?`\n\nDie ${n} Akku${n==1?"":"s"} darin bleiben erhalten und landen unter „Ohne Gruppe“.`:"")))return;
    try{await sb(`/rest/v1/battery_groups?id=eq.${g.id}`,{method:"DELETE"});sheetClose();cloudView();}catch(e){err(e.message);}};}
/* Drag & drop with pointer events – works with mouse and finger (the grip ⠿ keeps normal scrolling everywhere else). */
function fleetDrag(){$$("#cloudview .bat .h").forEach(h=>h.onpointerdown=e=>{if(e.button>0)return;e.preventDefault();
  const row=h.closest(".bat"),id=row.dataset.b,r=row.getBoundingClientRect(),gh=row.cloneNode(true);
  gh.classList.add("ghost");gh.style.width=r.width+"px";gh.style.left=r.left+"px";gh.style.top=r.top+"px";document.body.appendChild(gh);
  row.classList.add("dragging");const dx=e.clientX-r.left,dy=e.clientY-r.top;let over=null,y=e.clientY,raf=0;
  try{h.setPointerCapture(e.pointerId);}catch(x){}
  const tick=()=>{if(y<70)scrollBy(0,-14);else if(y>innerHeight-70)scrollBy(0,14);raf=requestAnimationFrame(tick);};raf=requestAnimationFrame(tick);
  h.onpointermove=ev=>{y=ev.clientY;gh.style.left=(ev.clientX-dx)+"px";gh.style.top=(ev.clientY-dy)+"px";
    const el=document.elementFromPoint(ev.clientX,ev.clientY),g=el&&el.closest("#cloudview .grp");
    if(g!==over){if(over)over.classList.remove("drop");over=g;if(over)over.classList.add("drop");}};
  h.onpointerup=h.onpointercancel=async()=>{cancelAnimationFrame(raf);h.onpointermove=h.onpointerup=h.onpointercancel=null;gh.remove();row.classList.remove("dragging");
    if(over){over.classList.remove("drop");await fleetMove(id,over.dataset.g=="none"?null:over.dataset.g);}};});}
async function fleetMove(id,gid){const b=FLEET.bats.find(x=>x.id==id);if(!b||(b.group_id||null)==gid)return;
  const old=b.group_id;b.group_id=gid;if(gid)OPEN[gid]=true;fleetRender();
  try{await sb(`/rest/v1/batteries?id=eq.${id}`,{method:"PATCH",body:{group_id:gid}});}
  catch(e){b.group_id=old;fleetRender();alert("Verschieben fehlgeschlagen: "+e.message);}}
/* Battery sheet: name, group, location and note can be changed any time; every read-out with editable location/comment. */
function sheet(html){$("#sheetin").innerHTML=html;$("#sheet").hidden=false;document.body.style.overflow="hidden";}
function sheetClose(){$("#sheet").hidden=true;document.body.style.overflow="";}
$("#sheet").onclick=e=>{if(e.target.id=="sheet")sheetClose();};
/* Battery sheet: overview and health trend first, then the read-outs; name, group, type, location and note behind "⋯". */
const STLN={good:"Gut",watch:"Beobachten",weak:"Schwach",crit:"Kritisch",unknown:"Unbekannt"};
function trendText(rs){const pts=rs.filter(r=>r.health!=null);if(pts.length<2)return {cls:"",t:"Erst eine Messung – der Verlauf entsteht mit jeder weiteren Messung."};
  const a=pts[0],z=pts[pts.length-1],d=z.health-a.health,days=(new Date(z.measured_at)-new Date(a.measured_at))/864e5,mon=Math.max(1,Math.round(days/30.4));
  const span=days<45?Math.max(1,Math.round(days))+" Tag"+(Math.round(days)==1?"":"en"):mon+" Monat"+(mon==1?"":"en");
  if(d<=-3){const perY=days>=30?d/(days/365):null;let t=`Hat in ${span} <b>${-d} Punkte</b> verloren`+(perY!=null?` (≈ ${Math.round(-perY)} pro Jahr)`:"")+".";
    const nx=z.health>=75?[75,"Beobachten"]:z.health>=50?[50,"Schwach"]:z.health>=35?[35,"Kritisch"]:null;
    if(perY&&perY<0&&nx){const m=Math.max(1,Math.round((z.health-nx[0])/(-perY)*12));
      if(m<=60)t+=` Bei diesem Tempo in ca. <b>${m<24?m+" Monat"+(m==1?"":"en"):Math.round(m/12)+" Jahren"}</b> im Bereich „${nx[1]}“ (unter ${nx[0]}).`;}
    return {cls:d<=-10?"crit":"watch",t};}
  if(d>=3)return {cls:"good",t:`In ${span} um ${d} Punkte besser – meist Messschwankung (z. B. Temperatur, Ladezustand).`};
  return {cls:"good",t:`Stabil: in ${span} praktisch unverändert (${d>0?"+":""}${d} Punkte).`};}
function trendChart(el,rs){const pts=rs.filter(r=>r.health!=null);const W=Math.max(260,el.clientWidth||320),H=170,L=30,R=78,T=12,B=24;
  if(!pts.length){el.innerHTML="";return;}
  const t=pts.map(r=>new Date(r.measured_at).getTime()),t0=Math.min(...t),t1=Math.max(...t),span=t1-t0||1;
  const X=i=>pts.length==1?L+(W-L-R)/2:L+(t[i]-t0)/span*(W-L-R),Y=v=>T+(100-v)/100*(H-T-B);
  const zone=(hi,lo,c,lab)=>`<rect x="${L}" y="${Y(hi)}" width="${W-L-R}" height="${Y(lo)-Y(hi)}" fill="var(--${c})" fill-opacity=".07"/>
    <text x="${W-R+8}" y="${(Y(hi)+Y(lo))/2+3.5}" font-size="10.5" font-weight="600" fill="var(--${c})">${lab}</text>`;
  const refs=zone(100,75,"good","Gut")+zone(75,50,"watch","Beobachten")+zone(50,35,"weak","Schwach")+zone(35,0,"crit","Kritisch");
  const grid=[0,25,50,75,100].map(v=>`<line x1="${L}" x2="${W-R}" y1="${Y(v)}" y2="${Y(v)}" stroke="var(--line)" stroke-width="1"/>
    <text x="${L-6}" y="${Y(v)+3.5}" text-anchor="end" font-size="10" fill="var(--faint)">${v}</text>`).join("");
  const line=pts.length>1?`<polyline fill="none" stroke="var(--text)" stroke-opacity=".85" stroke-width="2" stroke-linejoin="round" stroke-linecap="round" points="${pts.map((r,i)=>X(i).toFixed(1)+","+Y(r.health).toFixed(1)).join(" ")}"/>`:"";
  const dots=pts.map((r,i)=>`<circle cx="${X(i)}" cy="${Y(r.health)}" r="4.5" fill="var(--${r.status||"muted"})" stroke="var(--panel)" stroke-width="2"/>
    <circle cx="${X(i)}" cy="${Y(r.health)}" r="15" fill="transparent" data-i="${i}" style="cursor:pointer"/>`).join("");
  const dfmt=x=>new Date(x).toLocaleDateString("de-DE",{day:"2-digit",month:"2-digit",year:"2-digit"});
  el.innerHTML=`<svg width="${W}" height="${H}" viewBox="0 0 ${W} ${H}" role="img" aria-label="Zustand im Verlauf">${refs}${grid}${line}${dots}
    <text x="${L}" y="${H-6}" font-size="10" fill="var(--faint)">${dfmt(t0)}</text>${pts.length>1?`<text x="${W-R}" y="${H-6}" text-anchor="end" font-size="10" fill="var(--faint)">${dfmt(t1)}</text>`:""}</svg>
    <div class="ttip" hidden></div>`;
  const tip=el.querySelector(".ttip");
  el.querySelectorAll("[data-i]").forEach(c=>{const show=()=>{const r=pts[+c.dataset.i];
      tip.innerHTML=`<b>${r.health}</b> · ${esc(STLN[r.status]||"")}<br>${fdt2(r.measured_at)}`;tip.hidden=false;
      const x=+c.getAttribute("cx"),y=+c.getAttribute("cy");tip.style.left=Math.min(W-tip.offsetWidth-2,Math.max(0,x-tip.offsetWidth/2))+"px";tip.style.top=Math.max(0,y-tip.offsetHeight-12)+"px";};
    c.onpointerenter=show;c.onclick=show;c.onpointerleave=()=>{tip.hidden=true;};});}
async function batSheet(id){const b=FLEET.bats.find(x=>x.id==id);if(!b)return;
  const unknownType=/^unbekannt/i.test(b.model||"")||b.capacity_ah==null;
  sheet(`<div class="shd">${batIcon(b)}<span style="min-width:0;flex:1">${batName(b)}<span class="hint">${esc(b.model||"")} · Seriennr. ${esc(b.eserial)}</span></span>
      <span class="shtools"><button class="btn icon" id="bmore" aria-label="Bearbeiten" title="Bearbeiten">⋯</button><button class="btn icon" id="shx" aria-label="Schließen" title="Schließen">✕</button></span></div>
    <div class="bmenu" id="bmenu" hidden><button class="btn" id="bedit">✎ Name &amp; Details bearbeiten</button><button class="btn" id="blast">Letzte Messung im Detail</button></div>
    <div class="card" id="bform" hidden><h2>Bearbeiten</h2><div class="two"><div><label style="margin-top:0">Name</label><input id="bn" maxlength="60" placeholder="z. B. Bus 1 – Akku 3" value="${esc(b.name||"")}"></div>
      <div><label style="margin-top:0">Gruppe</label><select id="bg"><option value="">Ohne Gruppe</option>${FLEET.groups.map(g=>`<option value="${g.id}" ${g.id==b.group_id?"selected":""}>${esc(g.name)}</option>`).join("")}</select></div></div>
      ${unknownType?`<label>Akku-Typ <span class="warn">– unbekannt, bitte vom Etikett ablesen</span></label>
        <select id="bt"><option value="">nicht festgelegt</option>${BTYPES.map(t=>`<option value="${esc(t[0])}|${t[1]}">${esc(t[0])}</option>`).join("")}</select>`:""}
      <label>Standort</label><input id="bl" maxlength="60" placeholder="z. B. Transporter 1, Halle 2" value="${esc(b.location||"")}">
      <label>Notiz</label><textarea id="bc" rows="2" maxlength="500" placeholder="z. B. gekauft 2023, Gehäuse gerissen">${esc(b.comment||"")}</textarea>
      <div style="display:flex;gap:8px;margin-top:12px;align-items:center"><button class="btn primary" id="bsave">Speichern</button><button class="btn" id="bcancel">Abbrechen</button><span class="hint" id="bmsg" style="margin:0"></span></div></div>
    ${unknownType?'<div class="box info" style="margin:0 0 14px">Akku-Typ unbekannt – über <b>⋯ → Bearbeiten</b> vom Etikett ablesen und eintragen, dann stimmen Kapazität und Zyklen.</div>':""}
    <div class="card" id="bover"><h2>Übersicht</h2><p class="hint" style="margin:0">Lade …</p></div>
    <div class="card"><h2>Zustand im Verlauf</h2><div class="tchart" id="btrend"></div><p class="trend" id="btxt"></p></div>
    <div class="card"><h2>Messungen</h2><div id="brs"><p class="hint" style="margin:0">Lade …</p></div></div><div id="cread"></div>`);
  $("#shx").onclick=sheetClose;
  const menu=$("#bmenu");$("#bmore").onclick=e=>{e.stopPropagation();menu.hidden=!menu.hidden;};
  const openForm=()=>{menu.hidden=true;$("#bform").hidden=false;$("#bn").focus();$("#bform").scrollIntoView({behavior:"smooth",block:"nearest"});};
  $("#bedit").onclick=openForm;$("#bcancel").onclick=()=>{$("#bform").hidden=true;};
  $("#bsave").onclick=async()=>{$("#bsave").disabled=true;const body={name:$("#bn").value.trim()||null,group_id:$("#bg").value||null,location:$("#bl").value.trim()||null,comment:$("#bc").value.trim()||null};
    if($("#bt")&&$("#bt").value){const [m,ah]=$("#bt").value.split("|");body.model=m;body.capacity_ah=+ah;}
    try{await sb(`/rest/v1/batteries?id=eq.${id}`,{method:"PATCH",body});Object.assign(b,body);fleetRender();batSheet(id);}
    catch(e){$("#bmsg").textContent="Fehler: "+e.message;$("#bsave").disabled=false;}};
  let rs=[];
  try{rs=await sb(`/rest/v1/readings?battery_id=eq.${id}&select=id,measured_at,health,status,source,location,comment,imbalance_mv,cycles,pack_v&order=measured_at.desc&limit=200`);}
  catch(e){$("#brs").innerHTML=`<div class="box err">${esc(e.message)}</div>`;$("#bover").innerHTML="";return;}
  const asc=rs.slice().reverse(),z=rs[0]||{},a=asc[0]||{},tr=trendText(asc),hs=asc.filter(r=>r.health!=null);
  const d=hs.length>1?hs[hs.length-1].health-hs[0].health:null,imb=z.imbalance_mv!=null?z.imbalance_mv:null;
  $("#blast").onclick=()=>{menu.hidden=true;if(z.id)cloudReading(z.id);};
  $("#bover").innerHTML=`<h2>Übersicht</h2>${rs.length?`<div class="bov">
      <div class="bhero">${gauge(z.health,z.status||"unknown")}<span><span class="badge ${z.status||"unknown"}">${esc(STLN[z.status]||"Unbekannt")}</span>
        <span class="hint" style="display:block;margin-top:6px">zuletzt ${fdt2(z.measured_at)}${z.location?" · "+esc(z.location):""}</span></span></div>
      <div class="bstats">
        <div class="stat"><div class="k">Veränderung</div><div class="v ${d==null?"":d<=-10?"crit":d<=-3?"watch":"good"}">${d==null?"–":(d>0?"+":"")+d}<small> Pkt.</small></div></div>
        <div class="stat"><div class="k">Vollzyklen</div><div class="v">${z.cycles!=null?Math.round(z.cycles):"–"}</div></div>
        <div class="stat"><div class="k">Zell-Spreizung</div><div class="v ${imb==null?"":imb>80?"crit":imb>40?"watch":""}">${imb!=null?imb:"–"}<small> mV</small></div></div>
        <div class="stat"><div class="k">Messungen</div><div class="v">${rs.length}</div></div></div></div>
      <p class="trend ${tr.cls}" style="margin-top:12px">${tr.t}</p>`:'<p class="hint" style="margin:0">Noch keine Messungen.</p>'}`;
  $("#btxt").innerHTML=hs.length>1?`Erste Messung ${fdt2(a.measured_at)}: <b>${hs[0].health}</b> · letzte: <b>${hs[hs.length-1].health}</b>`:"";
  trendChart($("#btrend"),asc);
  $("#brs").innerHTML=rs.length?`<div class="mlist">${rs.map(r=>`<div class="mrow" data-r="${r.id}"><span class="badge ${r.status||"unknown"}">${r.health!=null?r.health:"–"}</span>
      <span class="mt">${fdt2(r.measured_at)}<span class="hint"> · ${esc(SRCN[r.source]||r.source)}${r.location?" · "+esc(r.location):""}${r.comment?" · "+esc(r.comment):""}</span></span><span class="chev">›</span></div>`).join("")}</div>`
    :'<p class="hint" style="margin:0">Noch keine Messungen.</p>';
  $$("#brs [data-r]").forEach(n=>n.onclick=()=>cloudReading(n.dataset.r));}
async function cloudReading(id){const el=$("#cread");el.innerHTML='<p class="hint">Lade …</p>';
  try{const r=(await sb(`/rest/v1/readings?id=eq.${id}&select=scan,measured_at,location,comment,source`))[0];
    const prev=$("#result").innerHTML;render(r.scan,fdt2(r.measured_at));const html=$("#result").innerHTML;$("#result").innerHTML=prev;
    el.innerHTML=`<div class="card"><h2>Messung vom ${fdt2(r.measured_at)}</h2><p class="hint" style="margin-top:0">Quelle: ${esc(SRCN[r.source]||r.source)}</p>
      <div class="two"><div><label>Standort</label><input id="rl" maxlength="60" value="${esc(r.location||"")}"></div>
        <div><label>Kommentar</label><input id="rc" maxlength="200" value="${esc(r.comment||"")}"></div></div>
      <button class="btn" id="rsave" style="margin-top:10px">Speichern</button> <span class="hint" id="rmsg"></span></div>`+html;
    $("#rsave").onclick=async()=>{$("#rsave").disabled=true;const body={location:$("#rl").value.trim()||null,comment:$("#rc").value.trim()||null};
      try{await sb(`/rest/v1/readings?id=eq.${id}`,{method:"PATCH",body});$("#rmsg").textContent="✓ Gespeichert";
        const row=$(`#brs [data-r="${id}"] .mt`);if(row)row.innerHTML=`${fdt2(r.measured_at)}<span class="hint"> · ${esc(SRCN[r.source]||r.source)}${body.location?" · "+esc(body.location):""}${body.comment?" · "+esc(body.comment):""}</span>`;}
      catch(e){$("#rmsg").textContent="Fehler: "+e.message;}finally{$("#rsave").disabled=false;}};
    el.scrollIntoView({behavior:"smooth"});}
  catch(e){el.innerHTML=`<div class="box err">${esc(e.message)}</div>`;}}
/* Link this bridge to the account: the bridge then uploads its stored read-outs itself when it has internet. */
async function cloudLinkLoad(){const el=$("#cloudlink");if(!el)return;let st;
  try{st=await j("/api/cloud");}catch(e){el.innerHTML='<p class="hint" style="margin-top:0">Firmware zu alt für die Cloud (ab 1.12).</p>';return;}
  const last=st.last_ok?new Date(st.last_ok*1000).toLocaleString("de-DE",{dateStyle:"short",timeStyle:"short"}):"noch nie";
  el.innerHTML=st.configured?`<div class="row"><span>Verknüpft</span><span>${esc(st.host)}</span></div>
      <div class="row"><span>Warten auf Upload</span><span>${st.pending}</span></div><div class="row"><span>Zuletzt hochgeladen</span><span>${last}</span></div>
      <div class="row"><span>Internet</span><span>${st.online?"ja (WLAN)":"nein – lädt hoch, sobald die Brücke im WLAN mit Internet ist"}</span></div>
      ${st.error?`<div class="box err">${esc(st.error)}</div>`:""}
      <div style="display:flex;gap:8px;flex-wrap:wrap;margin-top:10px"><button class="btn" id="clsync">Jetzt hochladen</button><button class="btn" id="cloff">Verknüpfung lösen</button></div><div id="clmsg"></div>`
    :`<p class="hint" style="margin-top:0">Verknüpfte Brücken laden ihre Messungen selbst in die Cloud, sobald sie im WLAN Internet haben – auch ohne Handy.</p>
      ${SESS?'<button class="btn primary" id="cllink">Mit meinem Konto verknüpfen</button>':'<p class="hint">Dazu zuerst im Tab <b>Flotte</b> anmelden.</p>'}<div id="clmsg"></div>`;
  const msg=(t,ok)=>$("#clmsg").innerHTML=`<div class="box ${ok?"ok":"err"}">${esc(t)}</div>`;
  const post=async(body)=>{const r=await fetch("/api/cloud",{method:"POST",body:new URLSearchParams(body)});const d=await r.json().catch(()=>({}));
    if(!r.ok)throw new Error(d.error||("Fehler "+r.status));return d;};
  if($("#clsync"))$("#clsync").onclick=async()=>{try{await post({action:"sync"});msg("Hochladen angestoßen.",true);setTimeout(cloudLinkLoad,4000);}catch(e){msg(e.message);}};
  if($("#cloff"))$("#cloff").onclick=async()=>{if(!confirm("Verknüpfung dieser Brücke lösen?"))return;try{await post({action:"off"});cloudLinkLoad();}catch(e){msg(e.message);}};
  if($("#cllink"))$("#cllink").onclick=async()=>{$("#cllink").disabled=true;
    try{const org=await sbOrg();const i=await info()||INFO;
      const r=await sb("/rest/v1/rpc/bridge_register",{method:"POST",body:{p_org:org.id,p_name:i.ble||i.ap||i.host,p_mac:i.mac}});
      if(!r.ok)throw new Error(r.error);
      await post({action:"link",url:SB.url,key:SB.key,token:r.token});msg("Verknüpft – die Brücke lädt ab jetzt selbst hoch.",true);setTimeout(cloudLinkLoad,1500);}
    catch(e){msg(e.message);}finally{if($("#cllink"))$("#cllink").disabled=false;}};}
let started=false;
async function start(){await info();
  if(!(await autoCheck())){try{const d=await j("/api/last");if(d&&d.eserial!==undefined){render(d,"zuletzt");markSeen(d.scan_id);}}catch(e){}
    if(!window.M18_BLE&&INFO&&INFO.wifi!="sta")tab("wlan");}
  if(!started){started=true;setInterval(async()=>{const t=$("nav button.on").dataset.tab;await info();autoCheck();if(t=="wlan")wifiState();},3000);}}
cloudInit();
window.M18_START=start;                 /* the Bluetooth app (akkuscan.app/app/) calls start() once connected */
if(!window.M18_BLE)start();
</script></body></html>)HTML";
