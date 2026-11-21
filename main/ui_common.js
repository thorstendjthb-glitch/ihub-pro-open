// ui_common.js — gemeinsame Helfer für Dashboard + Einstellungen.
// Wird von gzip_dashboard.py an der Marke COMMON_JS in beide Seiten eingesetzt.

// API-Schutz: gespeicherten Token automatisch an /api-Aufrufe anhängen; bei 401 einmal nachfragen.
(()=>{const _f=window.fetch.bind(window);window.fetch=(u,o)=>{try{const k=localStorage.getItem('apikey');if(k&&typeof u==='string'&&u.startsWith('/api'))u+=(u.includes('?')?'&':'?')+'key='+encodeURIComponent(k);}catch(e){}
 return _f(u,o).then(r=>{if(r.status===401&&!window._keyAsk){window._keyAsk=1;const t=prompt('API-Schutz aktiv — Token eingeben (siehe Einstellungen):');if(t){localStorage.setItem('apikey',t.trim());location.reload();}}return r;});};})();

const $=id=>document.getElementById(id);

// Logo (Cannabis-Blatt) als SVG-Symbol + Toast-Element einmalig in die Seite hängen.
document.body.insertAdjacentHTML('afterbegin',`<svg width="0" height="0" style="position:absolute"><symbol id="leaf" viewBox="-56 -58 112 68"><g fill="currentColor">
<path d="M0 0 Q-3.6 -29 0 -54 Q3.6 -29 0 0Z"/>
<path d="M0 0 Q-3.4 -26 0 -47 Q3.4 -26 0 0Z" transform="rotate(31)"/><path d="M0 0 Q-3.4 -26 0 -47 Q3.4 -26 0 0Z" transform="rotate(-31)"/>
<path d="M0 0 Q-3 -19 0 -35 Q3 -19 0 0Z" transform="rotate(60)"/><path d="M0 0 Q-3 -19 0 -35 Q3 -19 0 0Z" transform="rotate(-60)"/>
<path d="M0 0 Q-2.4 -12 0 -22 Q2.4 -12 0 0Z" transform="rotate(85)"/><path d="M0 0 Q-2.4 -12 0 -22 Q2.4 -12 0 0Z" transform="rotate(-85)"/>
<rect x="-1" y="0" width="2" height="9" rx="1"/></g></symbol></svg><div id="toast"></div>`);

// Icons (24er-Raster, nur Linien) für die Navigation.
const IC={
 over:'M3 3h7v7H3zM14 3h7v7h-7zM14 14h7v7h-7zM3 14h7v7H3z',
 plug:'M9 2v6M15 2v6M6 8h12v4a6 6 0 0 1-12 0zM12 18v4',
 drop:'M12 2.7l5.7 5.6a8 8 0 1 1-11.3 0z',
 chart:'M3 3v18h18M7 14l4-4 3 3 5-6',
 gear:'M4 21v-7M4 10V3M12 21v-9M12 8V3M20 21v-5M20 12V3M1 14h6M9 8h6M17 16h6',
 grow:'M12 22V11M12 11C12 7 9 4 4 4c0 5 3 8 8 7M12 14c0-3 3-6 8-6 0 5-3 7-8 6',
 temp:'M14 14.8V4a2 2 0 0 0-4 0v10.8a4 4 0 1 0 4 0z',
 chip:'M5 5h14v14H5zM9 9h6v6H9zM9 1v4M15 1v4M9 19v4M15 19v4M1 9h4M1 15h4M19 9h4M19 15h4',
 back:'M19 12H5M12 19l-7-7 7-7'
};
const ic=n=>`<svg class="ic" viewBox="0 0 24 24"><path d="${IC[n]}"/></svg>`;

// Navigation: items = [{id,label,icon}] für Tabs dieser Seite bzw. {href,label,icon} für Links.
// Tabs sind <section data-tab="id">; der aktive Tab steht im URL-Hash (bleibt beim Neuladen).
let _tabs=[],_onTab=null;
function buildNav(items,onTab){
 _tabs=items.filter(i=>i.id).map(i=>i.id);_onTab=onTab||null;
 $('nav').innerHTML=items.map(i=>`<a ${i.href?`href="${i.href}"`:`href="#${i.id}" data-nav="${i.id}"`}${i.end?' class="end"':''}${i.hide?' style="display:none"':''}>${ic(i.icon)}<span>${i.label}</span></a>`).join('');
 window.addEventListener('hashchange',()=>showTab(location.hash.slice(1)));
 showTab(location.hash.slice(1));
}
function showTab(id){
 if(!_tabs.includes(id))id=_tabs[0];
 document.querySelectorAll('section[data-tab]').forEach(s=>s.classList.toggle('hide',s.dataset.tab!==id));
 document.querySelectorAll('#nav a[data-nav]').forEach(a=>a.classList.toggle('on',a.dataset.nav===id));
 window._tab=id;
 if(_onTab)_onTab(id);
}
function navShow(id,on){const a=document.querySelector(`#nav a[data-nav="${id}"]`);if(a)a.style.display=on?'':'none';}

let _toastT=0;
function toast(msg,err){const t=$('toast');t.textContent=msg;t.className=err?'on err':'on';clearTimeout(_toastT);_toastT=setTimeout(()=>t.className='',err?4000:2200);}

// POST mit Fehlermeldung (statt stillem Scheitern). Liefert true bei Erfolg.
async function post(u,body){
 try{const r=await fetch(u,{method:'POST',body});if(!r.ok){toast('Fehler '+r.status+' — nicht übernommen',1);return false;}return true;}
 catch(e){toast('Keine Verbindung zum iHub',1);return false;}
}
