#pragma once
// Web pages served on WEB_PORT.
// Placeholders replaced by the firmware: %LANG% %NAME% %APP% %VER% %TMIN% %TMAX%

// ------------------------------------------------------------------
// Common head: icons and web app settings (iPhone/Android)
// ------------------------------------------------------------------
#define WEB_HEAD R"HEAD(<!DOCTYPE html>
<html><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<link rel="apple-touch-icon" href="/apple-touch-icon.png">
<link rel="icon" type="image/png" href="/favicon.png">
<link rel="manifest" href="/manifest.json">
<meta name="apple-mobile-web-app-capable" content="yes">
<meta name="mobile-web-app-capable" content="yes">
<meta name="apple-mobile-web-app-title" content="%APP%">
<meta name="apple-mobile-web-app-status-bar-style" content="default">
<meta name="theme-color" content="#f2f2f7" media="(prefers-color-scheme: light)">
<meta name="theme-color" content="#000000" media="(prefers-color-scheme: dark)">
<title>%APP%</title>
<style>)HEAD"

// ------------------------------------------------------------------
// Common style
// ------------------------------------------------------------------
#define WEB_CSS R"CSS(
*{box-sizing:border-box}
body{font-family:-apple-system,system-ui,sans-serif;background:#f2f2f7;margin:0;color:#1c1c1e;
 padding:calc(16px + env(safe-area-inset-top)) 16px calc(16px + env(safe-area-inset-bottom));-webkit-tap-highlight-color:transparent}
