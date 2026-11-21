// webui_html.h — Grow-Dashboard (dependency-frei: SVG-Gauge + Canvas-Charts)
// QUELLE fürs Build-Skript gzip_dashboard.py: setzt ui_common.css/.js an den Marken
// COMMON_CSS / COMMON_JS ein und erzeugt daraus webui_html_gz.h. Diese Datei wird NICHT
// direkt von C eingebunden.
#pragma once

static const char DASHBOARD_HTML[] = R"HTML(<!doctype html><html lang="de"><head>
<meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<meta name="theme-color" content="#090c0a">
<title>iHub-Pro · Grow</title>
<script>try{if(localStorage.getItem('ihub_lang')==='en'){var s=document.createElement('script');s.src='/i18n.js?v=4';s.defer=true;document.head.appendChild(s);}}catch(e){}</script>
<style>
/*%COMMON_CSS%*/
.bgleaf{position:fixed;right:-90px;top:70px;width:440px;height:440px;color:#1b3a23;opacity:.13;z-index:-1;transform:rotate(18deg);pointer-events:none}
@media(max-width:760px){.bgleaf{width:280px;height:280px;right:-70px}}
.two{display:grid;grid-template-columns:1fr 1fr;gap:14px}
.two>.card{margin:0}
@media(max-width:820px){.two{grid-template-columns:1fr}}
/* Kacheln */
.tiles{display:grid;grid-template-columns:repeat(auto-fill,minmax(132px,1fr));gap:10px}
.tile{background:var(--s1);border:1px solid var(--bd);border-radius:14px;padding:11px 13px;min-width:0}
.card .tile{background:var(--s2)}
.tile.click{cursor:pointer;transition:border-color .15s}
.tile.click:hover{border-color:var(--grn)}
.tile .l{font-size:10.5px;color:var(--mut);text-transform:uppercase;letter-spacing:.06em;white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
.tile .v{font-size:23px;font-weight:700;letter-spacing:-.01em}
.tile .u{font-size:12px;color:var(--mut);margin-left:3px}
.tile .rg{font-size:10.5px;color:var(--dim);margin-top:1px}
/* Kammer-Karte */
.ccard.off{opacity:.6}
.chead{display:flex;align-items:center;gap:6px 8px;flex-wrap:wrap;margin-bottom:10px}
.chead b{font-size:15px;margin-right:2px}
.chead select{padding:5px 8px}
.cbody{display:grid;grid-template-columns:150px 1fr;gap:12px;align-items:center}
@media(max-width:420px){.cbody{grid-template-columns:1fr}.gwrap{max-width:190px;margin:auto}}
.gwrap{text-align:center}
.gval{font-size:25px;font-weight:800;margin-top:-16px;letter-spacing:-.02em}
.glbl{color:var(--mut);font-size:11px}
.grng{color:var(--dim);font-size:10.5px}
.t2{grid-template-columns:1fr 1fr}
/* Grow-Timeline */
.gh{display:flex;gap:16px;align-items:flex-start;justify-content:space-between}
.gday{font-size:38px;font-weight:800;line-height:1;letter-spacing:-.02em}
.gday span{font-size:17px;color:var(--mut);font-weight:600}
.gsub{color:var(--mut);font-size:12px;margin-top:3px}
.gdates{text-align:right;flex:none}
.big{font-size:15px;color:var(--fg);font-weight:650}
.bar2{height:10px;border-radius:999px;background:var(--bg);border:1px solid var(--bd);overflow:hidden;margin:12px 0 7px}
.bar2>div{height:100%;background:linear-gradient(90deg,var(--grn2),var(--glow));border-radius:999px;transition:width .6s;box-shadow:0 0 8px rgba(57,230,57,.45)}
.kv{display:flex;justify-content:space-between;gap:10px;color:var(--mut);font-size:12px;flex-wrap:wrap}
.gset{display:flex;gap:8px;align-items:center;flex-wrap:wrap}
.gset label{color:var(--mut);font-size:12px}
.pbar{display:flex;height:12px;border-radius:6px;overflow:hidden;position:relative;margin:6px 0;background:var(--s3)}
.pbar i{position:absolute;top:-2px;width:2px;height:16px;background:#fff;box-shadow:0 0 3px #000}
/* Charts */
.charts{display:grid;grid-template-columns:repeat(auto-fill,minmax(250px,1fr));gap:12px}
.ch{background:var(--s1);border:1px solid var(--bd);border-radius:14px;padding:11px 12px;cursor:pointer;transition:border-color .15s}
.ch:hover{border-color:var(--grn)}
.ch .ct{font-size:12px;color:var(--mut);display:flex;justify-content:space-between;gap:8px;margin-bottom:6px;flex-wrap:wrap}
.ch canvas{width:100%;height:92px;display:block}
.dot{display:inline-block;width:8px;height:8px;border-radius:2px;margin-right:4px;vertical-align:middle}
.mbox canvas{width:100%;height:300px;display:block}
.mstat{display:flex;gap:6px 18px;flex-wrap:wrap;color:var(--mut);font-size:13px;margin-top:10px}
.mxa{display:flex;justify-content:space-between;color:var(--mut);font-size:11px;margin-top:4px}
.seg{display:inline-flex;background:var(--bg);border:1px solid var(--bd2);border-radius:999px;padding:2px;font-size:12px;font-weight:600}
.seg a{padding:3px 11px;border-radius:999px;color:var(--mut)}
.seg a.on{background:var(--s3);color:var(--fg)}
/* Steckdosenleisten-Optik: 2×5-Raster aus dunklen, geriffelten Slots mit grüner LED */
.strip{background:linear-gradient(180deg,#20262a,#14181a);border:1px solid rgba(57,230,57,.26);border-radius:22px;padding:16px;
 box-shadow:0 0 30px rgba(57,230,57,.18),0 0 70px rgba(57,230,57,.08),0 10px 30px rgba(0,0,0,.5),inset 0 1px 0 rgba(255,255,255,.06)}
.outletgrid{display:grid;grid-template-columns:1fr 1fr;grid-template-rows:repeat(5,1fr);grid-auto-flow:column;gap:12px}
.outlet{position:relative;cursor:pointer;border-radius:16px;padding:12px 14px;min-height:98px;min-width:0;
 background:repeating-linear-gradient(125deg,#1b201e 0 7px,#171c1a 7px 14px);
 border:1px solid #2b332d;box-shadow:inset 0 1px 0 rgba(255,255,255,.05),inset 0 0 22px rgba(0,0,0,.5),0 3px 10px rgba(0,0,0,.4);
 transition:.15s;display:flex;flex-direction:column}
.outlet:hover{border-color:var(--grn);box-shadow:0 0 0 1px var(--grn) inset,0 0 18px rgba(63,185,80,.25)}
.outlet .onum{font-size:11px;color:var(--mut)}
.outlet .olbl{font-size:10.5px;letter-spacing:.07em;color:#cdd8d0;text-transform:uppercase;font-weight:700;white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
.outlet .oval{font-size:21px;font-weight:800;margin-top:auto}
.outlet:not(.on) .oval{color:var(--dim)}
.outlet .ou{font-size:11px;color:var(--mut);font-weight:500;margin-left:2px}
.outlet .oled{position:absolute;top:14px;right:14px;width:26px;height:5px;border-radius:3px;background:#243a29}
.outlet.on .oled{background:var(--glow);box-shadow:0 0 9px var(--glow),0 0 4px var(--glow)}
.outlet .ogear{position:absolute;bottom:11px;right:13px;font-size:10.5px;color:var(--mut);font-weight:700;letter-spacing:.04em}
.outlet .ogear.man{color:var(--amb)}
/* Geräte-Popup */
.onoff{display:flex;gap:10px;margin-bottom:14px}
.onoff .btn{flex:1}
.dvrow{display:flex;justify-content:space-between;align-items:baseline;gap:10px}
.dvnote{color:var(--mut);font-size:12px;margin-top:8px}
.alog div{padding:6px 0;border-bottom:1px solid var(--bd);display:flex;gap:10px;flex-wrap:wrap}
.alog div:last-child{border:0}
.foot{color:var(--dim);font-size:11px;text-align:center;margin-top:26px}
</style></head><body>
<svg class="bgleaf"><use href="#leaf"/></svg>

<header class="bar">
  <a class="brand" href="/"><svg class="logoleaf"><use href="#leaf"/></svg>
   <div><h1>MARS<span class="g">HYDRO</span> <span class="sub">iHub-Pro</span></h1><span class="byline">by THB</span></div></a>
  <nav id="nav"></nav>
  <span class="pill" id="clock">—</span>
</header>

<div class="alarm hide" id="offline">📡 <span>Keine Verbindung zum iHub</span> <span style="font-weight:400">— Anzeige ist eingefroren, neuer Versuch läuft …</span></div>
<div class="alarm hide" id="alarm"></div>
<div class="alarm hide" id="autooff"></div>
<div class="info hide" id="acb"></div>

<section data-tab="over">
  <div id="grows" class="two"></div>
  <h3>Kammern</h3>
  <div id="chambers" class="two"></div>
  <h3>Sensoren (global)</h3>
  <div class="tiles" id="klima"></div>
  <h3>Energie</h3>
  <div class="tiles" id="power"></div>
</section>

<section data-tab="dev" class="hide">
  <h3>Geräte &amp; Steckdosen</h3>
  <div class="strip"><div class="outletgrid" id="devices"></div></div>
</section>

<section data-tab="water" class="hide">
  <h3>💧 Wasserwerte (RDWC) <span id="waterstale" class="pill warn hide">⚠ veraltet</span></h3>
  <div class="tiles" id="water"></div>
  <small style="display:block;margin-top:10px">Quelle: 8-in-1-Tester über Home Assistant. Zielkorridore (RDWC): pH 5,8–6,2 · Wassertemp 18–20 °C · ORP 350–450 mV · EC je Phase. Kachel/Chart anklicken → 7-Tage- bzw. ganzer-Grow-Verlauf.</small>
  <h3>💧 Wasser-Verlauf</h3>
  <div class="charts" id="watercharts"></div>
</section>

<section data-tab="hist" class="hide">
  <h3>Verlauf (Live-Sitzung)</h3>
  <div class="charts" id="charts"></div>
  <div id="alogcard" class="hide">
   <h3>🔔 Alarm-Protokoll</h3>
   <div class="card alog" id="alog" style="font-size:13px;color:var(--mut);padding:6px 16px"></div>
  </div>
</section>

<div class="foot" id="foot"></div>

<div id="devmodal" class="modal hide" onclick="if(event.target===this)closeDev()">
 <div class="mbox" style="max-width:460px">
  <div class="mhead"><span id="dvtitle"></span><button class="mx" onclick="closeDev()">✕</button></div>
  <div id="dvbody"></div>
 </div>
</div>

<div id="cfm" class="modal hide" onclick="if(event.target===this)cfmNo()">
 <div class="mbox" style="max-width:400px">
  <div class="mhead">🔒 Änderung bestätigen</div>
  <div id="cfmtext" style="color:var(--mut);margin-bottom:18px"></div>
  <div style="display:flex;gap:10px;justify-content:flex-end">
   <button class="btn gray" onclick="cfmNo()">Abbrechen</button>
   <button class="btn" onclick="cfmYes()">Ja, ändern</button></div>
 </div>
</div>

<div id="modal" class="modal hide" onclick="if(event.target===this)closeHist()">
 <div class="mbox">
  <div class="mhead"><span id="mtitle"></span><span class="sp"></span><span class="seg" id="mrange"></span><button class="mx" onclick="closeHist()">✕</button></div>
  <canvas id="mcanvas"></canvas>
  <div class="mstat" id="mstat"></div>
  <div class="mxa" id="mxa"></div>
 </div>
</div>

<script>
/*%COMMON_JS%*/
// Einheitliche Profileliste (TA-Stadien 1–7 + Trocknen=8 + Aus=9; 0=Auto/Plan)
const PH=["Seeds","Stecklinge","Wuchs","Blüte","Automatics","Trocknen","Aus"]; // intern (Lichtzeiten/Alarm)
const ST=['—','Erste Wurzeln','Erste echte Blätter','Wachstum','Vorblüte','Blüte','Reifung','Spülen','Trocknen','Aus'];
const STC=['','#8fd6a3','#52c9b0','#56b6f7','#9d8cf7','#c76be0','#f0a35e','#9aa7b0','#94a3b8','#4b5563'];
const RN=["Light 1","Light 2","Humidifier","De-Humidifier","Watering","Fan","Inline Fan","Heating","Device 1","Device 2"];
// Gerät → gekoppelte Strom-Steckdose (Relais-Index, wie Gerätebeschriftung).
const DREL={l0:0,l1:1,humid:2,clip:5,fan:6};
// Anzeige-Reihenfolge: linke Spalte oben→unten 1–5, rechte Spalte 6–10
// (2 Spalten, spaltenweise gefüllt via grid-auto-flow:column → Reihenfolge 0..9).
const SLOTORDER=[0,1,2,3,4,5,6,7,8,9];
const DAY=86400, H={aT:[],aR:[],aV:[],bT:[],bR:[],bV:[],co2:[],power:[],
 wph:[],worp:[],wtemp:[],wec:[],wtds:[],wsal:[],wsg:[]}, CAP=240;
let LS={};   // letzter Status (für Popups + Kalkulator)

function push(s){const A=(s.chambers&&s.chambers[0])||{},B=(s.chambers&&s.chambers[1])||{};
 H.aT.push(A.valid?A.temp:null);H.aR.push(A.valid?A.rh:null);H.aV.push(A.valid?A.vpd:null);
 H.bT.push(B.valid?B.temp:null);H.bR.push(B.valid?B.rh:null);H.bV.push(B.valid?B.vpd:null);
 H.co2.push(s.co2_ok?s.co2:null);H.power.push(s.pw_ok?s.power:null);
 const w=s.water||{};
 H.wph.push(w.ph_ok?w.ph:null);H.worp.push(w.orp_ok?w.orp:null);H.wtemp.push(w.temp_ok?w.temp:null);
 H.wec.push(w.ec_ok?w.ec:null);H.wtds.push(w.tds_ok?w.tds:null);H.wsal.push(w.sal_ok?w.sal:null);H.wsg.push(w.sg_ok?w.sg:null);
 for(const k in H) if(H[k].length>CAP) H[k].shift();}

const num=v=>v!=null&&!isNaN(v);
const DPR=()=>Math.min(3,window.devicePixelRatio||1)*1.5;
// Linie mit Lücken zeichnen (ungültige Werte unterbrechen die Linie statt sie zu überbrücken)
function line(ctx,d,c,W,Hh,mn,mx,lw){
 const n=d.length;ctx.beginPath();ctx.lineWidth=lw;ctx.strokeStyle=c;ctx.lineJoin='round';let st=false,lx=0,ly=0;
 d.forEach((v,i)=>{if(!num(v)){st=false;return;}const x=n<2?0:i/(n-1)*W,y=Hh-(v-mn)/(mx-mn)*Hh;st?ctx.lineTo(x,y):ctx.moveTo(x,y);st=true;lx=x;ly=y;});
 ctx.stroke();return [lx,ly];
}
function chart(cid,series){
 const cv=$(cid); if(!cv||!cv.clientWidth) return; const dpr=DPR();
 const W=cv.width=cv.clientWidth*dpr, Hh=cv.height=cv.clientHeight*dpr, ctx=cv.getContext('2d');
 ctx.clearRect(0,0,W,Hh);
 const all=[].concat(...series.map(s=>s.d)).filter(num);
 if(all.length<2) return;
 let mn=Math.min(...all),mx=Math.max(...all); if(mn===mx){mn-=1;mx+=1;} const pd=(mx-mn)*0.14; mn-=pd;mx+=pd;
 ctx.strokeStyle='rgba(255,255,255,.05)';ctx.lineWidth=1;
 for(let i=0;i<=2;i++){const y=Math.round(Hh*i/2);ctx.beginPath();ctx.moveTo(0,y);ctx.lineTo(W,y);ctx.stroke();}
 series.forEach(s=>{
  const p=line(ctx,s.d,s.c,W-4*dpr,Hh,mn,mx,1.6*dpr);
  if(num(lastv(s.d))&&num(s.d[s.d.length-1])){ctx.fillStyle=s.c;ctx.beginPath();ctx.arc(p[0],p[1],2.6*dpr,0,7);ctx.fill();}
 });
}
function lastv(a){for(let i=a.length-1;i>=0;i--)if(num(a[i]))return a[i];return null;}
function fmt(v,d){return v==null?'—':(+v).toFixed(d);}
// Ampel-Einfärbung: grün=optimal (lo..hi), gelb=grenzwertig (±my drumrum), rot=schlecht.
const C_OK='#3fb950',C_WARN='#f5a524',C_BAD='#f0555a';
function clr(v,lo,hi,my){if(v==null||lo==null)return'';if(v>=lo&&v<=hi)return C_OK;if(v>=lo-my&&v<=hi+my)return C_WARN;return C_BAD;}
// CO₂: <250 kaputt(Sensor/zu wenig), 350–1500 optimal, bis 2200 grenzwertig, drüber schlecht.
function co2col(v){if(v==null)return'';if(v<250)return C_BAD;if(v<350)return C_WARN;if(v<=1500)return C_OK;if(v<=2200)return C_WARN;return C_BAD;}
// Kachel: [Label, Wert, Einheit, Farbe, Bereichstext, onclick]
const tile=t=>`<div class="tile${t[5]?' click':''}"${t[5]?` onclick="${t[5]}"`:''}><div class="l">${t[0]}</div><div><span class="v" style="color:${t[3]||'var(--fg)'}">${t[1]}</span><span class="u">${t[2]}</span></div>${t[4]?`<div class="rg">${t[4]}</div>`:''}</div>`;

// Serien je Kammer (A kräftig, B heller). m = History-Kanal (0..8).
const CHARTDEFS=[
 {id:'cT',t:'Temperatur A/B',s:[{d:H.aT,c:'#f5a524',n:'°C A',m:0,dec:1},{d:H.bT,c:'#ffd9a0',n:'°C B',m:3,dec:1}]},
 {id:'cR',t:'Feuchte A/B',s:[{d:H.aR,c:'#58a6ff',n:'% A',m:1,dec:1},{d:H.bR,c:'#a9ccff',n:'% B',m:4,dec:1}]},
 {id:'cV',t:'VPD A/B',s:[{d:H.aV,c:'#3fb950',n:'kPa A',m:2,dec:2},{d:H.bV,c:'#9ee2ab',n:'kPa B',m:5,dec:2}]},
 {id:'cC',t:'CO₂',s:[{d:H.co2,c:'#a371f7',n:'ppm',m:6,dec:0}]},
 {id:'cP',t:'Leistung',s:[{d:H.power,c:'#f0555a',n:'W',m:7,dec:0}]},
];
// Wasser-Verlauf: ein Mini-Chart je Wert, m = History-Kanal (9..15). Klick → 7-Tage/Langzeit-Modal.
const WCHARTDEFS=[
 {id:'wcP',t:'pH',c:'#3fb950',n:'pH',k:'wph',m:9,dec:2},
 {id:'wcO',t:'ORP',c:'#a371f7',n:'mV',k:'worp',m:10,dec:0},
 {id:'wcT',t:'Wassertemp',c:'#f5a524',n:'°C',k:'wtemp',m:11,dec:1},
 {id:'wcE',t:'EC',c:'#58a6ff',n:'mS',k:'wec',m:12,dec:2},
 {id:'wcD',t:'TDS',c:'#f0555a',n:'ppm',k:'wtds',m:13,dec:0},
 {id:'wcS',t:'Salinität',c:'#56d4dd',n:'ppm',k:'wsal',m:14,dec:0},
 {id:'wcG',t:'Dichte',c:'#ffd9a0',n:'SG',k:'wsg',m:15,dec:3},
];
const chbox=(d,ttl)=>`<div class="ch" title="${ttl}"><div class="ct"><span>${d.t} 📈</span><span class="cv"></span></div><canvas id="${d.id}"></canvas></div>`;
function renderCharts(){
 if(window._tab!=='hist')return;   // unsichtbare Canvas haben Breite 0 → erst beim Tab-Wechsel zeichnen
 if(!$('cT')){
  $('charts').innerHTML=CHARTDEFS.map(d=>chbox(d,'Langzeit-Verlauf (7 Tage)')).join('');
  CHARTDEFS.forEach(d=>{$(d.id).parentElement.onclick=()=>openHist(d.t,d.s);});
 }
 CHARTDEFS.forEach(d=>{
  $(d.id).parentElement.querySelector('.cv').innerHTML=d.s.map(x=>`<span><span class="dot" style="background:${x.c}"></span>${fmt(lastv(x.d),x.dec)} ${x.n}</span>`).join(' ');
  chart(d.id,d.s);
 });
}
function openWater(i){const d=WCHARTDEFS[i];openHist(d.t+' 💧',[{c:d.c,n:d.n,m:d.m,dec:d.dec}]);}
function renderWaterCharts(){
 if(window._tab!=='water')return;
 if(!$('wcP')){
  $('watercharts').innerHTML=WCHARTDEFS.map(d=>chbox(d,'Verlauf (Klick = 7 Tage / ganzer Grow)')).join('');
  WCHARTDEFS.forEach((d,i)=>{$(d.id).parentElement.onclick=()=>openWater(i);});
 }
 WCHARTDEFS.forEach(d=>{
  $(d.id).parentElement.querySelector('.cv').innerHTML=`<span class="dot" style="background:${d.c}"></span>${fmt(lastv(H[d.k]),d.dec)} ${d.n}`;
  chart(d.id,[{d:H[d.k],c:d.c}]);
 });
}
let _hTitle='',_hSeries=null,_hLong=false,_hReq=0;
async function openHist(title,series,long){
 _hTitle=title;_hSeries=series;_hLong=!!long;const req=++_hReq;
 const sw=(on,lbl)=>`<a href="#" class="${_hLong===on?'on':''}" onclick="setHistRange(${on});return false">${lbl}</a>`;
 $('mtitle').textContent=title;$('mrange').innerHTML=sw(false,'7 Tage')+sw(true,'ganzer Grow');
 $('modal').className='modal';$('mstat').textContent='lädt …';$('mxa').textContent='';
 const cx=$('mcanvas').getContext('2d');cx.clearRect(0,0,$('mcanvas').width,$('mcanvas').height);
 const metas=[];
 for(const s of series){try{const r=await(await fetch('/api/history?m='+s.m+(_hLong?'&long=1':''),{cache:'no-store'})).json();
  if(r&&r.v)metas.push({c:s.c,lbl:s.n,dec:s.dec!=null?s.dec:1,interval:r.interval,newest:r.newest,n:r.n,vals:r.v.map(x=>x==null?null:x/(r.div||1))});}catch(e){}
  if(req!==_hReq)return;}   // inzwischen wurde ein anderer Verlauf geöffnet → veraltete Antwort verwerfen
 bigChart(metas);
}
function setHistRange(long){if(_hSeries)openHist(_hTitle,_hSeries,long);}
function closeHist(){_hReq++;$('modal').className='modal hide';}
function bigChart(metas){
 const cv=$('mcanvas'),dpr=DPR(),W=cv.width=cv.clientWidth*dpr,Hh=cv.height=cv.clientHeight*dpr,ctx=cv.getContext('2d');
 ctx.clearRect(0,0,W,Hh);
 const all=[];metas.forEach(m=>m.vals.forEach(v=>{if(num(v))all.push(v);}));
 if(all.length<2){ctx.fillStyle='#8b9a91';ctx.font=(13*dpr)+'px system-ui';ctx.fillText('Sammle noch Daten … (1 Punkt / 5 min)',12*dpr,Hh/2);$('mstat').textContent='';$('mxa').textContent='';return;}
 const dec=metas[0].dec;
 let mn=all[0],mx=all[0];for(const v of all){if(v<mn)mn=v;if(v>mx)mx=v;}if(mn===mx){mn-=1;mx+=1;}const pd=(mx-mn)*0.12;mn-=pd;mx+=pd;
 ctx.strokeStyle='rgba(255,255,255,.06)';ctx.fillStyle='#8b9a91';ctx.font=(10*dpr)+'px system-ui';ctx.lineWidth=1;
 for(let i=0;i<=4;i++){const y=Math.round(Hh*i/4);ctx.beginPath();ctx.moveTo(0,y);ctx.lineTo(W,y);ctx.stroke();ctx.fillText((mx-(mx-mn)*i/4).toFixed(dec),4*dpr,i==4?y-4*dpr:y+11*dpr);}
 metas.forEach(m=>line(ctx,m.vals,m.c,W,Hh,mn,mx,1.6*dpr));
 $('mstat').innerHTML=metas.map(m=>{const vv=m.vals.filter(num);if(!vv.length)return'';let a=vv[0],b=vv[0];for(const v of vv){if(v<a)a=v;if(v>b)b=v;}
  return `<span><span class="dot" style="background:${m.c}"></span>${m.lbl}: jetzt <b style="color:var(--fg)">${vv[vv.length-1].toFixed(m.dec)}</b> · min ${a.toFixed(m.dec)} · max ${b.toFixed(m.dec)}</span>`;}).join('');
 const me=metas[0],old=me.newest-(me.n-1)*me.interval,f=t=>new Date(t*1000).toLocaleString('de-DE',{day:'2-digit',month:'2-digit',hour:'2-digit',minute:'2-digit'});
 $('mxa').innerHTML=`<span>${f(old)}</span><span>${f((old+me.newest)/2)}</span><span>${f(me.newest)}</span>`;
}

// VPD radial gauge
function pt(deg,r){const a=deg*Math.PI/180;return[100+r*Math.cos(a),100-r*Math.sin(a)];}
function arc(d0,d1,r){const[x0,y0]=pt(d0,r),[x1,y1]=pt(d1,r);return`M${x0.toFixed(1)} ${y0.toFixed(1)} A${r} ${r} 0 0 1 ${x1.toFixed(1)} ${y1.toFixed(1)}`;}
// Grünes Idealband (lo..hi) je Kammer (vom Server). Übergang orange ±0,35, Extreme rot. Skala 0..2.
function gaugeZones(lo,hi){const m=0.35,oLo=Math.max(0,lo-m),oHi=Math.min(2,hi+m);let z=[];if(oLo>0)z.push([0,oLo,C_BAD]);z.push([oLo,lo,C_WARN],[lo,hi,C_OK],[hi,oHi,C_WARN]);if(oHi<2)z.push([oHi,2,C_BAD]);return z;}
function drawGauge(el,v,lo,hi){
 if(!el)return;let s=`<path d="${arc(180,0,80)}" stroke="#1d2520" stroke-width="12" fill="none" stroke-linecap="round"/>`;
 gaugeZones(lo,hi).forEach(z=>{if(z[1]<=z[0])return;const a0=180-z[0]/2*180,a1=180-z[1]/2*180;s+=`<path d="${arc(a0,a1,80)}" stroke="${z[2]}" stroke-width="12" fill="none" opacity="${z[2]===C_OK?1:.55}"/>`;});
 if(v!=null){const f=Math.max(0,Math.min(1,v/2)),deg=180-f*180,[x,y]=pt(deg,70);
  s+=`<line x1="100" y1="100" x2="${x.toFixed(1)}" y2="${y.toFixed(1)}" stroke="#e9f0ea" stroke-width="3" stroke-linecap="round"/>`;}
 s+=`<circle cx="100" cy="100" r="5.5" fill="#e9f0ea"/>`;
 el.innerHTML=s;
}
function vpdLabel(v,lo,hi){if(v==null)return'kein Sensor';let z;if(v<lo-0.35)z='viel zu feucht';else if(v<lo)z='zu feucht';else if(v<=hi)z='ideal';else if(v<=hi+0.35)z='zu trocken';else z='viel zu trocken';return 'kPa · '+z;}
const rng=(lo,hi,u)=>lo!=null&&hi!=null?`${lo}–${hi} ${u}`:'';

// Eine Kammer-Karte (Profil + VPD-Gauge + Temp/Feuchte/Abluft + Sensor + Alarm)
const SRCN=["Sensor-Bus","Fan-Bus","BLE TP357"];
function chamberCard(ch,c){
 const nm=ch?'B':'A', off=c.phase==6, ok=!!c.valid;
 const day=off?'—':(c.is_day?'☀ Tag':'🌙 Nacht');
 const src=SRCN[c.src]||'?';
 // EINE Profil-Auswahl: Stadien 1–7, Trocknen (8), Aus (9). Bei aktivem Grow-Plan zusätzlich
 // „— Plan (…)" = dem Plan folgen (Override aufheben).
 const sp=c.sprof||9, ov=c.stgov||0, sel=c.pl&&!ov?0:sp;
 const po=(c.pl?`<option value="0" ${sel==0?'selected':''}>— Plan (${ST[sp]||'?'})</option>`:'')
  +ST.slice(1).map((n,i)=>`<option value="${i+1}" ${sel==i+1?'selected':''}>${n}</option>`).join('');
 const al=[];if(c.alarm_temp)al.push('Temperatur');if(c.alarm_mold)al.push('Feuchte/Schimmel');if(c.alarm_light)al.push('💡 Lampe?');
 // Licht-An/Aus-Info (nur wenn Tag/Nacht-Zyklus) + gemessener Lux-Wert (Lampen-Kontrolle)
 let li='';if(!off&&c.loff>=0)li=c.is_day?('🌙 Licht aus '+hhmm(c.loff)):('☀ Licht an '+hhmm(c.lon));
 if(c.is_day&&c.lux>0)li+=' · '+Math.round(c.lux)+' lx'+(c.alarm_light?' ⚠':'');
 return `<div class="card ccard ${off?'off':''}">
   <div class="chead">
     <b>Kammer ${nm}</b>
     ${c.auto===false?'<span class="pill bad">⛔ Automatik AUS</span>':''}
     <span class="pill">${day}</span>
     ${li?`<span class="pill">${li}</span>`:''}
     <span class="sp"></span>
     <select onchange="confirmStadium(${ch},this)" aria-label="Profil">${po}</select>
   </div>
   <div class="cbody">
     <div class="gwrap">
       <svg id="g${ch}" viewBox="0 0 200 112" style="width:100%"></svg>
       <div class="gval">${ok?fmt(c.vpd,2):'—'}</div>
       <div class="glbl">${vpdLabel(ok?c.vpd:null,c.vlo,c.vhi)}</div>
       ${c.vlo!=null?`<div class="grng">ideal ${c.vlo}–${c.vhi} kPa</div>`:''}
     </div>
     <div class="tiles t2">
       ${tile(['Temperatur',ok?fmt(c.temp,1):'—','°C',ok?clr(c.temp,c.tlo,c.thi,2):'',rng(c.tlo,c.thi,'°C')])}
       ${tile(['Feuchte',ok?fmt(c.rh,1):'—','%',ok?clr(c.rh,c.rlo,c.rhi,10):'',rng(c.rlo,c.rhi,'%')])}
       ${tile(['Abluft',fmt(c.ifan,0),'%','',''])}
       <div class="tile"><div class="l">Sensor</div><div><span class="v" style="font-size:15px;line-height:34px">${src}</span></div></div>
     </div>
   </div>
   ${al.length?`<div class="alarm" style="margin:12px 0 0;padding:8px 12px">⚠ ${al.join(', ')}</div>`:''}
 </div>`;
}
function renderChambers(s){
 // Nicht neu aufbauen, während der Nutzer ein Dropdown in den Kammer-Karten offen hat
 // (sonst wird das <select> ersetzt und springt zu) → erst nach Auswahl/Wegklick.
 const ae=document.activeElement;
 if(ae&&ae.tagName==='SELECT'&&$('chambers').contains(ae))return;
 const chs=s.chambers||[];
 $('chambers').innerHTML=[0,1].map(ch=>chamberCard(ch,chs[ch]||{phase:6})).join('');
 [0,1].forEach(ch=>{const c=chs[ch]||{};drawGauge($('g'+ch),c.valid?c.vpd:null,c.vlo||0.8,c.vhi||1.2);});
}

// TriPart-Dosier-Zeile unter dem Plan-Balken: ml/L je Produkt + Ziel-EC/pH des Stadiums,
// darunter der Ansatz-Kalkulator (Liter + Medium → ml je Produkt, Server merkt sich beides).
// Produktnamen (Grow/Micro/Bloom/Final Part/Flash Clean) bleiben bewusst unübersetzt.
function mixTxt(c,l){
 if(!(l>0&&c&&c.stg>0&&c.sdose))return '';
 const d=c.sdose,g=v=>{const r=Math.round(v*10)/10;return r%1?r.toFixed(1):String(Math.round(r));},p=[];
 if(d[0]>0)p.push('Grow '+g(d[0]*l));if(d[1]>0)p.push('Micro '+g(d[1]*l));if(d[2]>0)p.push('Bloom '+g(d[2]*l));
 if(d[3]>0)p.push((c.stg==7?'Flash Clean ':'Final Part ')+g(d[3]*l));
 return p.length?('→ '+p.map(x=>x+' ml').join(' · ')):'';
}
function calcDose(ch){
 const c=(LS.chambers||[])[ch]||{},el=$('mix'+ch),i=$('resl'+ch);
 if(el&&i)el.textContent=mixTxt(c,+i.value||0);
}
function saveRes(ch){
 const l=+($('resl'+ch)||{}).value||0,m=+($('med'+ch)||{}).value||0;
 const c=(LS.chambers||[])[ch];if(c){c.resl=l;c.med=m;}
 calcDose(ch);
 // Medium-Wechsel ändert sdose server-seitig → Fokus lösen, damit der Status-Reload
 // die Karte neu aufbauen darf.
 const ae=document.activeElement;if(ae&&ae.tagName==='SELECT')ae.blur();
 post('/api/reservoir?ch='+ch+'&l='+l+'&m='+m).then(()=>setTimeout(load,400));
}
function doseLine(c,ch){
 if(!(c&&c.stg>0&&c.sdose))return '';
 const f=x=>(+x||0).toFixed(1),d=c.sdose,p=[];
 if(d[0]>0||d[1]>0||d[2]>0)p.push(`Grow ${f(d[0])} · Micro ${f(d[1])} · Bloom ${f(d[2])}`);
 if(d[3]>0)p.push((c.stg==7?'Flash Clean ':'Final Part ')+f(d[3]));
 if(!p.length)return '';
 let t='🧪 TriPart · '+p.join(' · ')+' ml/L';
 if(c.sec&&c.sec[1]>0)t+=` · EC ${f(c.sec[0])}–${f(c.sec[1])}`;
 const ph=LS.taph;if(ph&&ph[1]>0)t+=` · pH ${f(ph[0])}–${f(ph[1])}`;
 const l=+c.resl||0;
 const md=[0,1,2].map(i=>`<option value="${i}" ${(+c.med||0)==i?'selected':''}>${['Hydro','Coco','Erde'][i]}</option>`).join('');
 const calc=`<div class="kv" style="margin-top:6px;align-items:center"><span>Ansatz <input id="resl${ch}" type="number" min="0" step="1" value="${l>0?(l%1?l.toFixed(1):Math.round(l)):''}" placeholder="L" style="width:60px;padding:3px 6px" oninput="calcDose(${ch})" onchange="saveRes(${ch})"> L · <select onchange="saveRes(${ch})" id="med${ch}" style="padding:3px 6px">${md}</select></span><span id="mix${ch}">${mixTxt(c,l)}</span></div>`;
 return `<div class="kv" style="margin-top:6px"><span>${t}</span></div>`+calc;
}
function planBar(c,ch){
 if(!c||!c.pl||!c.pst||!c.pst.length)return '';
 // Segment: TA-Stadium (s[2], falls gesetzt) gibt Name+Farbe vor, sonst Klima-Phase (s[0]).
 const sN=s=>(s[2]>0?ST[s[2]]:PH[s[0]])||'?',sC=s=>(s[2]>0?STC[s[2]]:STC[Math.min(s[0]+1,8)])||'#888';
 const tot=c.pst.reduce((a,s)=>a+s[1],0)||1;
 let segs='';c.pst.forEach(s=>{segs+=`<div title="${sN(s)} ${s[1]}d" style="width:${(s[1]/tot*100).toFixed(2)}%;background:${sC(s)};height:100%"></div>`;});
 const mark=Math.max(0,Math.min(100,((c.pd||1)-1)/tot*100));
 // Nächstes Segment client-seitig aus pst + Plan-Tag (pd 1-basiert, kumulierte Tage)
 let next='letzte Phase',acc=0,d0=(c.pd||1)-1;
 for(let i=0;i<c.pst.length;i++){acc+=c.pst[i][1];if(d0<acc){if(i+1<c.pst.length)next=`Nächste: <b>${sN(c.pst[i+1])}</b> in ${acc-d0} Tg`;break;}}
 const sprof2=c.sprof||9;
 const cur=`<b style="color:${STC[sprof2]}">${ST[sprof2]}</b>`+(c.stgov?' (Override)':'');
 const aft=c.af?` · 🌗 Autoflower ${c.afon}/${24-c.afon}`:'';
 return `<div style="margin-top:12px"><div class="gsub">Grow-Plan · aktuell ${cur}${aft}</div><div class="pbar">${segs}<i style="left:${mark.toFixed(2)}%"></i></div><div class="kv"><span>Plan-Tag ${c.pd}/${c.pt}</span><span>${next}</span></div>${doseLine(c,ch)}</div>`;
}
const isoDay=t=>{const d=new Date(t*1000);d.setMinutes(d.getMinutes()-d.getTimezoneOffset());return d.toISOString().slice(0,10);};
function calendar(ch,nowS,gstart,gdays,edit){
 const nm='Kammer '+(ch?'B':'A');
 const c=(LS.chambers&&LS.chambers[ch])||{};
 if(!gstart||edit){
  return `<div class="card"><h3>🌱 ${nm} · Grow</h3>
   <div class="gset"><label>Start</label><input type="date" id="gd${ch}" value="${gstart?isoDay(gstart):''}">
   <label>Tage</label><input type="number" id="gn${ch}" min="1" max="999" value="${gdays||90}" style="width:74px">
   <button class="btn" onclick="setGrow(${ch})">Grow starten</button>${edit?`<button class="btn gray" onclick="cancelGrow(${ch})">Abbrechen</button>`:''}</div></div>`;
 }
 const start=new Date(gstart*1000);
 const dayX=Math.max(0,Math.floor((nowS-gstart)/DAY))+1;
 const prog=Math.max(0,Math.min(100,(nowS-gstart)/(gdays*DAY)*100));
 const opt={day:'2-digit',month:'2-digit',year:'numeric'};
 // Ernte = Beginn der Trocknen-Phase (stadium 8 / phase 5), NICHT Plan-Ende
 let harvestDays=gdays;
 if(c.pst&&c.pst.length){let acc=0;for(const st of c.pst){if(st[0]===5||st[2]===8){harvestDays=acc;break;}acc+=st[1];}}
 const harvestS=gstart+harvestDays*DAY;
 const harvest=new Date(harvestS*1000);
 const remain=Math.ceil((harvestS-nowS)/DAY);
 const remTxt=remain>0?`Ernte in ~<b class="big">${remain}</b> Tagen`:(remain===0?'Ernte heute! 🎉':`+${-remain} Tage (Trocknen läuft)`);
 return `<div class="card"><div class="gh">
  <div>
   <div class="gsub" style="margin:0 0 4px">${nm} · Grow-Tag</div>
   <div class="gday">${dayX} <span>/ ${gdays}</span></div>
  </div>
  <div class="gdates">
   <div class="gsub">Start <b class="big" style="margin-left:6px">${start.toLocaleDateString('de-DE',opt)}</b></div>
   <div class="gsub">ca. Ernte <b class="big" style="margin-left:6px">${harvest.toLocaleDateString('de-DE',opt)}</b></div>
  </div></div>
  <div class="bar2"><div style="width:${prog.toFixed(1)}%"></div></div>
  <div class="kv" style="align-items:center"><span>${remTxt}</span><button class="btn gray sm" onclick="editGrow(${ch})">Grow ändern</button></div>
  ${planBar(c,ch)}</div>`;
}
let editing=[false,false];
function buildGrows(){const s=LS,chs=s.chambers||[],nowS=s.now||Math.floor(Date.now()/1000);
 $('grows').innerHTML=[0,1].map(ch=>{const c=chs[ch]||{};return calendar(ch,nowS,c.gstart||0,c.gdays||90,editing[ch]);}).join('');}
function editGrow(ch){editing[ch]=true;buildGrows();}
function cancelGrow(ch){editing[ch]=false;buildGrows();}
function setGrow(ch){
 const cur=(LS.chambers&&LS.chambers[ch])||{};
 const dv=$('gd'+ch).value, dn=Math.max(1,Math.min(999,Math.round(+$('gn'+ch).value)||90));
 const ep=dv?Math.floor(new Date(dv+'T00:00:00').getTime()/1000):(cur.gstart||Math.floor(Date.now()/1000));
 const ds=new Date(ep*1000).toLocaleDateString('de-DE');
 askConfirm('Grow <b>Kammer '+(ch?'B':'A')+'</b> mit Start <b>'+ds+'</b> ('+dn+' Tage) speichern?',()=>{
  editing[ch]=false;
  post('/api/grow?ch='+ch+'&start='+ep+'&days='+dn).then(()=>setTimeout(load,400));
 });
}
function renderGrows(){
 // im Bearbeiten-Modus oder bei fokussiertem Feld nicht überschreiben (Datum/Eingaben bleiben)
 if(editing[0]||editing[1])return;
 const ae=document.activeElement; if(ae&&ae!==document.body&&$('grows').contains(ae))return;
 buildGrows();
}

const reload=ms=>ok=>{if(ok)setTimeout(load,ms);};
function relay(i,on){post('/api/relay?id='+i+'&on='+on).then(reload(250));}
function relayAuto(i){post('/api/relay?id='+i+'&auto=1').then(reload(250));}
// Aktor-Befehle. Schieberegler feuern beim Ziehen dutzende Events → gedrosselt senden
// (nur der letzte Wert je 200 ms), sonst stauen sich die Requests auf den ~7 httpd-Sockets.
const _thr={};
function thr(k,fn){clearTimeout(_thr[k]);_thr[k]=setTimeout(fn,200);}
function setLight(ch,v){thr('l'+ch,()=>post('/api/lightstep?ch='+ch+'&step='+v));}
function setIfan(v){thr('f',()=>post('/api/ifan?pct='+v));}
function ifanAuto(){post('/api/ifan?auto=1').then(reload(300));closeDev();}
function setHumid(l){thr('h',()=>post('/api/humidifier?level='+l));}
function humidAuto(){post('/api/humidifier?auto=1').then(reload(300));closeDev();}
function sendClip(){const st=$('clipst').value,sw=$('clipsw').value,nat=$('clipnat').checked?1:0;post('/api/clipfan?stufe='+st+'&schwenk='+sw+'&natural='+nat);}

// ── Geräte-Kacheln + Einstellungs-Popup ──
function renderDevices(s){
 if(!$('devmodal').classList.contains('hide')) return;  // Popup offen → Kacheln nicht neu bauen
 const hman=('humid_man'in s)&&s.humid_man>=0, fman=('ifan_man'in s)&&s.ifan_man>=0;
 const L=s.light||[0,0], r=s.relay||[], M=s.rmode||[];
 const C={0:'l0',1:'l1',2:'humid',5:'clip',6:'fan'};   // Steckdose → gekoppeltes Gerät
 // Statuswert (gross) + Einheit je Slot
 const stat=i=>{const k=C[i]; if(!r[i])return ['aus',''];
  if(k==='l0'||k==='l1')return [L[i],'%'];
  if(k==='humid')return hman?['Stufe '+s.humid_man,'']:['Auto',''];
  if(k==='clip')return s.clip_stufe>0?['Stufe '+s.clip_stufe,'']:['an',''];
  if(k==='fan')return 'ifan'in s?[s.ifan,'%'+(fman?' M':'')]:['an',''];
  return ['AN',''];};
 const SCH=s.rsched||[];   // Zeitplan-Modus je Steckdose (0=aus 1=Tagesplan 2=Zyklus)
 $('devices').innerHTML=SLOTORDER.map(i=>{const k=C[i]||('r'+i), v=stat(i);
  return `<div class="outlet ${r[i]?'on':''}" onclick="openDev('${k}')">
   <div class="onum">${i+1}</div><div class="olbl">${RN[i]}</div>
   <div class="oval">${v[0]}<span class="ou">${v[1]}</span></div>
   <span class="oled"></span><span class="ogear ${M[i]?'man':''}">${SCH[i]?'⏱ ':''}${M[i]?'MAN':'AUTO'}</span></div>`;}).join('');
}
function openDev(k){
 const s=LS, R=s.relay||[], M=s.rmode||[]; let title='', body='';
 // Strom-an/aus-Block + Modus-Zeile für eine Steckdose
 const pwr=(rel,a,b)=>`<div class="onoff">
   <button class="btn ${R[rel]?'':'gray'}" onclick="relay(${rel},1);closeDev()">${a}</button>
   <button class="btn ${R[rel]?'gray':''}" onclick="relay(${rel},0);closeDev()">${b}</button></div>`;
 const autoLnk=rel=>M[rel]?`<div class="dvnote"><a href="#" onclick="relayAuto(${rel});closeDev();return false">↩ Steckdose auf Automatik</a></div>`:'';
 if(k[0]==='r'){const i=+k.slice(1), on=R[i], mode=M[i], sch=(s.rsched||[])[i]||0;
  title='🔌 '+RN[i]+' · Steckdose '+(i+1);
  body=`${pwr(i,'Einschalten','Ausschalten')}
    <div class="dvnote" style="margin-top:0">Status: <b style="color:var(--fg)">${on?'AN':'aus'}</b> · Modus: <b style="color:var(--fg)">${mode?'MANUELL (Override)':'AUTO (Regelung)'}</b>${sch?` · Zeitplan: <b style="color:var(--fg)">⏱ ${sch==1?'Tagesplan':'Zyklus'}</b>`:''}</div>
    ${sch?'<div class="dvnote">Zeitplan in den <a href="/settings#dev">Einstellungen</a> · Priorität: Manuell &gt; Zeitplan &gt; Regelung</div>':''}
    ${mode?`<div style="margin-top:12px"><button class="btn gray" onclick="relayAuto(${i});closeDev()">↩ Auf Automatik zurück</button></div>`:'<div class="dvnote">Wird von der Klimaregelung gesteuert.</div>'}`;
 } else if(k==='l0'||k==='l1'){const ch=k==='l0'?0:1, st=(s.lstep||[])[ch]||0;
  title='💡 Licht '+(ch+1);
  body=`${pwr(ch,'Einschalten','Ausschalten')}
    <div class="dvrow"><b>Helligkeit (Stufe 0–10)</b><span style="color:var(--mut)" id="dvv">Stufe ${st}</span></div>
    <input type="range" min="0" max="10" step="1" value="${st}" oninput="$('dvv').textContent='Stufe '+this.value;setLight(${ch},this.value)">
    <div class="dvnote">Strom: <b style="color:var(--fg)">${R[ch]?'AN':'aus'}</b> · Stufe 0 schaltet auch den Strom ab.</div>
    <div class="dvnote">In der Dunkelphase schaltet die Regelung die Lampe immer stromlos.</div>${autoLnk(ch)}`;
 } else if(k==='fan'){const fman=('ifan_man'in s)&&s.ifan_man>=0, v='ifan'in s?s.ifan:0; title='🌀 Abluft (Lüfter)';
  body=`${pwr(DREL.fan,'Strom an','Strom aus')}${autoLnk(DREL.fan)}
   <div class="dvrow" style="margin-top:10px"><b>Drehzahl</b><span style="color:var(--mut)" id="dvv">${v}% · ${fman?'Manuell':'Auto'}</span></div>
   <input type="range" min="0" max="100" value="${v}" oninput="$('dvv').textContent=this.value+'% · Manuell';setIfan(this.value)">
   <div style="margin-top:10px"><button class="btn gray" onclick="ifanAuto()">↩ Auto (Regelung)</button></div>`;
 } else if(k==='humid'){const hman=('humid_man'in s)&&s.humid_man>=0; title='💧 Luftbefeuchter';
  body=`${pwr(DREL.humid,'Strom an','Strom aus')}${autoLnk(DREL.humid)}
   <div class="dvrow" style="margin-top:10px"><b>Nebelstufe</b><span style="color:var(--mut)" id="dvv">${hman?('Stufe '+s.humid_man):'Auto (VPD)'}</span></div>
   <input type="range" min="0" max="4" value="${hman?s.humid_man:0}" oninput="$('dvv').textContent='Stufe '+this.value;setHumid(this.value)">
   <div class="dvnote" style="margin-top:2px">0 = aus · 1–4 = Nebelstufe</div>
   <div style="margin-top:10px"><button class="btn gray" onclick="humidAuto()">↩ Auto (VPD-Regelung)</button></div>`;
 } else if(k==='clip'){const sw=s.clip_schwenk||0, st=s.clip_stufe||0; title='🪭 Clip-Fan';
  body=`${pwr(DREL.clip,'Strom an','Strom aus')}${autoLnk(DREL.clip)}
   <div class="dvrow" style="margin-top:10px"><b>Stufe</b><span style="color:var(--mut)"><span id="clipstv">${st}</span>/10</span></div>
   <input id="clipst" type="range" min="0" max="10" value="${st}" oninput="$('clipstv').textContent=this.value" onchange="sendClip()">
   <div style="margin-top:10px;display:flex;gap:16px;align-items:center;flex-wrap:wrap">
    <label style="color:var(--mut)">Schwenk <select id="clipsw" onchange="sendClip()">
     <option value="0" ${sw==0?'selected':''}>aus</option><option value="5" ${sw==5?'selected':''}>45°</option><option value="10" ${sw==10?'selected':''}>90°</option></select></label>
    <label style="color:var(--mut);display:flex;align-items:center;gap:8px"><input type="checkbox" id="clipnat" onchange="sendClip()" ${s.clip_nat?'checked':''}> Natural Wind</label>
   </div>`;
 }
 $('dvtitle').textContent=title; $('dvbody').innerHTML=body; $('devmodal').className='modal';
}
function closeDev(){$('devmodal').className='modal hide';setTimeout(load,600);}
function setStadium(ch,s){post('/api/stage?ch='+ch+'&stg='+s).then(reload(300));}
// Bestätigungsdialog gegen versehentliches Verstellen
let _cfmY=null,_cfmN=null;
function askConfirm(text,onYes,onNo){_cfmY=onYes;_cfmN=onNo||null;$('cfmtext').innerHTML=text;$('cfm').className='modal';}
function cfmYes(){$('cfm').className='modal hide';const f=_cfmY;_cfmY=_cfmN=null;if(f)f();}
function cfmNo(){$('cfm').className='modal hide';const f=_cfmN;_cfmY=_cfmN=null;if(f)f();}
function confirmStadium(ch,sel){const s=+sel.value;
 sel.blur();   // Fokus lösen, sonst blockiert das fokussierte Dropdown dauerhaft das Neuzeichnen der Karte
 const c=(LS.chambers||[])[ch]||{};
 askConfirm('Profil <b>Kammer '+(ch?'B':'A')+'</b> auf <b>'+(s?ST[s]:'Grow-Plan')+'</b> ändern?',
  ()=>setStadium(ch,s),
  ()=>{sel.value=(c.pl&&!c.stgov)?0:(c.sprof||9);});}
function ackAlarm(){post('/api/ack').then(reload(300));}
async function chamberAuto(ch){if(await post('/api/chamber?ch='+ch+'&auto=1'))setTimeout(load,400);}
const hhmm=m=>String(Math.floor(m/60)).padStart(2,'0')+':'+String(m%60).padStart(2,'0');

let _alogT=0;
async function renderAlarmLog(){
 if(window._tab!=='hist'||Date.now()-_alogT<20000)return; _alogT=Date.now();
 let ev;try{const r=await fetch('/api/alarmlog');if(!r.ok)return;ev=await r.json();}catch(e){return;}
 const has=ev&&ev.length;$('alogcard').classList.toggle('hide',!has);if(!has)return;
 const TN={temp:'🌡 Temperatur',mold:'💧 Feuchte/Schimmel',co2:'CO₂',sensor:'⚠ Sensor-Ausfall',light:'💡 Lampe',water:'💧 Wasserwert'};
 $('alog').innerHTML=ev.slice(0,24).map(e=>{const d=new Date(e.ts*1000).toLocaleString('de-DE',{day:'2-digit',month:'2-digit',hour:'2-digit',minute:'2-digit'});return `<div><span style="min-width:96px">${d}</span><span class="sp">${TN[e.type]||e.type}</span><b style="color:${e.on?C_BAD:C_OK}">${e.on?'ausgelöst':'normalisiert'}</b></div>`;}).join('');
}
const dur=t=>t<3600?Math.round(t/60)+' min':t<86400?(t/3600).toFixed(1).replace('.',',')+' h':Math.round(t/86400)+' T';

let _fails=0,_busy=false;
async function load(){
 if(_busy)return;_busy=true;   // nie zwei Status-Abfragen gleichzeitig (schwaches WLAN → Stau)
 let s;
 try{const ac=new AbortController(),to=setTimeout(()=>ac.abort(),8000);
  s=await(await fetch('/api/status',{cache:'no-store',signal:ac.signal})).json();clearTimeout(to);_fails=0;}
 catch(e){_fails++;}
 _busy=false;
 $('offline').classList.toggle('hide',_fails<2);
 if(!s)return;
 LS=s; const D='—';
 // clock
 if(s.now)$('clock').textContent=new Date(s.now*1000).toLocaleString('de-DE',{weekday:'short',day:'2-digit',month:'2-digit',hour:'2-digit',minute:'2-digit'})+(s.is_day?' ☀':' 🌙');
 // alarm
 const al=[];if(s.alarm_temp)al.push('Temperatur');if(s.alarm_mold)al.push('Feuchte/Schimmel');if(s.alarm_co2)al.push('CO₂');if(s.alarm_sensor)al.push('Sensor-Ausfall');if(s.alarm_light)al.push('💡 Lampe aus/defekt?');if(s.alarm_water)al.push('💧 Wasserwert');
 const ab=$('alarm');if(al.length){ab.className='alarm';ab.innerHTML='<span>⚠ Alarm: '+al.join(', ')+'</span><span class="sp"></span><button class="btn gray sm" onclick="ackAlarm()">🔕 Quittieren</button>';}else ab.className='alarm hide';
 const acb=$('acb');if(s.ac_demand){acb.className='info';acb.textContent='❄ Klima läuft — '+(['','kühlen','entfeuchten','kühlen + entfeuchten'][s.ac_mode]||'aktiv')+' (Free-Cooling reicht nicht)';}else acb.className='info hide';
 // Warnbanner: Klima-Automatik ausgeschaltet → Profile/Regelung wirkungslos (Vorfall 2026-06-12)
 const ao=$('autooff');const offs=(s.chambers||[]).map((c,i)=>c.auto===false?i:-1).filter(i=>i>=0);
 if(offs.length){ao.className='alarm';ao.innerHTML='<span>⛔ Klima-Automatik AUSGESCHALTET:</span> '+offs.map(i=>'<span>Kammer '+'AB'[i]+'</span>').join(' + ')+' <span style="font-weight:400">— Profile, Befeuchter, Abluft & Lichtplan sind wirkungslos!</span><span class="sp"></span>'+offs.map(i=>`<button class="btn gray sm" onclick="chamberAuto(${i})">Kammer ${'AB'[i]} einschalten</button>`).join('');}
 else ao.className='alarm hide';
 renderGrows();
 renderChambers(s);
 // globale Sensoren (+ Bewässerungs-Status)
 const tago=e=>dur(Math.max(0,(s.now||0)-e));
 const wnx=s.wat_next?new Date(s.wat_next*1000).toLocaleString('de-DE',{weekday:'short',hour:'2-digit',minute:'2-digit'}):'';
 const wrg=[s.wat_last?'zuletzt vor '+tago(s.wat_last):'noch nie gegossen',wnx?'nächste '+wnx:''].filter(x=>x).join(' · ');
 $('klima').innerHTML=[
  ['CO₂',s.co2_ok?fmt(s.co2,0):D,'ppm',s.co2_ok?co2col(s.co2):'','350–1500 ppm'],
  ['PPFD',s.par_ok?fmt(s.ppfd,0):D,'µmol','',''],
  ['DLI',fmt(s.dli,2),'mol',(s.dli_tgt>0&&s.dli>=s.dli_tgt)?C_OK:'',s.dli_tgt>0?('Ziel '+s.dli_tgt+' mol → Drossel'):''],
  ['Substrat F',s.soil_ok?fmt(s.soil_m,1):D,'%',s.soil_ok?clr(s.soil_m,40,70,10):'','40–70 %'],
  ['Substrat EC',s.soil_ok?fmt(s.soil_ec,2):D,'mS',s.soil_ok?clr(s.soil_ec,0.8,2.5,0.6):'','0,8–2,5 mS'],
  ['Substrat T',s.soilt_ok?fmt(s.soil_t,1):D,'°C',s.soilt_ok?clr(s.soil_t,18,26,3):'','18–26 °C'],
  ['💧 Bewässerung',s.wat_on?'läuft':(s.wat_mode?['','Intervall','Substrat'][s.wat_mode]:'Aus'),'',s.wat_on?C_OK:(s.wat_mode?'':'var(--mut)'),wrg],
  ['Dachboden T',s.attic_ok?fmt(s.attic_t,1):D,'°C','',''],
  ['Dachboden F',s.attic_ok?fmt(s.attic_rh,1):D,'%','',''],
  ['Klimaanlage',s.ac_demand?(['aus','kühlen','entfeucht.','kühl+ent'][s.ac_mode]||'an'):'aus','',s.ac_demand?C_WARN:C_OK,'']
 ].map(tile).join('');
 // Wasserwerte (RDWC) — Tab nur zeigen, wenn der iHub schon mal Werte von HA empfangen hat.
 // Jede Kachel ist klickbar → Verlauf (History-Kanal aus WCHARTDEFS).
 const w=s.water, hasW=!!(w&&(w.ph_ok||w.ec_ok||w.orp_ok||w.temp_ok));
 navShow('water',hasW);
 if(hasW){
  $('waterstale').classList.toggle('hide',!!w.fresh);
  const wv=(ok,val,dec)=>ok?fmt(val,dec):D;
  $('water').innerHTML=[
   ['pH 📈',wv(w.ph_ok,w.ph,2),'',w.ph_ok?clr(w.ph,5.8,6.2,0.4):'','Ziel 5,8–6,2','openWater(0)'],
   ['Wassertemp 📈',wv(w.temp_ok,w.temp,1),'°C',w.temp_ok?clr(w.temp,18,20,2):'','Ziel 18–20 °C','openWater(2)'],
   ['ORP 📈',wv(w.orp_ok,w.orp,0),'mV',w.orp_ok?clr(w.orp,350,450,80):'','Ziel 350–450 mV','openWater(1)'],
   ['EC 📈',wv(w.ec_ok,w.ec,2),'mS','','phasenabh.','openWater(3)'],
   ['TDS 📈',wv(w.tds_ok,w.tds,0),'ppm','','','openWater(4)'],
   ['Salinität 📈',wv(w.sal_ok,w.sal,0),'ppm','','','openWater(5)'],
   ['Dichte 📈',wv(w.sg_ok,w.sg,3),'','','SG','openWater(6)']
  ].map(tile).join('');
 }else if(window._tab==='water')showTab('over');
 // power
 $('power').innerHTML=[
  ['Leistung',s.pw_ok?fmt(s.power,0):D,'W','',''],
  ['Spannung',s.pw_ok?fmt(s.voltage,1):D,'V',s.pw_ok?clr(s.voltage,220,245,10):'','220–245 V'],
  ['Strom',s.pw_ok?fmt(s.current,2):D,'A','',''],
  ['Energie',s.pw_ok?fmt(s.energy,2):D,'kWh','','']
 ].map(tile).join('');
 push(s);renderCharts();renderWaterCharts();renderAlarmLog();
 renderDevices(s);
 // Fußzeile: Diagnose auf einen Blick (Neustart-Ursache/Laufzeit, siehe Reboot-Diagnose)
 $('foot').textContent='Firmware '+(s.build||'?')+(s.up!=null?' · Laufzeit '+dur(s.up):'')+(s.rst?' · letzter Neustart: '+s.rst:'')+(s.heap?' · Heap '+Math.round(s.heap/1024)+' kB':'');
}
buildNav([{id:'over',label:'Übersicht',icon:'over'},{id:'dev',label:'Geräte',icon:'plug'},{id:'water',label:'Wasser',icon:'drop',hide:1},{id:'hist',label:'Verlauf',icon:'chart'},{href:'/settings',label:'Einstellungen',icon:'gear',end:1}],
 ()=>{renderCharts();renderWaterCharts();renderAlarmLog();});
// Abfrage-Schleife: nächste Abfrage erst NACH der Antwort planen; im Hintergrund-Tab pausieren.
async function tick(){if(!document.hidden)await load();setTimeout(tick,3000);}
document.addEventListener('visibilitychange',()=>{if(!document.hidden)load();});
window.addEventListener('resize',()=>{renderCharts();renderWaterCharts();});
tick();
</script></body></html>)HTML";
