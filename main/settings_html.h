// settings_html.h — Einstellungen, gegliedert in 4 Tabs (Grow · Klima · Geräte · System).
// QUELLE fürs Build-Skript gzip_dashboard.py: setzt ui_common.css/.js an den Marken
// COMMON_CSS / COMMON_JS ein und erzeugt daraus webui_html_gz.h (SETTINGS_GZ). Diese Datei
// wird NICHT direkt von C eingebunden.
#pragma once

static const char SETTINGS_HTML[] = R"HTML(<!doctype html>
<html lang="de"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<meta name="theme-color" content="#090c0a">
<title>iHub-Pro · Einstellungen</title>
<script>try{if(localStorage.getItem('ihub_lang')==='en'){var s=document.createElement('script');s.src='/i18n.js?v=4';s.defer=true;document.head.appendChild(s);}}catch(e){}</script>
<style>
/*%COMMON_CSS%*/
body{padding-bottom:96px}
.card{padding:6px 16px}
.card.pad{padding:16px}
.card>small{display:block;padding:10px 0}
/* Formularzeile: Bezeichnung links, Eingabe + Hinweis rechts (Handy: untereinander) */
.row{display:grid;grid-template-columns:230px 1fr;gap:4px 16px;align-items:center;padding:10px 0;border-bottom:1px solid var(--bd)}
.row:last-child{border-bottom:0}
.row>label{font-weight:500}
.ctl{display:flex;align-items:center;gap:8px;flex-wrap:wrap;min-width:0}
.ctl small{flex-basis:100%}
@media(max-width:640px){.row{grid-template-columns:1fr}}
input.n{width:84px;text-align:center}
input.w{width:260px}
select.w{width:260px}
/* Tabellen */
.tw{overflow-x:auto;margin:0 -16px;padding:0 16px}
table{width:100%;border-collapse:collapse;font-size:13px}
th,td{padding:7px 5px;text-align:center;border-bottom:1px solid var(--bd);white-space:nowrap}
tr:last-child td{border-bottom:0}
th{color:var(--mut);font-weight:600;font-size:11px;text-transform:uppercase;letter-spacing:.05em}
td:first-child,th:first-child{text-align:left;font-weight:500;padding-left:0}
td input:not([type=checkbox]){width:66px;text-align:center;padding:5px 4px}
td input[type=time]{width:104px}
td select{padding:5px 6px}
.dotc{display:inline-block;width:9px;height:9px;border-radius:50%;margin-right:6px;vertical-align:middle}
.trow-dry td{color:var(--mut)}
tr.today td{background:rgba(63,185,80,.1)}
/* Unter-Tabs (Stadien-Profile) */
.stabs{display:inline-flex;gap:2px;margin:10px 0;background:var(--bg);border:1px solid var(--bd2);border-radius:999px;padding:3px;flex-wrap:wrap}
.stab{background:transparent;border:0;color:var(--mut);border-radius:999px;padding:5px 14px;cursor:pointer;font-size:13px;font-weight:600}
.stab.active{background:var(--s3);color:var(--fg)}
.gpch{padding:12px 0}
.gpch+.gpch{border-top:1px solid var(--bd2)}
.gphead{display:flex;align-items:center;gap:10px;flex-wrap:wrap;margin-bottom:4px}
.gphead b{font-size:15px}
/* Speichern-Leiste (immer sichtbar) */
.savebar{position:fixed;left:0;right:0;bottom:0;z-index:35;display:flex;justify-content:center;pointer-events:none;padding:12px 16px calc(12px + env(safe-area-inset-bottom))}
.savebar>div{pointer-events:auto;display:flex;align-items:center;gap:14px;background:rgba(29,37,32,.96);backdrop-filter:blur(12px);-webkit-backdrop-filter:blur(12px);
 border:1px solid var(--bd2);border-radius:999px;padding:7px 8px 7px 18px;box-shadow:0 10px 30px rgba(0,0,0,.55)}
#dirty{font-size:13px;color:var(--mut)}
#dirty.on{color:var(--amb)}
@media(max-width:760px){.savebar{bottom:calc(60px + env(safe-area-inset-bottom));padding-bottom:10px}body{padding-bottom:150px}}
</style></head><body>

<header class="bar">
  <a class="brand" href="/"><svg class="logoleaf"><use href="#leaf"/></svg>
   <div><h1>MARS<span class="g">HYDRO</span> <span class="sub">iHub-Pro</span></h1><span class="byline">by THB</span></div></a>
  <nav id="nav"></nav>
</header>

<div class="alarm hide" id="loaderr">⚠ <span>Einstellungen konnten nicht geladen werden.</span> <button class="btn gray sm" onclick="location.reload()">Erneut versuchen</button></div>

<!-- ═════════════ GROW ═════════════ -->
<section data-tab="grow">
<h3>Kammern — Profil &amp; Klimasensor je Kammer</h3>
<div class="card">
<div class="tw"><table id="cham"><thead><tr><th>Kammer</th><th style="text-align:left">🎯 Aktuelles Stadium</th><th>Klimasensor</th><th>BLE-Gerät (nur bei BLE)</th></tr></thead><tbody></tbody></table></div>
<small>Sensor-Quelle: <b>Sensor-Bus-TH3in1</b> (Haupt-Buchse) · <b>Fan-Bus-TH3in1</b> (Lüfter-Buchse) · <b>BLE</b> = ThermoPro TP357 (Gerät rechts wählen). Jede Kammer regelt eigenständig. Das <b>Stadium</b> wirkt sofort (wie im Dashboard) und bestimmt Klima, Licht, Alarme und Düngung — die Werte dazu stehen unten in den <b>Stadien-Profilen</b>. Bei aktivem Grow-Plan folgt „— Plan" dem Plan.</small>
</div>

<h3>Grow-Plan — zeitgesteuerte Phasenabfolge</h3>
<div class="card" id="gpcard"></div>
<small style="display:block;margin:-6px 2px 0">Ist der Plan aktiv und ein Grow-Start gesetzt, wechselt das Profil automatisch nach den Tagen (manuelle Profilwahl pausiert). Nach Plan-Ende bleibt die letzte Phase. Tipp: 1 Woche = 7 Tage. Jeder Schritt ist ein Stadium; dessen Profil (Klima, Licht, Alarme, Düngung) gilt dann automatisch.</small>