.card{max-width:440px;margin:0 auto 14px;background:#fff;border-radius:14px;padding:18px;box-shadow:0 1px 3px rgba(0,0,0,.08)}
h1{font-size:22px;margin:0}.sub{color:#8e8e93;font-size:13px;margin-top:2px}
.lbl{font-size:13px;color:#8e8e93;text-transform:uppercase;letter-spacing:.4px;margin:0 0 8px}
.foot{max-width:440px;margin:0 auto;display:flex;justify-content:space-between;font-size:14px}
a{color:#007aff;text-decoration:none}
.err{color:#ff3b30}.ok{color:#34c759}
button{font:inherit;cursor:pointer}
@media(prefers-color-scheme:dark){body{background:#000;color:#f2f2f7}.card{background:#1c1c1e;box-shadow:none}}
)CSS"

// ------------------------------------------------------------------
// Control page
// ------------------------------------------------------------------
static const char CONTROL_PAGE[] = WEB_HEAD WEB_CSS R"HTML(
.top{display:flex;justify-content:space-between;align-items:center}
.pwr{width:64px;height:64px;border-radius:50%;border:0;background:#e5e5ea;color:#8e8e93;font-size:28px}
.pwr.on{background:#34c759;color:#fff}
.temps{display:flex;justify-content:space-between;align-items:center;margin-top:6px}
.room{font-size:14px;color:#8e8e93}
.set{display:flex;align-items:center;justify-content:center;gap:18px}
.set button{width:52px;height:52px;border-radius:50%;border:0;background:#e5e5ea;font-size:26px;color:#007aff}
.set .v{font-size:48px;font-weight:300;min-width:120px;text-align:center}
.seg{display:grid;gap:6px}
.seg button{border:0;border-radius:10px;padding:10px 4px;background:#e5e5ea;font-size:14px;color:inherit}
.seg button.sel{background:#007aff;color:#fff}
.row{display:flex;justify-content:space-between;align-items:center}
.sw{width:51px;height:31px;border-radius:16px;border:0;background:#e5e5ea;position:relative}
.sw::after{content:'';position:absolute;top:2px;left:2px;width:27px;height:27px;border-radius:50%;background:#fff;transition:.2s;box-shadow:0 1px 3px rgba(0,0,0,.3)}
.sw.on{background:#34c759}.sw.on::after{left:22px}
.dis{opacity:.45;pointer-events:none}
#status{font-size:13px;margin-top:8px;min-height:18px}
@media(prefers-color-scheme:dark){.pwr,.set button,.seg button,.sw{background:#2c2c2e}}
</style></head><body>

<div class="card">
  <div class="top">
    <div><h1>%NAME%</h1><div class="sub" id="state">…</div></div>
    <button class="pwr" id="pwr" aria-label="power">&#x23FB;</button>
  </div>
  <div id="status"></div>
</div>

<div class="card" id="cTemp">
  <div class="temps"><p class="lbl" data-t="setpoint"></p><span class="room" id="room"></span></div>
  <div class="set">
    <button id="tm">&minus;</button><span class="v" id="tv">--</span><button id="tp">+</button>
  </div>
</div>

<div class="card" id="cMode">
  <p class="lbl" data-t="mode"></p>
  <div class="seg" style="grid-template-columns:repeat(5,1fr)" id="mode"></div>
</div>

<div class="card" id="cFan">
  <p class="lbl" data-t="fan"></p>
  <div class="seg" style="grid-template-columns:repeat(5,1fr)" id="fan"></div>
</div>

<div class="card" id="cEco">
  <div class="row"><span data-t="eco"></span><button class="sw" id="eco"></button></div>
</div>

<div class="foot">
  <span><a id="lst" href="#">Status</a> &middot; <a href="/update" data-t="update"></a> &middot; <a href="/logout" data-t="logout"></a></span>
  <a href="#" id="lang"></a>
</div>

<script>
const LANG='%LANG%',TMIN=%TMIN%,TMAX=%TMAX%;
const TX={
 it:{on:'Acceso',off:'Spento',setpoint:'Temperatura',mode:'Modalità',fan:'Ventola',eco:'Economy',
  update:'Aggiornamento',logout:'Esci',room:'Ambiente',nobus:'Unità non collegata al bus',neterr:'Connessione persa',
  err:'Errore unità',other:'English',
  modes:{auto:'Auto',cool:'Freddo',heat:'Caldo',dry:'Deum.',fan:'Ventola'},
  fans:{auto:'Auto',quiet:'Silenz.',low:'Bassa',med:'Media',high:'Alta'}},
 en:{on:'On',off:'Off',setpoint:'Temperature',mode:'Mode',fan:'Fan',eco:'Economy',
  update:'Update',logout:'Log out',room:'Room',nobus:'Unit not connected to the bus',neterr:'Connection lost',
  err:'Unit error',other:'Italiano',
  modes:{auto:'Auto',cool:'Cool',heat:'Heat',dry:'Dry',fan:'Fan'},
  fans:{auto:'Auto',quiet:'Quiet',low:'Low',med:'Med',high:'High'}}
}[LANG];
const $=id=>document.getElementById(id);
document.querySelectorAll('[data-t]').forEach(e=>e.textContent=TX[e.dataset.t]);
$('lang').textContent=TX.other;
$('lang').onclick=e=>{e.preventDefault();location='/lang?l='+(LANG=='it'?'en':'it')+'&r=/'};
$('lst').href='http://'+location.hostname+'/status';

const MODES=['auto','cool','heat','dry','fan'],FANS=['auto','quiet','low','med','high'];
function seg(id,keys,names,key){const c=$(id);keys.forEach(k=>{const b=document.createElement('button');
 b.textContent=names[k];b.dataset.k=k;b.onclick=()=>send({[key]:k});c.appendChild(b)})}
seg('mode',MODES,TX.modes,'mode');seg('fan',FANS,TX.fans,'fan');

let st=null,pend={};
function val(k){const p=pend[k];return(p&&Date.now()<p.t)?p.v:(st?st[k]:null)}
function render(){
 if(!st)return;
 const on=val('on'),mode=val('mode'),fan=val('fan'),temp=val('temp'),eco=val('eco');
 const s=$('status');
 if(!st.bound){s.textContent=TX.nobus;s.className='err'}
 else if(st.error){s.textContent=TX.err+' '+st.error;s.className='err'}
 else{s.textContent='';s.className=''}
 $('state').textContent=on?TX.on+' · '+TX.modes[mode]:TX.off;
 $('pwr').classList.toggle('on',!!on);
 $('tv').textContent=temp+'°';
 $('room').textContent=TX.room+' '+st.room+'°';
 document.querySelectorAll('#mode button').forEach(b=>b.classList.toggle('sel',!!on&&b.dataset.k==mode));
 document.querySelectorAll('#fan button').forEach(b=>b.classList.toggle('sel',b.dataset.k==fan));
 $('eco').classList.toggle('on',!!eco);
 const tOk=on&&(mode=='auto'||mode=='cool'||mode=='heat');
 $('cTemp').classList.toggle('dis',!st.bound||!tOk);
 ['cMode','cFan','cEco'].forEach(c=>$(c).classList.toggle('dis',!st.bound));
 $('pwr').disabled=!st.bound;
}
async function load(){
 try{const r=await fetch('/api/state',{cache:'no-store'});if(r.status==401){location='/login';return}if(!r.ok)throw 0;st=await r.json();render()}
 catch(e){$('status').textContent=TX.neterr;$('status').className='err'}
}
async function send(p){
 const t=Date.now()+8000;
 for(const k in p){
  if(k=='power')pend.on={v:p[k]==1,t};
  else if(k=='mode'){pend.mode={v:p[k],t};pend.on={v:true,t}}
  else if(k=='eco')pend.eco={v:p[k]==1,t};
  else if(k=='temp')pend.temp={v:+p[k],t};
  else pend[k]={v:p[k],t};
 }
 render();
 try{const r=await fetch('/api/set',{method:'POST',body:new URLSearchParams(p)});if(r.status==401)location='/login'}catch(e){}
}
$('pwr').onclick=()=>send({power:val('on')?0:1});
$('tm').onclick=()=>{const v=val('temp');if(v>TMIN)send({temp:v-1})};
$('tp').onclick=()=>{const v=val('temp');if(v<TMAX)send({temp:v+1})};
$('eco').onclick=()=>send({eco:val('eco')?0:1});
load();setInterval(load,2000);
</script></body></html>)HTML";

// ------------------------------------------------------------------
// Firmware update page
// ------------------------------------------------------------------
static const char UPDATE_PAGE[] = WEB_HEAD WEB_CSS R"HTML(
input[type=file]{width:100%;margin:8px 0 16px}
.btn{width:100%;padding:12px;border:0;border-radius:10px;background:#007aff;color:#fff;font-size:16px}
.btn:disabled{background:#c7c7cc}
.bar{height:8px;background:#e5e5ea;border-radius:4px;overflow:hidden;margin-top:16px;display:none}
.fill{height:100%;width:0;background:#34c759;transition:width .2s}
#msg{margin-top:12px;font-size:14px;min-height:20px}
.note{font-size:12px;color:#8e8e93;margin-top:16px}
</style></head><body>
<div class="card">
<h1 data-t="title"></h1>
<div class="sub"><span data-t="installed"></span>: <b>%VER%</b></div>
<input type="file" id="f" accept=".bin">
<button class="btn" id="b" disabled data-t="go"></button>
<div class="bar" id="bar"><div class="fill" id="fill"></div></div>
<div id="msg"></div>
<div class="note" id="note"></div>
</div>
<div class="foot"><a href="/" data-t="back"></a><a href="#" id="lang"></a></div>
<script>
const LANG='%LANG%';
const TX={
 it:{title:'Aggiornamento firmware',installed:'Versione installata',go:'Aggiorna firmware',back:'‹ Comandi',
  other:'English',up:'Caricamento…',done:'Aggiornato. Riavvio in corso…',lost:'Connessione persa',
  note:'Usa il file <b>firmware.bin</b>, non firmware.factory.bin.<br>Durante l\'aggiornamento non togliere corrente all\'unità.',
  E_FACTORY:'Questo è il file factory: scegli firmware.bin',E_AUTH:'Non autorizzato',E_SPACE:'Spazio insufficiente',
  E_IMAGE:'Il file non è un firmware ESP32 valido',E_WRITE:'Errore di scrittura',E_END:'Aggiornamento non riuscito',E_ABORT:'Caricamento interrotto'},
 en:{title:'Firmware update',installed:'Installed version',go:'Update firmware',back:'‹ Controls',
  other:'Italiano',up:'Uploading…',done:'Updated. Restarting…',lost:'Connection lost',
  note:'Use <b>firmware.bin</b>, not firmware.factory.bin.<br>Do not power off the unit during the update.',
  E_FACTORY:'This is the factory file: choose firmware.bin',E_AUTH:'Unauthorized',E_SPACE:'Not enough space',
  E_IMAGE:'Not a valid ESP32 firmware',E_WRITE:'Write error',E_END:'Update failed',E_ABORT:'Upload aborted'}
}[LANG];
const $=id=>document.getElementById(id);
document.querySelectorAll('[data-t]').forEach(e=>e.textContent=TX[e.dataset.t]);
$('note').innerHTML=TX.note;
$('lang').textContent=TX.other;
$('lang').onclick=e=>{e.preventDefault();location='/lang?l='+(LANG=='it'?'en':'it')+'&r=/update'};
const f=$('f'),b=$('b'),m=$('msg'),bar=$('bar'),fill=$('fill');
function say(t,c){m.textContent=t;m.className=c||''}
function errText(r){const [c,d]=(r||'').split('|');return (TX[c]||c||'Error')+(d?': '+d:'')}
f.onchange=()=>{const x=f.files[0];b.disabled=!x;say('');
 if(x&&x.name.includes('factory')){b.disabled=true;say(TX.E_FACTORY,'err')}};
b.onclick=()=>{const x=f.files[0];if(!x)return;b.disabled=f.disabled=true;bar.style.display='block';say(TX.up);
 const fd=new FormData();fd.append('firmware',x,x.name);
 const r=new XMLHttpRequest();r.open('POST','/update');
 r.upload.onprogress=e=>{if(e.lengthComputable){const p=Math.round(e.loaded*100/e.total);fill.style.width=p+'%';say(TX.up+' '+p+'%')}};
 r.onload=()=>{if(r.status==401){location='/login?r=/update';return}if(r.status==200){fill.style.width='100%';say(TX.done,'ok');setTimeout(()=>location.reload(),15000)}
   else{say(errText(r.responseText),'err');b.disabled=f.disabled=false}};
 r.onerror=()=>{say(TX.lost,'err');b.disabled=f.disabled=false};
 r.send(fd)};
</script></body></html>)HTML";

// ------------------------------------------------------------------
// Login page
// ------------------------------------------------------------------
static const char LOGIN_PAGE[] = WEB_HEAD WEB_CSS R"HTML(
.logo{display:block;width:84px;height:84px;border-radius:19px;margin:24px auto 12px;box-shadow:0 2px 8px rgba(0,0,0,.15)}
h1{text-align:center}.sub{text-align:center;margin-bottom:20px}
input[type=password]{width:100%;padding:12px;border-radius:10px;border:1px solid #d1d1d6;font-size:16px;margin-bottom:12px;background:transparent;color:inherit}
.btn{width:100%;padding:12px;border:0;border-radius:10px;background:#007aff;color:#fff;font-size:16px}
#msg{text-align:center;margin-top:12px;font-size:14px;min-height:20px}
.foot{justify-content:center}
</style></head><body>
<img class="logo" src="/apple-touch-icon.png" alt="">
<div class="card">
<h1>%NAME%</h1><div class="sub" data-t="sub"></div>
<form method="POST" action="/login">
<input type="hidden" name="r" id="r">
<input type="password" name="p" id="p" autocomplete="current-password" autofocus>
<button class="btn" type="submit" data-t="go"></button>
</form>
<div id="msg" class="err"></div>
</div>
<div class="foot"><a href="#" id="lang"></a></div>
<script>
const LANG='%LANG%';
const TX={it:{sub:'Inserisci la password',go:'Accedi',bad:'Password errata',other:'English',ph:'Password'},
          en:{sub:'Enter the password',go:'Sign in',bad:'Wrong password',other:'Italiano',ph:'Password'}}[LANG];
const $=id=>document.getElementById(id),q=new URLSearchParams(location.search);
document.querySelectorAll('[data-t]').forEach(e=>e.textContent=TX[e.dataset.t]);
$('p').placeholder=TX.ph;$('r').value=q.get('r')||'/';
if(q.get('e'))$('msg').textContent=TX.bad;
$('lang').textContent=TX.other;
$('lang').onclick=e=>{e.preventDefault();location='/lang?l='+(LANG=='it'?'en':'it')+'&r='+encodeURIComponent('/login'+location.search)};
</script></body></html>)HTML";
