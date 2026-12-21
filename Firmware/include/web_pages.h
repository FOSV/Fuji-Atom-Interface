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
.hide{display:none}
.banner{border:2px solid #007aff}
.banner p{margin:0 0 12px;font-size:15px}
.btns{display:flex;gap:8px}
.btns button,.act{flex:1;border:0;border-radius:10px;padding:10px;font-size:15px;background:#e5e5ea;color:inherit}
.btns .pri{background:#007aff;color:#fff}
.act{width:100%;margin-top:12px;color:#007aff}
@media(prefers-color-scheme:dark){.pwr,.set button,.seg button,.sw,.btns button,.act{background:#2c2c2e}.btns .pri{background:#0a84ff}}
</style></head><body>

<div class="card">
  <div class="top">
    <div><h1>%NAME%</h1><div class="sub" id="state">…</div></div>
    <button class="pwr" id="pwr" aria-label="power">&#x23FB;</button>
  </div>
  <div id="status"></div>
</div>

<div class="card banner hide" id="cNew">
  <p id="newTxt"></p>
  <div class="btns"><button class="pri" id="newYes"></button><button id="newNo"></button></div>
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

<div class="card hide" id="cLouver">
  <p class="lbl" data-t="louvers"></p>
  <div class="row hide" id="rSwing"><span data-t="swing"></span><button class="sw" id="swing"></button></div>
  <button class="act hide" id="step" data-t="step"></button>
</div>

<div class="foot">
  <a href="/settings" data-t="settings"></a>
  <a href="#" id="lang"></a>
</div>

<script>
const LANG='%LANG%',TMIN=%TMIN%,TMAX=%TMAX%;
const TX={
 it:{on:'Acceso',off:'Spento',setpoint:'Temperatura',mode:'Modalità',fan:'Ventola',eco:'Economy',
  settings:'Impostazioni',louvers:'Alette',swing:'Oscillazione',step:'Sposta alette',
  newf:'Rilevata una nuova funzione: ',newq:'. Vuoi abilitarla? L\'Atom si riavvierà.',yes:'Abilita',no:'Non ora',restarting:'Riavvio in corso…',
  update:'Aggiornamento',logout:'Esci',room:'Ambiente',nobus:'Unità non collegata al bus',neterr:'Connessione persa',
  err:'Errore unità',other:'English',
  modes:{auto:'Auto',cool:'Freddo',heat:'Caldo',dry:'Deum.',fan:'Ventola'},
  fans:{auto:'Auto',quiet:'Silenz.',low:'Bassa',med:'Media',high:'Alta'}},
 en:{on:'On',off:'Off',setpoint:'Temperature',mode:'Mode',fan:'Fan',eco:'Economy',
  settings:'Settings',louvers:'Louvers',swing:'Swing',step:'Move louvers',
  newf:'New feature detected: ',newq:'. Enable it? The Atom will restart.',yes:'Enable',no:'Not now',restarting:'Restarting…',
  update:'Update',logout:'Log out',room:'Room',nobus:'Unit not connected to the bus',neterr:'Connection lost',
  err:'Unit error',other:'Italiano',
  modes:{auto:'Auto',cool:'Cool',heat:'Heat',dry:'Dry',fan:'Fan'},
  fans:{auto:'Auto',quiet:'Quiet',low:'Low',med:'Med',high:'High'}}
}[LANG];
const $=id=>document.getElementById(id);
document.querySelectorAll('[data-t]').forEach(e=>e.textContent=TX[e.dataset.t]);
$('newYes').textContent=TX.yes;$('newNo').textContent=TX.no;
$('lang').textContent=TX.other;
$('lang').onclick=e=>{e.preventDefault();location='/lang?l='+(LANG=='it'?'en':'it')+'&r=/'};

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
 const F=st.feat||{},sw=val('swing');
 $('cLouver').classList.toggle('hide',!(F.swing&&F.swing.on)&&!(F.louver&&F.louver.on));
 $('rSwing').classList.toggle('hide',!(F.swing&&F.swing.on));
 $('step').classList.toggle('hide',!(F.louver&&F.louver.on));
 $('swing').classList.toggle('on',!!sw);
 const nf=Object.keys(F).find(k=>F[k].det&&!F[k].on&&!F[k].dis);
 $('cNew').classList.toggle('hide',!nf);
 if(nf){$('newTxt').textContent=TX.newf+F[nf].name+TX.newq;$('cNew').dataset.f=nf}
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
  else if(k=='swing')pend.swing={v:p[k]==1,t};
  else if(k=='step')continue;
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
$('swing').onclick=()=>send({swing:val('swing')?0:1});
$('step').onclick=()=>send({step:1});
async function feat(p){try{const r=await fetch('/api/feature',{method:'POST',body:new URLSearchParams(p)});return await r.json()}catch(e){return{}}}
$('newYes').onclick=async()=>{const f=$('cNew').dataset.f;$('newTxt').textContent=TX.restarting;
 document.querySelectorAll('#cNew button').forEach(b=>b.disabled=true);
 await feat({f,on:1});setTimeout(()=>location.reload(),12000)};
$('newNo').onclick=async()=>{const f=$('cNew').dataset.f;$('cNew').classList.add('hide');await feat({f,dismiss:1});load()};
load();setInterval(()=>{if(!document.hidden)load()},2000);
document.addEventListener('visibilitychange',()=>{if(!document.hidden)load()});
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

// ------------------------------------------------------------------
// Settings page
// ------------------------------------------------------------------
static const char SETTINGS_PAGE[] = WEB_HEAD WEB_CSS R"HTML(
.row{display:flex;justify-content:space-between;align-items:center;gap:12px;padding:10px 0;border-top:1px solid #e5e5ea}
.row:first-of-type{border-top:0}
.row .t{font-size:16px}.row .d{font-size:13px;color:#8e8e93;margin-top:2px}
.sw{flex:none;width:51px;height:31px;border-radius:16px;border:0;background:#e5e5ea;position:relative}
.sw::after{content:'';position:absolute;top:2px;left:2px;width:27px;height:27px;border-radius:50%;background:#fff;transition:.2s;box-shadow:0 1px 3px rgba(0,0,0,.3)}
.sw.on{background:#34c759}.sw.on::after{left:22px}
.tag{display:inline-block;font-size:11px;padding:2px 6px;border-radius:6px;background:#e5e5ea;color:#8e8e93;margin-left:6px;vertical-align:middle}
.tag.det{background:#ff9f0a;color:#fff}
.note{font-size:12px;color:#8e8e93;margin-top:8px}
.link{display:block;padding:10px 0;border-top:1px solid #e5e5ea}.link:first-of-type{border-top:0}
.act{width:100%;border:0;border-radius:10px;padding:10px;font-size:15px;background:#e5e5ea;color:#007aff;margin-top:8px}
#msg{font-size:14px;min-height:18px;text-align:center;margin-bottom:10px}
.hstat{display:flex;align-items:center;gap:8px;font-size:16px}
.dot{width:10px;height:10px;border-radius:50%;background:#8e8e93;flex:none}.dot.ok{background:#34c759}.dot.no{background:#ff9f0a}
.qr{display:block;width:180px;height:180px;margin:16px auto 8px;border-radius:8px;background:#fff}
.code{text-align:center;font:600 22px ui-monospace,Menlo,monospace;letter-spacing:2px;margin:4px 0 12px}
.pri{display:block;text-align:center;padding:12px;border-radius:10px;background:#007aff;color:#fff!important;font-size:16px;margin-top:8px}
.inrow{display:flex;gap:8px;margin-top:8px}
.inrow input{flex:1;min-width:0;padding:10px;border-radius:10px;border:1px solid #d1d1d6;font:16px ui-monospace,Menlo,monospace;background:transparent;color:inherit}
.inrow button{border:0;border-radius:10px;padding:10px 12px;font-size:15px;background:#e5e5ea;color:#007aff}
.danger{color:#ff3b30!important}
.hide{display:none}
@media(prefers-color-scheme:dark){.sw,.act,.tag,.inrow button{background:#2c2c2e}.row,.link{border-color:#38383a}.inrow input{border-color:#38383a}}
</style></head><body>
<div class="card"><h1 data-t="title"></h1><div class="sub">%NAME% &middot; %VER%</div></div>
<div id="msg"></div>

<div class="card">
  <p class="lbl">HomeKit</p>
  <div class="hstat"><span class="dot" id="hdot"></span><span id="hstat">…</span></div>
  <div class="d note" id="hsub"></div>
  <div id="pairBox" class="hide">
    <img class="qr hide" id="qr" alt="QR">
    <div class="code" id="code"></div>
    <a class="pri hide" id="addHome" href="#" data-t="addHome"></a>
    <div class="note" id="pairNote"></div>
  </div>
  <div class="row" style="border-top:1px solid #e5e5ea;margin-top:12px;display:block">
    <div class="t" data-t="newCode"></div>
    <div class="d" data-t="newCodeD"></div>
    <div class="inrow"><input id="codeIn" inputmode="numeric" maxlength="10" placeholder="123-45-678">
      <button id="rnd" data-t="random"></button><button id="saveCode" data-t="save"></button></div>
  </div>
  <button class="act danger" id="unpair" data-t="unpair"></button>
</div>

<div class="card">
  <p class="lbl" data-t="features"></p>
  <div id="feats"></div>
  <div class="note" data-t="featNote"></div>
</div>

<div class="card">
  <p class="lbl" data-t="detection"></p>
  <div class="row"><div><div class="t" data-t="auto"></div><div class="d" data-t="autoD"></div></div><button class="sw" id="autodet"></button></div>
  <button class="act" id="reset" data-t="reset"></button>
</div>

<div class="card">
  <p class="lbl" data-t="diagnostics"></p>
  <div class="row"><div><div class="t" data-t="diag"></div><div class="d" data-t="diagD"></div></div><button class="sw" id="diag"></button></div>
</div>

<div class="card">
  <a class="link" id="lst" href="#" data-t="status"></a>
  <a class="link" href="/update" data-t="update"></a>
  <a class="link" href="#" id="lang"></a>
  <a class="link" href="/logout" data-t="logout"></a>
</div>
<div class="foot"><a href="/" data-t="back"></a></div>

<script>
const LANG='%LANG%';
const TX={
 it:{title:'Impostazioni',features:'Funzioni opzionali',detection:'Riconoscimento automatico',diagnostics:'Diagnostica',
  featNote:'Attiva solo le funzioni che la tua unità supporta. Attivare o disattivare una funzione riavvia l\'Atom (circa 10 s).',
  auto:'Riconoscimento automatico',autoD:'Osserva il bus senza inviare nulla: se il comando a filo usa una funzione non attiva, ti propone di abilitarla.',
  reset:'Azzera i rilevamenti',diag:'Registra i bit sconosciuti',diagD:'Scrive nella pagina di stato i frame del bus quando cambiano bit non ancora decodificati. Utile per scoprire nuove funzioni.',
  status:'Pagina di stato e registro eventi',update:'Aggiornamento firmware',logout:'Esci',back:'‹ Comandi',other:'English',
  detected:'rilevata',notdet:'non rilevata',restarting:'Riavvio in corso…',saved:'Salvato',resetok:'Rilevamenti azzerati',
  paired:'Abbinato a Casa',notPaired:'Non abbinato',devices:'dispositivi Apple abbinati',conns:'connessioni attive',
  pairedNote:'Per abbinarlo a un\'altra casa, rimuovi prima l\'abbinamento.',
  scan:'Inquadra il QR con la fotocamera dell\'iPhone, oppure in Casa scegli Aggiungi accessorio e inserisci il codice.',
  unknown:'Codice sconosciuto: è stato impostato dal monitor seriale. Se non l\'hai mai cambiato è 466-37-726. Puoi impostarne uno nuovo qui sotto.',
  addHome:'Aggiungi a Casa',newCode:'Codice di abbinamento',newCodeD:'8 cifre. Serve per i nuovi abbinamenti, quelli esistenti restano validi.',
  random:'Casuale',save:'Salva',unpair:'Rimuovi abbinamento HomeKit',codeOk:'Codice salvato',codeBad:'Codice non valido: 8 cifre, non banali',
  confirmUnpair:'Rimuovere l\'abbinamento con Casa? L\'accessorio dovrà essere aggiunto di nuovo e stanza, scene e automazioni andranno rifatte.',
  unpaired:'Abbinamento rimosso. In Casa elimina l\'accessorio rimasto, poi aggiungilo di nuovo.',
  desc:{swing:'Oscillazione continua delle alette',louver:'Sposta le alette di un passo, come il tasto del comando a filo'}},
 en:{title:'Settings',features:'Optional features',detection:'Auto-detection',diagnostics:'Diagnostics',
  featNote:'Enable only the features your unit supports. Enabling or disabling a feature restarts the Atom (about 10 s).',
  auto:'Auto-detection',autoD:'Watches the bus without sending anything: if the wired remote uses a feature that is not enabled, you are offered to enable it.',
  reset:'Reset detections',diag:'Log unknown bits',diagD:'Writes bus frames to the status page when bits that are not decoded yet change. Useful to discover new features.',
  status:'Status page and event log',update:'Firmware update',logout:'Log out',back:'‹ Controls',other:'Italiano',
  detected:'detected',notdet:'not detected',restarting:'Restarting…',saved:'Saved',resetok:'Detections reset',
  paired:'Paired with Home',notPaired:'Not paired',devices:'paired Apple devices',conns:'active connections',
  pairedNote:'To pair it with another home, remove the pairing first.',
  scan:'Scan the QR code with the iPhone camera, or in Home choose Add Accessory and enter the code.',
  unknown:'Unknown code: it was set from the serial monitor. If you never changed it, it is 466-37-726. You can set a new one below.',
  addHome:'Add to Home',newCode:'Pairing code',newCodeD:'8 digits. Used for new pairings, existing ones stay valid.',
  random:'Random',save:'Save',unpair:'Remove HomeKit pairing',codeOk:'Code saved',codeBad:'Invalid code: 8 digits, not trivial',
  confirmUnpair:'Remove the pairing with Home? The accessory must be added again, and rooms, scenes and automations set up again.',
  unpaired:'Pairing removed. In Home delete the leftover accessory, then add it again.',
  desc:{swing:'Continuous louver swing',louver:'Moves the louvers one step, like the button on the wired remote'}}
}[LANG];
const $=id=>document.getElementById(id);
document.querySelectorAll('[data-t]').forEach(e=>e.textContent=TX[e.dataset.t]);
$('lst').href='http://'+location.hostname+'/status';
$('lang').textContent=TX.other;
$('lang').onclick=e=>{e.preventDefault();location='/lang?l='+(LANG=='it'?'en':'it')+'&r=/settings'};
function say(t){$('msg').textContent=t;setTimeout(()=>{if($('msg').textContent==t)$('msg').textContent=''},3000)}
async function post(u,p){const r=await fetch(u,{method:'POST',body:new URLSearchParams(p)});
 if(r.status==401){location='/login?r=/settings';return{}}return r.json()}
let st=null;
function render(){
 $('autodet').classList.toggle('on',st.autodet);$('diag').classList.toggle('on',st.diag);
 const box=$('feats');box.innerHTML='';
 for(const k in st.feat){const f=st.feat[k];
  const row=document.createElement('div');row.className='row';
  row.innerHTML='<div><div class="t"></div><div class="d"></div></div><button class="sw"></button>';
  row.querySelector('.t').textContent=f.name;
  const tag=document.createElement('span');tag.className='tag'+(f.det?' det':'');tag.textContent=f.det?TX.detected:TX.notdet;
  row.querySelector('.t').appendChild(tag);
  row.querySelector('.d').textContent=TX.desc[k]||'';
  const b=row.querySelector('.sw');b.classList.toggle('on',f.on);
  b.onclick=async()=>{document.querySelectorAll('.sw').forEach(x=>x.disabled=true);$('msg').textContent=TX.restarting;
   await post('/api/feature',{f:k,on:f.on?0:1});setTimeout(()=>location.reload(),12000)};
  box.appendChild(row)}
}
async function load(){const r=await fetch('/api/state',{cache:'no-store'});if(r.status==401){location='/login?r=/settings';return}
 st=await r.json();render()}
$('autodet').onclick=async()=>{st.autodet=!st.autodet;render();await post('/api/settings',{autodet:st.autodet?1:0});say(TX.saved)};
$('diag').onclick=async()=>{st.diag=!st.diag;render();await post('/api/settings',{diag:st.diag?1:0});say(TX.saved)};
$('reset').onclick=async()=>{await post('/api/settings',{reset:1});say(TX.resetok);load()};

const fmt=c=>c?c.slice(0,3)+'-'+c.slice(3,5)+'-'+c.slice(5):'';
async function loadPair(){
 const r=await fetch('/api/pairing',{cache:'no-store'});if(r.status==401){location='/login?r=/settings';return}
 const p=await r.json();
 $('hdot').className='dot '+(p.paired?'ok':'no');
 $('hstat').textContent=p.paired?TX.paired:TX.notPaired;
 $('hsub').textContent=p.paired?(p.controllers+' '+TX.devices+' · '+p.connections+' '+TX.conns):'';
 $('pairBox').classList.remove('hide');
 $('unpair').classList.toggle('hide',!p.paired);
 const showQr=!p.paired&&p.payload;
 $('qr').classList.toggle('hide',!showQr);
 if(showQr)$('qr').src='/api/qr.svg?'+Date.now();
 $('addHome').classList.toggle('hide',!showQr);
 if(showQr)$('addHome').href=p.payload;
 $('code').textContent=p.code?fmt(p.code):'';
 $('pairNote').textContent=p.paired?TX.pairedNote:(p.code?TX.scan:TX.unknown);
}
$('rnd').onclick=()=>{const bad=['00000000','11111111','22222222','33333333','44444444','55555555','66666666','77777777','88888888','99999999','12345678','87654321'];
 let c;do{c=String(Math.floor(Math.random()*1e8)).padStart(8,'0')}while(bad.includes(c));$('codeIn').value=fmt(c)};
$('saveCode').onclick=async()=>{const c=$('codeIn').value.replace(/[^0-9]/g,'');
 if(c.length!=8){say(TX.codeBad);return}
 const r=await fetch('/api/pairing',{method:'POST',body:new URLSearchParams({code:c})});
 if(r.ok){say(TX.codeOk);$('codeIn').value='';loadPair()}else say(TX.codeBad)};
$('unpair').onclick=async()=>{if(!confirm(TX.confirmUnpair))return;
 await post('/api/pairing',{unpair:1});say(TX.unpaired);setTimeout(loadPair,1000)};
load();loadPair();setInterval(()=>{if(!document.hidden)loadPair()},10000);
</script></body></html>)HTML";