<h3>Stadien-Profile</h3>
<div class="card">
<div class="stabs">
<button class="stab active" onclick="showStTab('klima',this)">🌡 Klima</button>
<button class="stab" onclick="showStTab('licht',this)">💡 Licht</button>
<button class="stab" onclick="showStTab('alarm',this)">⚠ Alarme</button>
<button class="stab" onclick="showStTab('hydro',this)">💧 Hydro &amp; Coco</button>
<button class="stab" onclick="showStTab('erde',this)">🌱 Erde</button>
</div>
<div id="stab-klima">
<div class="tw"><table id="tacT"><thead></thead><tbody></tbody></table></div>
<small>Sollwerte der Klimaregelung je Stadium. <b>CO₂ Tag</b> = CO₂ nur während der Lichtphase dosieren. CO₂ 0 = kein CO₂.</small>
</div>
<div id="stab-licht" style="display:none">
<div class="tw"><table id="tlT"><thead></thead><tbody></tbody></table></div>
<small><b>Licht an</b> = Uhrzeit (Stunde) Licht-AN, <b>Licht h</b> = Stunden pro Tag. Rampe = Sonnenauf-/-untergang (0 = aus). PPFD-Regelung und DLI-Ziel greifen nur in der Kammer mit PAR-Sensor. Ist im Grow-Plan der Autoflower-Modus an, gelten dessen Lichtzeiten statt Licht h / Licht an.</small>
</div>
<div id="stab-alarm" style="display:none">
<div class="tw"><table id="talT"><thead></thead><tbody></tbody></table></div>
<small>Alarm-Schwellen je Stadium: Temperatur in °C, Feuchte in %, CO₂ in ppm. 0 = Alarm aus.</small>
</div>
<div id="stab-hydro" style="display:none">
<div class="tw"><table id="taT0"><thead><tr><th>Stadium</th><th>Grow</th><th>Micro</th><th>Bloom</th><th title="Reifung = Final Part · Spülen = Flash Clean">Extra</th><th>EC von</th><th>EC bis</th></tr></thead><tbody></tbody></table></div>
<small>Dosierung in ml/L. „Extra": Reifung = Final Part, Spülen = Flash Clean. Hydro &amp; Coco teilen sich eine Tabelle, Erde hat eigene Werte. Medium &amp; Ansatz-Liter im Grow-Plan.</small>
</div>
<div id="stab-erde" style="display:none">
<div class="tw"><table id="taT1"><thead><tr><th>Stadium</th><th>Grow</th><th>Micro</th><th>Bloom</th><th title="Reifung = Final Part · Spülen = Flash Clean">Extra</th><th>EC von</th><th>EC bis</th></tr></thead><tbody></tbody></table></div>
<small>Dosierung in ml/L. „Extra": Reifung = Final Part, Spülen = Flash Clean. Hydro &amp; Coco teilen sich eine Tabelle, Erde hat eigene Werte. Medium &amp; Ansatz-Liter im Grow-Plan.</small>
</div>
<div class="row" style="border-top:1px solid var(--bd)"><label>pH von / bis</label><div class="ctl"><input class="n" id="ta_phlo" type="number" step="0.1"> <input class="n" id="ta_phhi" type="number" step="0.1"> <small>Ziel-pH der Nährlösung (alle Stadien)</small></div></div>
</div>
</section>

<!-- ═════════════ KLIMA ═════════════ -->
<section data-tab="klima" class="hide">
<h3>Abluft &amp; Klimaanlage</h3>
<div class="card">
<div class="row"><label>Abluft Grundlast %</label><div class="ctl"><input class="n" id="g_fb"> <small>RS-485-Inline-Fan Dauerzug (Geruch/Aktivkohle)</small></div></div>
<div class="row"><label>Abluft Maximal %</label><div class="ctl"><input class="n" id="g_fm"> <small>Drehzahl bei Hitze/Schimmel</small></div></div>
<div class="row"><label>Lüfter Mindestlaufzeit</label><div class="ctl"><input class="n" id="g_fan"> <small>Sekunden — Anti-Takt-Sperre Abluft</small></div></div>
<div class="row"><label>Klimaanlage in Kammer</label><div class="ctl"><select id="g_acch"><option value="0">Kammer A</option><option value="1">Kammer B</option><option value="-1">keine AC</option></select> <small>Nur diese Kammer fordert die Klima an und drosselt bei AC-Betrieb ihre Abluft</small></div></div>
<div class="row"><label>Klimaanlage-Verzögerung min</label><div class="ctl"><input class="n" id="g_acd"> <small>Abluft läuft so lange erfolglos gegen Kühl-/Trocknungsbedarf → erst dann AC anfordern. 0 = sofort</small></div></div>
</div>

<h3>Dachboden / Quellluft — Free-Cooling-Referenz</h3>
<div class="card">
<div class="row"><label>Sensor-Quelle</label><div class="ctl"><select class="w" id="atsrc" data-csrc="2"></select></div></div>
<div class="row"><label>BLE-Gerät (bei BLE)</label><div class="ctl"><select class="w" id="atmac" data-cmac="2"></select></div></div>
<small>Vergleicht die Quellluft mit der Kammer: ist sie kühler bzw. (absolut) trockener → es wird gelüftet, sonst Klimaanlage angefordert.</small>
</div>

<h3>Alarme &amp; Sicherheit — global</h3>
<div class="card">
<div class="row"><label>Buzzer aktiv</label><div class="ctl"><input type="checkbox" id="g_buz"> <small>akustischer Alarm an/aus</small></div></div>
<div class="row"><label>Alarm-Wiederholung</label><div class="ctl"><input class="n" id="g_rep"> <small>Sekunden zwischen Buzzer-Tönen bei Daueralarm</small></div></div>
<div class="row"><label>Sensor-Ausfall-Alarm</label><div class="ctl"><input type="checkbox" id="g_sens"> <small>Alarm wenn Klimasensor nicht antwortet</small></div></div>
<div class="row"><label>Übertemp → Lampen drosseln</label><div class="ctl"><input type="checkbox" id="g_ldim"> <small>bei Übertemp-Alarm auf 50%</small></div></div>
<div class="row"><label>Übertemp → Abluft erzwingen</label><div class="ctl"><input type="checkbox" id="g_lfan"></div></div>
</div>

<h3>Wasserwerte-Alarme (RDWC)</h3>
<div class="card">
<div class="row"><label>Alarme aktiv</label><div class="ctl"><input type="checkbox" id="w_al_en"> <small>Warnung bei pH/Wassertemp/ORP außerhalb des Korridors. Default AUS — erst einschalten wenn echte Nährlösung läuft.</small></div></div>
<div class="row"><label>pH min / max</label><div class="ctl"><input class="n" id="w_phmin"> <input class="n" id="w_phmax"> <small>RDWC-Ziel 5,8–6,2 · 0 = diese Grenze aus</small></div></div>
<div class="row"><label>Wassertemp max / min</label><div class="ctl"><input class="n" id="w_tmax"> <input class="n" id="w_tmin"> <small>°C · Ziel 18–20 · 0 = diese Grenze aus</small></div></div>
<div class="row"><label>ORP min</label><div class="ctl"><input class="n" id="w_orpmin"> <small>mV · &lt; Wert = anaerob/Pathogen-Risiko · 0 = aus</small></div></div>
</div>

<h3>Sensor-Kalibrierung (Offsets)</h3>
<div class="card">
<div class="tw"><table><thead><tr><th>Sensor</th><th>Temp-Offset °C</th><th>rH-Offset %</th></tr></thead><tbody id="soffb"></tbody></table></div>
<small>Additive Korrektur driftender RJ12-Sensoren — wird VOR der VPD-Berechnung angewandt. Bereich ±10 °C / ±20 %.</small>
<div class="row" style="border-top:1px solid var(--bd)"><label>CO₂-Frischluft-Baseline ppm</label><div class="ctl"><input class="n" id="g_co2b"> <small>CO₂ = Sensor-Messanteil + Baseline. Frischluft-Kalibrierung: bei frischer Außenluft soll der Wert ~420 zeigen.</small></div></div>
<div class="row"><label>PAR-/PPFD-Sensor in Kammer</label><div class="ctl"><select id="g_parch"><option value="0">Kammer A</option><option value="1">Kammer B</option></select> <small>Nur dort greifen PPFD-Lichtregelung + DLI-Drossel</small></div></div>
</div>
</section>

<!-- ═════════════ GERÄTE ═════════════ -->
<section data-tab="dev" class="hide">
<h3>Geräte-Zuordnung — Steckdose → Kammer &amp; Rolle</h3>
<div class="card">
<div class="tw"><table id="asgT"><thead><tr><th>Steckdose</th><th>Kammer</th><th>Rolle</th></tr></thead><tbody></tbody></table></div>
<div class="row" style="border-top:1px solid var(--bd)"><label>Dimmer 1 (Licht)</label><div class="ctl"><select id="dimch0"></select></div></div>
<div class="row"><label>Dimmer 2 (Licht)</label><div class="ctl"><select id="dimch1"></select></div></div>
<div class="row"><label>Abluft stufenlos (RS-485)</label><div class="ctl"><select id="ifanch"></select></div></div>
<small>Jede Steckdose gehört einer Kammer (A/B) und hat eine Rolle. Die Regelung schaltet je Kammer nur ihre eigenen Geräte. „—" = keiner Kammer zugeordnet.</small>
</div>

<h3>Beleuchtung — 0-10V Polarität</h3>
<div class="card">
<div class="row"><label>Licht 1 invertiert</label><div class="ctl"><input type="checkbox" id="inv0"> <small>an = 0V hell / 10V aus</small></div></div>
<div class="row"><label>Licht 2 invertiert</label><div class="ctl"><input type="checkbox" id="inv1"> <small>an = 0V hell / 10V aus</small></div></div>
<div class="row"><label>DLI-Drossel %</label><div class="ctl"><input class="n" id="g_dlif"> <small>Helligkeit nach Erreichen des DLI-Ziels; Photoperiode läuft weiter</small></div></div>
<div class="row"><label>Lampen-Ausfall-Lux</label><div class="ctl"><input class="n" id="g_lfl"> <small>Mindest-Lux am TH3in1-Lichtsensor wenn Licht AN — sonst Lampen-Ausfall-Alarm. 0 = aus</small></div></div>
</div>

<h3>Bewässerung — Automatik</h3>
<div class="card">
<div class="row"><label>Modus</label><div class="ctl"><select id="w_mode">
<option value="0">Aus (nur manuell)</option>
<option value="1">Intervall</option>
<option value="2">Substratfeuchte</option></select></div></div>
<div class="row"><label>Gieß-Dauer</label><div class="ctl"><input class="n" id="w_dur"> <small>Sekunden pro Gießvorgang</small></div></div>
<div class="row"><label>Intervall</label><div class="ctl"><input class="n" id="w_int"> <small>Stunden zwischen Gießvorgängen (Modus Intervall)</small></div></div>
<div class="row"><label>Start unter</label><div class="ctl"><input class="n" id="w_low"> <small>% Substratfeuchte (Modus Substratfeuchte)</small></div></div>
<div class="row"><label>Mindestpause</label><div class="ctl"><input class="n" id="w_pause"> <small>Minuten zwischen Gießvorgängen (Modus Substratfeuchte)</small></div></div>
<div class="row"><label>Tageslimit</label><div class="ctl"><input class="n" id="w_maxd"> <small>max. Gießvorgänge pro Tag im Modus Substratfeuchte (0 = kein Limit) — schützt, wenn der Fühler aus dem Topf rutscht</small></div></div>
<div class="row"><label>Nur bei Licht</label><div class="ctl"><input type="checkbox" id="w_day"> <small>nur während der Lichtphase der zugeordneten Kammer gießen</small></div></div>
<div class="row"><label>⚠ Not-Abschaltung</label><div class="ctl"><input class="n" id="g_wmax"> <small>Minuten Dauerlauf-Limit (Überflutungsschutz, 0 = aus)</small></div></div>
<small>Gegossen wird über die Steckdose mit Rolle „Bewässerung". Steht sie auf MANUELL oder hat sie einen Zeitplan, pausiert die Automatik.</small>
</div>

<h3>Zeitpläne — Steckdosen</h3>
<div class="card">
<div class="tw"><table id="schedT"><thead><tr><th>Steckdose</th><th>Modus</th><th>Ein (Uhrzeit)</th><th>Aus (Uhrzeit)</th><th>Zyklus an (min)</th><th>Zyklus aus (min)</th></tr></thead><tbody></tbody></table></div>
<small>Tagesplan: täglich Ein/Aus zur Uhrzeit. Zyklus: x min an / y min aus. Priorität: <b>Manuell &gt; Zeitplan &gt; Klimaregelung/Bewässerung</b>.</small>
</div>
</section>

<!-- ═════════════ SYSTEM ═════════════ -->
<section data-tab="sys" class="hide">
<h3>System &amp; Netzwerk</h3>
<div class="card">
<div class="row"><label>Sprache / Language</label><div class="ctl"><select id="sy_lang" data-now onchange="setLang(this.value)"><option value="de">Deutsch</option><option value="en">English</option></select> <small>Stellt die Sprache des WebUI um (pro Browser gespeichert).</small></div></div>
<div class="row"><label>Hostname (mDNS)</label><div class="ctl"><input class="w" id="sy_host"> <small>Gerät erreichbar als http://&lt;name&gt;.local/ — wirkt nach Reboot</small></div></div>
<div class="row"><label>Zeitzone</label><div class="ctl"><select class="w" id="sy_tz"><option value="CET-1CEST,M3.5.0,M10.5.0/3">Mitteleuropa – Berlin/Wien/Zürich (CET/CEST)</option><option value="GMT0BST,M3.5.0/1,M10.5.0">Westeuropa – London/Lissabon (GMT/BST)</option><option value="EET-2EEST,M3.5.0/3,M10.5.0/4">Osteuropa – Athen/Helsinki (EET/EEST)</option><option value="MSK-3">Moskau (MSK, ohne Sommerzeit)</option><option value="UTC0">UTC (ohne Sommerzeit)</option><option value="EST5EDT,M3.2.0,M11.1.0">USA Ost – New York (ET)</option><option value="PST8PDT,M3.2.0,M11.1.0">USA West – Los Angeles (PT)</option></select> <small>Ortszeit für Licht-/Bewässerungs-/Steckdosen-Zeitpläne. Wirkt sofort, inkl. autom. Sommerzeit</small></div></div>
<div class="row"><label>Hotspot-Passwort</label><div class="ctl"><input class="w" id="sy_appw" readonly> <small>WLAN „iHub" für Notzugriff ohne Heimnetz — pro Gerät zufällig (nicht mehr universell)</small></div></div>
</div>

<h3>Sicherheit &amp; Login</h3>
<div class="card">
<div class="row"><label>Login-Status</label><div class="ctl"><span id="au_stat" style="color:var(--mut)"></span> <button type="button" class="btn gray sm" data-now onclick="fetch('/api/logout',{method:'POST'}).then(()=>location.href='/login')">Abmelden</button></div></div>
<div class="row"><label>Benutzername</label><div class="ctl"><input class="w" id="au_user" value="admin" autocomplete="username"></div></div>
<div class="row"><label>Neues Passwort</label><div class="ctl"><input class="w" id="au_pass" type="password" maxlength="63" placeholder="leer lassen = unverändert" autocomplete="new-password"></div></div>
<div class="row"><label>Passwort wiederholen</label><div class="ctl"><input class="w" id="au_pass2" type="password" maxlength="63" autocomplete="new-password"></div></div>
<div class="row"><label>Login deaktivieren</label><div class="ctl"><input type="checkbox" id="au_clear"> <small>Entfernt das Passwort — WebUI wieder ohne Anmeldung erreichbar.</small></div></div>
<div class="row"><label>API-Token</label><div class="ctl"><input class="w" id="mq_token" maxlength="47" placeholder="leer lassen = unverändert" autocomplete="off"> <span id="tk_stat" class="pill"></span>
 <small>Für Home Assistant / Skripte / Headless-OTA: <code>?key=&lt;Token&gt;</code> oder Header <code>Authorization: Bearer &lt;Token&gt;</code>. Login per Browser läuft über das Passwort oben.</small>
 <small>Sobald ein <b>Token</b> gesetzt ist, brauchen ALLE Steuer-/Settings-/Diagnose-Endpunkte <code>?key=&lt;Token&gt;</code> (automatisch erzwungen). Ohne Token bleibt alles offen. Dashboard fragt bei Bedarf einmalig nach dem Token.</small></div></div>
<div class="row"><label>Token entfernen</label><div class="ctl"><input type="checkbox" id="mq_token_clear"></div></div>
</div>

<h3>MQTT-Broker (Home Assistant)</h3>
<div class="card">
<div class="row"><label>Broker-URI</label><div class="ctl"><input class="w" id="mq_uri" placeholder="mqtt://homeassistant.local:1883"></div></div>
<div class="row"><label>Benutzer</label><div class="ctl"><input class="w" id="mq_user" autocomplete="off"></div></div>
<div class="row"><label>Passwort</label><div class="ctl"><input class="w" id="mq_pass" type="password" autocomplete="new-password"></div></div>
</div>

<h3>Verlauf — Flash-Sicherung</h3>
<div class="card">
<div class="row"><label>Speicher-Intervall</label><div class="ctl"><input class="n" id="g_hist"> <small>Minuten — sichert 7-Tage-Verlauf + DLI in den Flash (überlebt Reboot/Update). 0 = aus, Standard 60.</small></div></div>
</div>

<h3>Einstellungen sichern</h3>
<div class="card">
<div class="row"><label>Export / Import</label><div class="ctl">
<button type="button" class="btn gray" data-now onclick="exportCfg()" title="Alle Einstellungen als JSON sichern">⬇ Export</button>
<button type="button" class="btn gray" data-now onclick="impfile.click()">⬆ Import</button>
<input type="file" id="impfile" data-now accept=".json,application/json" style="display:none" onchange="importCfg(this)">
<small>Alle Einstellungen als JSON sichern</small></div></div>
</div>

<h3>Firmware-Update</h3>
<div class="card">
<div class="row"><label>Aktuelle Firmware</label><div class="ctl"><span id="fw_build" style="color:var(--mut)">…</span></div></div>
<div class="row"><label>Neue .bin-Datei</label><div class="ctl"><input type="file" id="fw_file" data-now accept=".bin" style="display:none" onchange="fwPick()"><button type="button" class="btn gray" data-now onclick="fw_file.click()">Datei wählen</button> <span id="fw_fname" style="color:var(--mut)">keine ausgewählt</span></div></div>
<div class="row"><label></label><div class="ctl"><button type="button" class="btn" data-now onclick="fwUpload()">Hochladen &amp; Flashen</button> <button type="button" class="btn gray" data-now onclick="fwReboot()">Neustart</button>
 <small>Lädt die <code>.bin</code> direkt aufs Gerät; danach startet der iHub neu. Schlägt ein Image fehl, rollt der Boot-Validator automatisch auf die vorherige Version zurück.</small></div></div>
<div class="row hide" id="fw_progrow"><label>Fortschritt</label><div class="ctl"><progress id="fw_prog" max="100" value="0" style="width:220px;accent-color:var(--grn)"></progress> <span id="fw_pct"></span></div></div>
</div>
</section>

<div class="savebar"><div><span id="dirty">Keine Änderungen</span><button class="btn" id="savebtn" data-now onclick="save()">Speichern</button></div></div>

<script>
/*%COMMON_JS%*/
const PH=["Seeds","Stecklinge","Wuchs","Blüte","Automatics","Trocknen"];
const ST=["—","Erste Wurzeln","Erste echte Blätter","Wachstum","Vorblüte","Blüte","Reifung","Spülen","Trocknen","Aus"];
const ST2PH=[0,0,0,2,3,3,3,3,5,6];
const STCOL=["","#8fd6a3","#52c9b0","#56b6f7","#9d8cf7","#c76be0","#f0a35e","#9aa7b0","#94a3b8","#4b5563"];

// EIN Profil je Stadium: Spalten der drei Tabellen (Klima · Licht · Alarme).
// [Titel, Quelle, Index, Schrittweite | 'cb' (Schalter), min, max, Tooltip]
//   Quelle 'tac' = data.taclimate[stadium][idx] (Klima + Licht-%/-Stunden)
//   Quelle 'tap' = data.taprof[stadium][idx]    (Licht-Start, Rampe, DLI/PPFD, Alarme)
// Die Zeile „Trocknen" liegt serverseitig im Phasenprofil PHASE_DRY (data.phases[5]) und
// nutzt dieselben Spalten über die Feldnamen in DRY_TAC / DRY_TAP.
const COLS={
 klima:[['VPD','tac',0,.05,0,5,'VPD-Sollwert (kPa)'],['±VPD','tac',1,.05,0,1,'VPD-Totband (kPa)'],
  ['T-Tag','tac',2,.5,10,40,'Temperatur Tag (°C)'],['T-Nacht','tac',3,.5,10,35,'Temperatur Nacht (°C)'],['±T','tac',4,.1,0,5,'Temp-Totband (°C)'],
  ['rH-Tag','tac',5,1,10,95,'rel. Feuchte Tag (%)'],['rH-Nacht','tac',6,1,10,95,'rel. Feuchte Nacht (%)'],
  ['CO₂','tac',7,50,0,5000,'CO₂-Sollwert (ppm)'],['CO₂ Tag','tap',2,'cb',0,1,'CO₂ nur während der Lichtphase']],
 licht:[['Licht h','tac',9,1,0,24,'Lichtstunden pro Tag'],['Licht an','tap',0,1,0,23,'Uhrzeit Licht-AN (Stunde 0–23)'],
  ['Rampe min','tap',1,5,0,240,'Sonnenauf-/-untergang in Minuten'],['Licht%','tac',8,5,0,100,'Licht-Dimmer (%)'],
  ['PPFD-Regel.','tap',4,'cb',0,1,'Helligkeit auf PPFD-Ziel regeln (statt fester %)'],['PPFD-Ziel','tap',5,50,0,2500,'µmol/m²/s'],
  ['DLI-Ziel','tap',3,1,0,80,'mol/m²/Tag — danach wird das Licht gedrosselt (0 = aus)']],
 alarm:[['⚠ T-Max','tap',6,.5,0,60,'Übertemperatur-Alarm °C (0 = aus)'],['⚠ T-Min','tap',8,.5,0,40,'Untertemperatur-Alarm °C (0 = aus)'],
  ['⚠ rH-Max','tap',7,1,0,100,'Feuchte-/Schimmel-Alarm % (0 = aus)'],['⚠ CO₂-Max','tap',9,100,0,10000,'CO₂-Alarm ppm (0 = aus)']]
};
const TABS3={klima:'tacT',licht:'tlT',alarm:'talT'};
const DRY_TAC=['vpd_target','vpd_deadband','temp_day','temp_night','temp_deadband','rh_day','rh_night','co2_target','light_pct','light_on_h'];
const DRY_TAP=['light_start_h','ramp_min','co2_only_daylight','dli_target','light_mode','ppfd_target','temp_alarm','rh_alarm','temp_min_alarm','co2_max_alarm'];

let data;
const q=s=>document.querySelector(s);
const fmtSp=v=>{const n=parseFloat(v);return isNaN(n)?v:String(Math.round(n*100)/100);};
// Zahl aus Feld lesen: Standardwert NUR bei leerem/ungültigem Feld (eine eingegebene 0 bleibt 0),
// danach auf [mn,mx] begrenzen.
const nv=(el,def,mn,mx)=>{let v=parseFloat(String(el&&el.value).replace(',','.'));if(isNaN(v))v=def;if(mn!=null&&v<mn)v=mn;if(mx!=null&&v>mx)v=mx;return v;};
const dv=(v,def)=>v!=null?v:def;
const esc=s=>String(s==null?'':s).replace(/[&<>"]/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;'}[c]));
const dot=c=>`<span class="dotc" style="background:${c}"></span>`;

function showStTab(id,btn){
 document.querySelectorAll('.stab').forEach(b=>b.classList.remove('active'));
 btn.classList.add('active');
 ['klima','licht','alarm','hydro','erde'].forEach(t=>{const el=$('stab-'+t);if(el)el.style.display=(t===id?'':'none');});
}

// ── Ungespeicherte Änderungen merken (Sofort-Aktionen mit data-now zählen nicht) ──
let _dirty=false;
function setDirty(on){_dirty=on;const d=$('dirty');d.textContent=on?'● Ungespeicherte Änderungen':'Keine Änderungen';d.className=on?'on':'';}
['input','change'].forEach(ev=>document.addEventListener(ev,e=>{if(data&&e.target.closest&&!e.target.closest('[data-now]'))setDirty(true);}));
window.addEventListener('beforeunload',e=>{if(_dirty){e.preventDefault();e.returnValue='';}});

async function load(){
 try{const r=await fetch('/api/settings');if(!r.ok)throw 0;data=await r.json();}
 catch(e){$('loaderr').classList.remove('hide');return;}
 $('loaderr').classList.add('hide');

 inv0.checked=data.dimmer.inv0;inv1.checked=data.dimmer.inv1;
 mq_uri.value=data.mqtt.uri||'';mq_user.value=data.mqtt.user||'';mq_pass.value=data.mqtt.pass||'';
 const g=data.global||{};
 g_buz.checked=!!g.buzzer_enable;g_rep.value=dv(g.alarm_repeat_s,60);g_fan.value=dv(g.fan_min_cycle_s,60);
 g_ldim.checked=!!g.lockout_dim;g_lfan.checked=!!g.lockout_fan;g_sens.checked=!!g.sensor_alarm_en;
 g_fb.value=dv(g.fan_base,10);g_fm.value=dv(g.fan_max,100);
 g_wmax.value=dv(g.water_max_min,30);
 g_hist.value=dv(g.hist_save_min,60);
 g_dlif.value=dv(g.dli_floor_pct,30);
 g_lfl.value=dv(g.light_fault_lux,100);
 g_acd.value=dv(g.ac_delay_min,15);
 g_co2b.value=dv(g.co2_baseline,420);
 g_acch.value=dv(g.ac_chamber,0);
 g_parch.value=dv(g.par_chamber,0);
 const so=data.soff||{t:[],rh:[]};const SN=["Kammer A","Kammer B","Dachboden"];
 soffb.innerHTML=SN.map((nm,i)=>`<tr><td>${nm}</td><td><input data-soft="${i}" value="${(so.t&&so.t[i]!=null?so.t[i]:0)}"></td><td><input data-sorh="${i}" value="${(so.rh&&so.rh[i]!=null?so.rh[i]:0)}"></td></tr>`).join('');
 sy_host.value=data.mqtt.host||'ihub';
 sy_appw.value=data.mqtt.appw||'(wird bei Hotspot-Start erzeugt)';
 sy_tz.value=data.mqtt.tz||'CET-1CEST,M3.5.0,M10.5.0/3';
 if(sy_tz.selectedIndex<0&&data.mqtt.tz){const o=document.createElement('option');o.value=data.mqtt.tz;o.text='Eigene: '+data.mqtt.tz;sy_tz.add(o);sy_tz.value=data.mqtt.tz;}
 const AU=data.auth||{};au_user.value=AU.user||'admin';au_pass.value=au_pass2.value='';au_clear.checked=false;
 au_stat.textContent=AU.pass_set?'Passwort gesetzt ✓ (Login aktiv)':'kein Passwort — WebUI offen';
 if(data.mqtt.pass_set)mq_pass.placeholder='•••••• (leer lassen = unverändert)';
 mq_token.value='';mq_token_clear.checked=false;
 tk_stat.textContent=data.mqtt.token_set?'Token gesetzt ✓':'kein Token';
 try{sy_lang.value=localStorage.getItem('ihub_lang')||'de';}catch(e){}
 fetch('/api/status').then(r=>r.json()).then(st=>{fw_build.textContent=st.build||'?';}).catch(()=>{fw_build.textContent='?';});
 const f2=(v,def)=>(+(v!=null?v:def)).toFixed(2);
 w_al_en.checked=!!g.water_alarm_en;
 w_phmin.value=f2(g.water_ph_min,5.8);w_phmax.value=f2(g.water_ph_max,6.2);
 w_tmax.value=f2(g.water_temp_max,22);w_tmin.value=f2(g.water_temp_min,0);
 w_orpmin.value=f2(g.water_orp_min,0);
 const w=data.watering||{};
 w_mode.value=w.mode||0;w_day.checked=!!w.only_day;w_dur.value=dv(w.duration_s,60);
 w_int.value=dv(w.interval_h,24);w_low.value=dv(w.moist_low,40);
 w_pause.value=dv(w.min_pause_min,60);w_maxd.value=dv(w.max_runs_day,0);
 const SM=["Aus","Tagesplan","Zyklus"];
 const hm=v=>{v=+v||0;return String(Math.floor(v/60)).padStart(2,'0')+':'+String(v%60).padStart(2,'0');};
 const sch=data.sched||[];let h='';
 for(let s=0;s<10;s++){
  const e=sch[s]||{mode:0,on:0,off:0,con:0,coff:0};
  const mo=SM.map((n,i)=>`<option value="${i}" ${e.mode==i?'selected':''}>${n}</option>`).join('');
  h+=`<tr><td>Steckdose ${s+1}</td><td><select data-sm="${s}">${mo}</select></td><td><input type="time" data-son="${s}" value="${hm(e.on)}"></td><td><input type="time" data-soff="${s}" value="${hm(e.off)}"></td><td><input data-scon="${s}" value="${e.con}"></td><td><input data-scoff="${s}" value="${e.coff}"></td></tr>`;
 }
 q('#schedT tbody').innerHTML=h;
 const FN=["Licht 1","Licht 2","Luftbefeuchter","Entfeuchter","Bewässerung","Ventilator","Abluft (Inline)","Heizung","Gerät 1 (CO₂)","Gerät 2"];
 const SRC=["Sensor-Bus TH3in1","Fan-Bus TH3in1","BLE (TP357)"];
 const asg=data.asg||{};
// Stadium je Kammer: EINE Auswahl (ersetzt die frühere zusätzliche „Profil"-Spalte, die dasselbe
 // über die Phase einstellte). Override > 0 = manuell; sonst zeigt Trocknen/Aus die Phase.
 const gp0=data.growplan||{};
 const planOn=c=>!!(gp0.en&&gp0.en[c]&&gp0.start&&gp0.start[c]);
 // wirksames Profil 1..9 (Stadium · 8 Trocknen · 9 Aus)
 const profOf=c=>{const st=(gp0.stg&&gp0.stg[c])||0,ph=asg.phase?asg.phase[c]:6;return st>0?st:(ph==5?8:9);};
 const stgSel=c=>{const ov=(gp0.stgov&&gp0.stgov[c])||0;return ov>0?ov:(planOn(c)?0:profOf(c));};
 const stgOpts=c=>(planOn(c)?`<option value="0" ${stgSel(c)==0?'selected':''}>— Plan (${ST[profOf(c)]})</option>`:'')
  +ST.slice(1).map((n,k)=>`<option value="${k+1}" ${k+1==stgSel(c)?'selected':''}>${n}</option>`).join('');
 const stgHint=c=>(planOn(c)&&((gp0.stgov&&gp0.stgov[c])||0)>0)?`<small style="color:var(--amb)">Override aktiv — Plan ignoriert</small>`:'';
 const KO=ch=>`<option value="-1" ${ch==-1?'selected':''}>—</option><option value="0" ${ch==0?'selected':''}>Kammer A</option><option value="1" ${ch==1?'selected':''}>Kammer B</option>`;
 const srcO=sel=>SRC.map((s,i)=>`<option value="${i}" ${sel==i?'selected':''}>${s}</option>`).join('');
 // BLE-Liste kommt nach (Scan-Abfrage kann dauern) → Seite erst aufbauen, Geräte dann nachtragen.
 const macO=(cm,ble)=>{let o=`<option value="">—</option>`,hit=!cm;
  ble.forEach(d=>{const m=d.mac.replace(/:/g,'').toUpperCase();if(m==cm)hit=true;o+=`<option value="${m}" ${cm==m?'selected':''}>${esc(d.name)} (${d.mac}) ${d.temp}°C</option>`;});
  if(!hit)o+=`<option value="${cm}" selected>${cm} (nicht in Reichweite)</option>`;return o;};
 const cmac=i=>(asg.cmac&&asg.cmac[i]||'').toUpperCase();
 q('#cham tbody').innerHTML=["A","B"].map((nm,ch)=>`<tr><td>Kammer ${nm}</td><td style="white-space:normal;text-align:left"><select data-now onchange="setStgOv(${ch},this)">${stgOpts(ch)}</select> <span id="ovh${ch}">${stgHint(ch)}</span></td><td><select data-csrc="${ch}">${srcO(asg.csrc?asg.csrc[ch]:ch)}</select></td><td><select data-cmac="${ch}">${macO(cmac(ch),[])}</select></td></tr>`).join('');
 atsrc.innerHTML=srcO(asg.csrc?asg.csrc[2]:1);
 atmac.innerHTML=macO(cmac(2),[]);
 fetch('/api/ble').then(r=>r.json()).then(l=>{const ble=l.filter(d=>d.th);document.querySelectorAll('[data-cmac]').forEach(el=>{const cur=el.value.toUpperCase();el.innerHTML=macO(cur,ble);});}).catch(()=>{});
 const RO=r=>FN.map((nm,i)=>`<option value="${i}" ${r==i?'selected':''}>${nm}</option>`).join('');
 h='';
 for(let s=0;s<10;s++){
  const rc=asg.relch?asg.relch[s]:0,rr=asg.relrole?asg.relrole[s]:s;
  h+=`<tr><td>Steckdose ${s+1}</td><td><select data-relch="${s}">${KO(rc)}</select></td><td><select data-relrole="${s}">${RO(rr)}</select></td></tr>`;
 }
 q('#asgT tbody').innerHTML=h;
 dimch0.innerHTML=KO(asg.dimch?asg.dimch[0]:0);
 dimch1.innerHTML=KO(asg.dimch?asg.dimch[1]:0);
 ifanch.innerHTML=KO(asg.ifanch!=null?asg.ifanch:0);

 // ── Grow-Plan ──
 const gpv=data.growplan||{};let gph='';
 for(let c=0;c<2;c++){
  const steps=(gpv.steps&&gpv.steps[c])||[],en=(gpv.en&&gpv.en[c])?'checked':'',start=(gpv.start&&gpv.start[c])||0,today=(gpv.today&&gpv.today[c])||0;
  const af=(gpv.af&&gpv.af[c])?'checked':'',afon=(gpv.afon&&gpv.afon[c]!=null)?gpv.afon[c]:20,afst=(gpv.afst&&gpv.afst[c]!=null)?gpv.afst[c]:6;
  const med=(data.medium&&data.medium[c]!=null)?data.medium[c]:0,resl=(data.resl&&data.resl[c]!=null)?data.resl[c]:0;
  const mopts=["Hydro","Coco","Erde"].map((nm,k)=>`<option value="${k}" ${k==med?'selected':''}>${nm}</option>`).join('');
  let sstr='';if(start){const d=new Date(start*1000);d.setMinutes(d.getMinutes()-d.getTimezoneOffset());sstr=d.toISOString().slice(0,16);}
  let activeRow=-1,acc=0;
  if(today>0){for(let i=0;i<8;i++){const dd=(steps[i]&&steps[i].d)||0;if(dd>0){acc+=dd;if(today<=acc&&activeRow<0)activeRow=i;}}}
  let rows='';
  for(let i=0;i<8;i++){
   const p=(steps[i]&&steps[i].p)||0,dd=(steps[i]&&steps[i].d)||0,sg=(steps[i]&&steps[i].s)||(p==5?8:0);
   const sopts=ST.slice(0,9).map((nm,k)=>`<option value="${k}" ${k==sg?'selected':''}>${nm}</option>`).join('');
   const opts=PH.map((nm,k)=>`<option value="${k}" ${k==p?'selected':''}>${nm}</option>`).join('');
   const hiMark=i===activeRow?` <span style="color:var(--grn);font-size:11px">◀ heute</span>`:'';
   rows+=`<tr ${i===activeRow?'class="today"':''}><td>${i+1}${hiMark}</td><td><select data-gps="${c}-${i}" onchange="stPick(${c},${i},this.value)">${sopts}</select></td><td style="display:none"><select data-gpp="${c}-${i}">${opts}</select></td><td><input data-gpd="${c}-${i}" value="${dd}"></td></tr>`;
  }
  gph+=`<div class="gpch"><div class="gphead"><b>Kammer ${c==0?'A':'B'}</b> <label style="display:flex;align-items:center;gap:8px"><input type=checkbox data-gpen="${c}" ${en}> Grow-Plan aktiv</label> ${today?`<span class="pill" style="color:var(--grn)">— läuft, Tag ${today}</span>`:''}</div>`
   +`<div class="row"><label>Grow-Start</label><div class="ctl"><input type="datetime-local" data-gpstart="${c}" value="${sstr}"> <button type="button" class="btn gray sm" onclick="gpNow(${c})">Jetzt starten</button></div></div>`
   +`<div class="row"><label>🌗 Autoflower-Modus</label><div class="ctl"><input type=checkbox data-gpaf="${c}" ${af}> <small>Licht konstant über alle Phasen (kein 12/12-Umschalten)</small></div></div>`
   +`<div class="row"><label>↳ Licht an / Start</label><div class="ctl"><input class="n" data-gpafon="${c}" value="${afon}"> h, ab <input class="n" data-gpafst="${c}" value="${afst}"> Uhr</div></div>`
   +`<div class="row"><label>Medium / Ansatz</label><div class="ctl"><select data-gpmed="${c}">${mopts}</select> <input class="n" type="number" step="1" min="0" max="1000" data-gpresl="${c}" value="${resl}"> Liter <small>Basis für den Misch-Kalkulator im Dashboard</small></div></div>`
   +`<div class="tw"><table style="max-width:520px"><thead><tr><th>#</th><th>Stadium</th><th style="display:none">Profil</th><th>Tage</th></tr></thead><tbody>${rows}</tbody></table></div><small style="display:block;padding-top:8px">Aktive Zeile (grün) = heutiger Tag im Plan. Stadium auswählen → Klimaprofil + Lichtzyklus werden automatisch gesetzt.</small></div>`;
 }
 gpcard.innerHTML=gph;

 // ── Stadien-Profile: Klima · Licht · Alarme (7 Stadien + Trocknen), Spalten aus COLS ──
 const tacD=data.taclimate||[],tapD=data.taprof||[],pd=(data.phases&&data.phases[5])||{};
 const cell=(c,attr,v)=>c[3]==='cb'?`<td><input type="checkbox" ${attr} ${+v?'checked':''}></td>`
  :`<td><input type="number" step="${c[3]}" min="${c[4]}" max="${c[5]}" ${attr} value="${fmtSp(v!=null?v:0)}"></td>`;
 Object.keys(COLS).forEach(tab=>{
  const cols=COLS[tab],t=$(TABS3[tab]);
  t.tHead.innerHTML='<tr><th>Stadium</th>'+cols.map(c=>`<th title="${c[6]||''}">${c[0]}</th>`).join('')+'</tr>';
  t.tBodies[0].innerHTML=ST.slice(1,8).map((nm,i)=>`<tr><td>${dot(STCOL[i+1])}${nm}</td>`
    +cols.map(c=>cell(c,`data-${c[1]}="${i}-${c[2]}"`,((c[1]==='tac'?tacD:tapD)[i]||[])[c[2]])).join('')+'</tr>').join('')
   +`<tr class="trow-dry"><td>${dot('#94a3b8')}Trocknen</td>`
    +cols.map(c=>cell(c,`data-dry="${c[1]}-${c[2]}"`,pd[(c[1]==='tac'?DRY_TAC:DRY_TAP)[c[2]]])).join('')+'</tr>';
 });

 // ── Stadien-Profile: Dünge-Tabs (7 TA-Stadien; mehr speichert der Server nicht) ──
 [data.tadose||[],data.tadose2||[]].forEach((td,m)=>{
  q(`#taT${m} tbody`).innerHTML=ST.slice(1,8).map((nm,i)=>{
   const r=td[i]||[0,0,0,0,0,0];
   return `<tr><td>${dot(STCOL[i+1])}${nm}</td>`+[0,1,2,3,4,5].map(k=>`<td><input type="number" step="0.1" min="0" max="${k<4?10:5}" data-ta="${m}-${i}-${k}" value="${fmtSp(r[k]!=null?r[k]:0)}"></td>`).join('')+'</tr>';
  }).join('');
 });
 const tp=data.taph||[5.5,6.5];ta_phlo.value=fmtSp(tp[0]);ta_phhi.value=fmtSp(tp[1]);
 setDirty(false);
}

function gpNow(c){const el=q(`[data-gpstart="${c}"]`);const d=new Date();d.setMinutes(d.getMinutes()-d.getTimezoneOffset());el.value=d.toISOString().slice(0,16);setDirty(true);}
function stPick(c,i,v){v=+v;if(v>0)q(`[data-gpp="${c}-${i}"]`).value=ST2PH[v];}
// Stadium-Override wirkt SOFORT (eigener Endpunkt). Kein kompletter Neuaufbau der Seite —
// sonst gingen alle noch nicht gespeicherten Eingaben verloren.
async function setStgOv(c,sel){const v=+sel.value;
 if(!await post(`/api/stage?ch=${c}&stg=${v}`))return;
 $('ovh'+c).innerHTML=(v>0&&sel.options[0].value==='0')?`<small style="color:var(--amb)">Override aktiv — Plan ignoriert</small>`:'';
 toast('✓ Stadium gesetzt');
}

// Formular einsammeln → Settings-Objekt (oder null bei Eingabefehler)
function collect(){
 const d=JSON.parse(JSON.stringify(data));
 // ── Stadien-Profile (Klima · Licht · Alarme): Stadien 1–7 → taclimate/taprof, Trocknen → phases[5] ──
 d.taclimate=[];d.taprof=[];
 for(let i=0;i<7;i++){d.taclimate[i]=((data.taclimate||[])[i]||[]).slice();d.taprof[i]=((data.taprof||[])[i]||[]).slice();}
 if(!d.phases[5])d.phases[5]={};
 const cval=(c,el)=>c[3]==='cb'?(el.checked?1:0):nv(el,0,c[4],c[5]);
 Object.keys(COLS).forEach(tab=>COLS[tab].forEach(c=>{
  for(let i=0;i<7;i++)(c[1]==='tac'?d.taclimate:d.taprof)[i][c[2]]=cval(c,q(`[data-${c[1]}="${i}-${c[2]}"]`));
  d.phases[5][(c[1]==='tac'?DRY_TAC:DRY_TAP)[c[2]]]=cval(c,q(`[data-dry="${c[1]}-${c[2]}"]`));
 }));
 // ── TA-Düngeschema ──
 d.tadose=[];d.tadose2=[];
 [d.tadose,d.tadose2].forEach((td,m)=>{
  for(let i=0;i<7;i++){td[i]=[];for(let k=0;k<6;k++)td[i][k]=nv(q(`[data-ta="${m}-${i}-${k}"]`),0,0,k<4?10:5);}
 });
 d.taph=[nv(ta_phlo,5.5,4,8),nv(ta_phhi,6.5,4,8)];
 // ── Medium / Ansatz ──
 d.medium=[];d.resl=[];
 for(let c=0;c<2;c++){
  d.medium[c]=nv(q(`[data-gpmed="${c}"]`),0,0,2);
  d.resl[c]=nv(q(`[data-gpresl="${c}"]`),0,0,1000);
 }
 d.dimmer={inv0:inv0.checked,inv1:inv1.checked};
 d.mqtt={uri:mq_uri.value.trim(),user:mq_user.value,host:sy_host.value.trim(),tz:sy_tz.value,protect:data.mqtt.protect?1:0};
 if(mq_pass.value)d.mqtt.pass=mq_pass.value;
 if(mq_token.value.trim())d.mqtt.token=mq_token.value.trim();
 if(mq_token_clear.checked)d.mqtt.token_clear=1;
 if(au_clear.checked){d.auth={user:au_user.value.trim(),clear:1};}
 else{d.auth={user:au_user.value.trim()};
  if(au_pass.value){if(au_pass.value!==au_pass2.value){showTab('sys');toast('Passwörter stimmen nicht überein',1);return null;}d.auth.pass=au_pass.value;}}
 d.global={buzzer_enable:g_buz.checked?1:0,alarm_repeat_s:nv(g_rep,60,5),fan_min_cycle_s:nv(g_fan,60,0),lockout_dim:g_ldim.checked?1:0,lockout_fan:g_lfan.checked?1:0,sensor_alarm_en:g_sens.checked?1:0,
  fan_base:nv(g_fb,10,0,100),fan_max:nv(g_fm,100,0,100),water_max_min:nv(g_wmax,30,0),hist_save_min:nv(g_hist,60,0),dli_floor_pct:nv(g_dlif,30,0,100),light_fault_lux:nv(g_lfl,0,0),
  water_alarm_en:w_al_en.checked?1:0,water_ph_min:nv(w_phmin,0),water_ph_max:nv(w_phmax,0),water_temp_max:nv(w_tmax,0),water_temp_min:nv(w_tmin,0),water_orp_min:Math.round(nv(w_orpmin,0)),
  ac_delay_min:nv(g_acd,15,0,255),co2_baseline:nv(g_co2b,420,0,2000),ac_chamber:parseInt(g_acch.value),par_chamber:Math.max(0,parseInt(g_parch.value)||0)};
 d.watering={mode:+w_mode.value||0,only_day:w_day.checked?1:0,duration_s:nv(w_dur,60,0),interval_h:nv(w_int,24,0),moist_low:nv(w_low,40,0),min_pause_min:nv(w_pause,60,0),max_runs_day:Math.round(nv(w_maxd,0,0,48))};
 d.growplan={en:[],start:[],days:[],steps:[],af:[],afon:[],afst:[]};
 for(let c=0;c<2;c++){
  d.growplan.en[c]=q(`[data-gpen="${c}"]`).checked?1:0;
  const sv=q(`[data-gpstart="${c}"]`).value,ts=sv?Math.floor(new Date(sv).getTime()/1000):0;
  d.growplan.start[c]=ts>0?ts:0;
  d.growplan.af[c]=q(`[data-gpaf="${c}"]`).checked?1:0;
  d.growplan.afon[c]=nv(q(`[data-gpafon="${c}"]`),20,0,24);
  d.growplan.afst[c]=nv(q(`[data-gpafst="${c}"]`),6,0,23);
  let tot=0;d.growplan.steps[c]=[];
  for(let i=0;i<8;i++){const dd=Math.round(nv(q(`[data-gpd="${c}-${i}"]`),0,0,999));tot+=dd;const sv=nv(q(`[data-gps="${c}-${i}"]`),0,0,8);d.growplan.steps[c][i]={p:sv>0?ST2PH[sv]:(+q(`[data-gpp="${c}-${i}"]`).value||0),d:dd,s:sv};}
  d.growplan.days[c]=tot||90;
 }
 d.soff={t:[],rh:[]};
 for(let i=0;i<3;i++){d.soff.t[i]=nv(q(`[data-soft="${i}"]`),0,-10,10);d.soff.rh[i]=nv(q(`[data-sorh="${i}"]`),0,-20,20);}
 const mins=t=>{const p=(t||'0:0').split(':');return ((+p[0]||0)*60+(+p[1]||0))%1440;};
 d.sched=[];
 for(let s=0;s<10;s++){d.sched[s]={
  mode:+q(`[data-sm="${s}"]`).value||0,
  on:mins(q(`[data-son="${s}"]`).value),
  off:mins(q(`[data-soff="${s}"]`).value),
  con:nv(q(`[data-scon="${s}"]`),0,0),
  coff:nv(q(`[data-scoff="${s}"]`),0,0)};}
 const A={relch:[],relrole:[],dimch:[],ifanch:0,csrc:[],cmac:[]};   // Phase NICHT mitsenden: sie folgt dem Stadium (/api/stage)
 document.querySelectorAll('[data-relch]').forEach(el=>A.relch[+el.dataset.relch]=parseInt(el.value));
 document.querySelectorAll('[data-relrole]').forEach(el=>A.relrole[+el.dataset.relrole]=parseInt(el.value));
 A.dimch=[parseInt(dimch0.value),parseInt(dimch1.value)];A.ifanch=parseInt(ifanch.value);
 document.querySelectorAll('[data-csrc]').forEach(el=>A.csrc[+el.dataset.csrc]=parseInt(el.value));
 document.querySelectorAll('[data-cmac]').forEach(el=>A.cmac[+el.dataset.cmac]=el.value);
 d.asg=A;delete d.actors;
 return d;
}

async function save(){
 if(!data)return;
 const d=collect();if(!d)return;
 const pwSet=!!(d.auth&&d.auth.pass);
 savebtn.disabled=true;
 const okk=await post('/api/settings',JSON.stringify(d));
 savebtn.disabled=false;
 if(!okk)return;   // Fehlermeldung kommt aus post(); Formular + „ungespeichert" bleiben stehen
 setDirty(false);
 if(pwSet){alert('Passwort gesetzt — bitte neu anmelden.');location.href='/login';return;}
 toast('✓ gespeichert');
 load();   // Server-Stand neu einlesen (zeigt, was wirklich übernommen/begrenzt wurde)
}

function exportCfg(){
 if(!data)return;
 const d=collect();if(!d)return;
 // keine Geheimnisse in die Sicherungsdatei
 delete d.auth;if(d.mqtt){delete d.mqtt.pass;delete d.mqtt.token;delete d.mqtt.token_clear;delete d.mqtt.appw;}
 const a=document.createElement('a');
 a.href=URL.createObjectURL(new Blob([JSON.stringify(d,null,1)],{type:'application/json'}));
 a.download='ihub-settings-'+new Date().toISOString().slice(0,10)+'.json';a.click();setTimeout(()=>URL.revokeObjectURL(a.href),1000);
 toast('✓ exportiert');
}
async function importCfg(inp){
 const f=inp.files[0];inp.value='';if(!f)return;
 let j;try{j=JSON.parse(await f.text());}catch(e){toast('Keine gültige JSON-Datei',1);return;}
 if(!j.phases||!j.global){toast('Das sieht nicht nach einem iHub-Settings-Export aus.',1);return;}
 if(!confirm('Einstellungen aus "'+f.name+'" importieren und auf dem Gerät speichern?'))return;
 if(await post('/api/settings',JSON.stringify(j))){toast('✓ importiert');setDirty(false);setTimeout(()=>location.reload(),900);}
}
function setLang(v){try{localStorage.setItem('ihub_lang',v);}catch(e){}location.reload();}
function keyq(){try{const k=localStorage.getItem('apikey');return k?('?key='+encodeURIComponent(k)):'';}catch(e){return '';}}
function fwReboot(){if(!confirm('Gerät jetzt neu starten?'))return;fetch('/reboot'+keyq(),{method:'POST'}).then(r=>toast(r.ok?'Neustart…':'Fehler '+r.status,!r.ok)).catch(()=>toast('Neustart…'));}
function fwPick(){fw_fname.textContent=fw_file.files[0]?fw_file.files[0].name:'keine ausgewählt';}
function fwUpload(){
 const f=fw_file.files[0];if(!f){toast('Bitte zuerst eine .bin-Datei wählen',1);return;}
 if(!confirm('Firmware „'+f.name+'" ('+((f.size/1024)|0)+' KB) jetzt flashen?'))return;
 fw_progrow.classList.remove('hide');fw_prog.value=0;fw_pct.textContent='0%';
 const done=()=>{setDirty(false);setTimeout(()=>location.href='/',15000);};
 const xhr=new XMLHttpRequest();xhr.open('POST','/ota'+keyq());
 xhr.upload.onprogress=e=>{if(e.lengthComputable){const p=Math.round(e.loaded/e.total*100);fw_prog.value=p;fw_pct.textContent=p+'%';}};
 xhr.onload=()=>{if(xhr.status===200){fw_pct.textContent='✓ OK — Neustart…';done();}
  else{fw_pct.textContent='Fehler '+xhr.status;alert('Upload fehlgeschlagen (HTTP '+xhr.status+'): '+xhr.responseText);}};
 xhr.onerror=()=>{fw_pct.textContent='Verbindung getrennt — evtl. trotzdem geflasht, warte auf Neustart…';done();};
 xhr.send(f);
}
buildNav([{href:'/',label:'Dashboard',icon:'back'},{id:'grow',label:'Grow',icon:'grow'},{id:'klima',label:'Klima',icon:'temp'},{id:'dev',label:'Geräte',icon:'plug'},{id:'sys',label:'System',icon:'chip'}]);
load();
</script></body></html>)HTML";
