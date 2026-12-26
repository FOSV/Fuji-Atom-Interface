#pragma once
// Web pages served on WEB_PORT.
// tools/gen_pages.py compresses them at build time and fills the placeholders
// %LANG% %NAME% %APP% %VER% %TMIN% %TMAX%. The language comes from the cookie fa_c or from ?l=.
// Texts are in five languages (TX): keep the same keys in all of them.

// ------------------------------------------------------------------
// Common head: icons and web app settings (iPhone/Android).
// Icons are cached for a week: change ?v= here and in handleManifest() when they change.
// ------------------------------------------------------------------
#define WEB_HEAD R"HEAD(<!DOCTYPE html>
<html><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<link rel="apple-touch-icon" href="/apple-touch-icon.png?v=2">
<link rel="icon" type="image/png" href="/favicon.png?v=2">
<link rel="manifest" href="/manifest.json?v=2">
<meta name="apple-mobile-web-app-capable" content="yes">
<meta name="mobile-web-app-capable" content="yes">
<meta name="apple-mobile-web-app-title" content="%APP%">
<meta name="apple-mobile-web-app-status-bar-style" content="default">
<meta name="theme-color" content="#e6edf1" media="(prefers-color-scheme: light)">
<meta name="theme-color" content="#101517" media="(prefers-color-scheme: dark)">
<title>%APP%</title>
<style>)HEAD"

// ------------------------------------------------------------------
// Common style. --ac is the accent, --tint its light version: on the control
// page they follow the mode of the unit (body[data-m]).
// ------------------------------------------------------------------
#define WEB_CSS R"CSS(
:root{color-scheme:light dark;--bg:#e6edf1;--card:#f8fafb;--fill:#e9eff2;--tx:#33393c;--tx2:#667479;--line:#dce4e8;
 --ac:#4f7568;--tint:#d6e6e1;--on:#fff;--red:#b8382b;--org:#a8640c;--sh:0 1px 2px rgba(40,60,70,.06),0 4px 14px rgba(40,60,70,.06)}
body[data-m=cool]{--ac:#2f7398;--tint:#d3e5ef}
body[data-m=heat]{--ac:#a9552f;--tint:#f3dfd3}
body[data-m=dry]{--ac:#27787c;--tint:#d0e7e7}
body[data-m=fan]{--ac:#5c6b78;--tint:#dde4ea}
@media(prefers-color-scheme:dark){
 :root{--bg:#101517;--card:#1b2225;--fill:#283135;--tx:#e6ecee;--tx2:#98a6ab;--line:#2d373b;
  --ac:#8dbcad;--tint:#28403a;--on:#10201b;--red:#ff8476;--org:#f0b35c;--sh:none}
 body[data-m=cool]{--ac:#86c0e0;--tint:#213c4b}
 body[data-m=heat]{--ac:#eba47f;--tint:#4a2f22}
 body[data-m=dry]{--ac:#7cc7c9;--tint:#1f4041}
 body[data-m=fan]{--ac:#a9b8c5;--tint:#303b44}
}
*{box-sizing:border-box}
body{font-family:ui-rounded,"SF Pro Rounded",Montserrat,Nunito,system-ui,-apple-system,"Segoe UI",Roboto,sans-serif;
 background:var(--bg);margin:0;color:var(--tx);
 padding:0 14px calc(16px + env(safe-area-inset-bottom));-webkit-tap-highlight-color:transparent}
.card{max-width:460px;margin:0 auto 12px;background:var(--card);border-radius:22px;padding:18px;box-shadow:var(--sh)}
h1{font-size:22px;margin:0}.sub{color:var(--tx2);font-size:14px;margin-top:2px}
.lbl{font-size:14px;font-weight:600;color:var(--tx2);margin:0 0 8px}
.head{position:sticky;top:0;z-index:5;max-width:460px;margin:0 auto;display:flex;align-items:center;justify-content:space-between;gap:12px;background:var(--bg);
 padding:calc(8px + env(safe-area-inset-top)) 4px 8px}
.head h1:first-child{padding-left:4px}
.head h1{flex:1;font-size:20px;line-height:1.2;min-width:0;overflow-wrap:anywhere}
.hb{width:46px;height:46px;border-radius:16px;background:var(--card);color:var(--tx);display:grid;place-items:center;flex:none;box-shadow:var(--sh)}
.hb:active{filter:brightness(.95)}
a{color:var(--ac);text-decoration:none}
.err{color:var(--red)}.ok{color:var(--ac)}
button,input,select{font:inherit;color:inherit}
button{cursor:pointer}
:focus-visible{outline:2px solid var(--ac);outline-offset:2px}
.ic{width:24px;height:24px;fill:none;stroke:currentColor;stroke-width:1.8;stroke-linecap:round;stroke-linejoin:round;flex:none;display:block}
.hide{display:none!important}
.sw{flex:none;width:51px;height:31px;border-radius:16px;border:0;padding:0;background:var(--line);position:relative}
.sw::after{content:'';position:absolute;top:2px;left:2px;width:27px;height:27px;border-radius:50%;background:#fff;transition:left .2s;box-shadow:0 1px 3px rgba(0,0,0,.3)}
.sw.on{background:var(--ac)}.sw.on::after{left:22px}
dialog{border:0;padding:20px 18px calc(18px + env(safe-area-inset-bottom));background:var(--card);color:var(--tx);width:100%;max-width:460px;
 margin:auto auto 0;border-radius:26px 26px 0 0;max-height:92vh;overflow:auto}
dialog::backdrop{background:rgba(15,25,30,.45)}
@media(min-width:520px){dialog{margin:auto;border-radius:26px;padding-bottom:18px}}
dialog h2{font-size:19px;margin:0 0 14px}
.btn2{border:0;border-radius:14px;padding:12px 16px;background:var(--fill);min-height:46px}
.btn2.pri{background:var(--ac);color:var(--on);font-weight:600}
@media(prefers-reduced-motion:reduce){*{transition:none!important}}
)CSS"

// ------------------------------------------------------------------
// Icons, used with <svg class="ic"><use href="#i-..."/></svg>
// ------------------------------------------------------------------
#define WEB_SYMBOLS R"SYM(<svg style="display:none" xmlns="http://www.w3.org/2000/svg">
<symbol id="i-power" viewBox="0 0 24 24"><path d="M12 3.5v8M7 6.6a7.5 7.5 0 1 0 10 0"/></symbol>
<symbol id="i-timer" viewBox="0 0 24 24"><circle cx="12" cy="13.5" r="7.5"/><path d="M12 9.5v4M9.5 2.8h5M18 6.8l1.2-1.2"/></symbol>
<symbol id="i-minus" viewBox="0 0 24 24"><path d="M6 12h12"/></symbol>
<symbol id="i-plus" viewBox="0 0 24 24"><path d="M6 12h12M12 6v12"/></symbol>
<symbol id="i-cool" viewBox="0 0 24 24"><path d="M12 3v18M4.2 7.5l15.6 9M19.8 7.5l-15.6 9M9.8 4.4 12 6.6l2.2-2.2M9.8 19.6l2.2-2.2 2.2 2.2M4 11l3-.8-.8-3M20 13l-3 .8.8 3M20 11l-3-.8.8-3M4 13l3 .8-.8 3"/></symbol>
<symbol id="i-heat" viewBox="0 0 24 24"><circle cx="12" cy="12" r="4"/><path d="M12 2.8v2.4M12 18.8v2.4M2.8 12h2.4M18.8 12h2.4M5.5 5.5l1.7 1.7M16.8 16.8l1.7 1.7M5.5 18.5l1.7-1.7M16.8 7.2l1.7-1.7"/></symbol>
<symbol id="i-dry" viewBox="0 0 24 24"><path d="M12 3.2c3.4 4.1 5.8 7 5.8 10.6a5.8 5.8 0 0 1-11.6 0c0-3.6 2.4-6.5 5.8-10.6zM9.2 14.2a2.9 2.9 0 0 0 2.3 2.7"/></symbol>
<symbol id="i-fan" viewBox="0 0 24 24"><circle cx="12" cy="12" r="1.6"/><path d="M12 10.4C9.6 8 9.7 3.5 13 3.5c3 0 3.3 3.3.4 7.2M13.6 12c2.4-2.4 6.9-2.3 6.9 1 0 3-3.3 3.3-7.2.4M12 13.6c2.4 2.4 2.3 6.9-1 6.9-3 0-3.3-3.3-.4-7.2M10.4 12c-2.4 2.4-6.9 2.3-6.9-1 0-3 3.3-3.3 7.2-.4"/></symbol>
<symbol id="i-auto" viewBox="0 0 24 24"><path d="M4.6 10.5A7.6 7.6 0 0 1 18.5 8M19.4 13.5A7.6 7.6 0 0 1 5.5 16M18.9 4v4.2h-4.2M5.1 20v-4.2h4.2"/></symbol>
<symbol id="i-eco" viewBox="0 0 24 24"><path d="M5 19C4 11 8.5 5 19.5 4.5 20 14 15 19.5 8 17.5M5 20.5c1-5 4-8.5 8.5-10.5"/></symbol>
<symbol id="i-cal" viewBox="0 0 24 24"><rect x="3.8" y="5" width="16.4" height="15.2" rx="3"/><path d="M3.8 10h16.4M8.3 3v4M15.7 3v4"/></symbol>
<symbol id="i-louver" viewBox="0 0 24 24"><path d="M4 5h16M6 9.5l12 2.5M6 14l12 2.5M6 18.5l8 1.7"/></symbol>
<symbol id="i-gear" viewBox="0 0 24 24"><path d="M10.2 5.2L10.4 2.7L13.6 2.7L13.8 5.2L15.5 5.9L17.5 4.3L19.7 6.5L18.1 8.5L18.8 10.2L21.3 10.4L21.3 13.6L18.8 13.8L18.1 15.5L19.7 17.5L17.5 19.7L15.5 18.1L13.8 18.8L13.6 21.3L10.4 21.3L10.2 18.8L8.5 18.1L6.5 19.7L4.3 17.5L5.9 15.5L5.2 13.8L2.7 13.6L2.7 10.4L5.2 10.2L5.9 8.5L4.3 6.5L6.5 4.3L8.5 5.9z"/><circle cx="12" cy="12" r="3.1"/></symbol>
<symbol id="i-temp" viewBox="0 0 24 24"><path d="M9.5 13.8V5.5a2.5 2.5 0 0 1 5 0v8.3a4.3 4.3 0 1 1-5 0zM12 9v8"/></symbol>
</svg>)SYM"

// Header of the inner pages: back arrow on the left, then the title
#define WEB_BACK R"BACK(<svg class="ic" viewBox="0 0 24 24"><path d="M19 12H5M11 6l-6 6 6 6"/></svg></a>)BACK"

// ------------------------------------------------------------------
// Control page
// ------------------------------------------------------------------
static const char CONTROL_PAGE[] = WEB_HEAD WEB_CSS R"HTML(
.top{display:flex;align-items:center;gap:12px}
.badge{width:46px;height:46px;border-radius:50%;background:var(--tint);color:var(--ac);display:grid;place-items:center;flex:none}
.top .ttl{flex:1;min-width:0}
.top h1{font-size:21px;line-height:1.2}
.rb{width:50px;height:50px;border-radius:17px;border:0;padding:0;background:var(--fill);display:grid;place-items:center;flex:none;position:relative}
.rb.on{background:var(--tint);color:var(--ac)}
#pwr.on{background:var(--ac);color:var(--on)}
#status{font-size:14px;font-weight:600;margin-top:10px}#status:empty{display:none}
.dial{display:grid;grid-template-columns:64px minmax(0,1fr) 64px;align-items:center;justify-items:center;margin-top:8px}
.step{width:64px;height:64px;border-radius:21px;border:0;padding:0;background:var(--fill);display:grid;place-items:center}
.step:active,.tile:active,.rb:active{filter:brightness(.95)}
.arc{position:relative;width:100%;max-width:216px;aspect-ratio:1/.93}
.arc svg{position:absolute;inset:0;width:100%;height:auto;overflow:visible}
.arc circle{fill:none;stroke:var(--line);stroke-width:7;stroke-linecap:round}
.arc #prog{stroke:var(--ac);transition:stroke-dasharray .25s}
.arc .in{position:absolute;inset:0;display:flex;flex-direction:column;align-items:center;justify-content:center;padding-top:8px}
#tv{font-size:clamp(46px,17vw,68px);font-weight:700;line-height:1;letter-spacing:-2px;font-variant-numeric:tabular-nums}
#tv::after{content:'°'}#tv.na::after{content:''}
.arc .sub{margin-top:6px}
.pill{display:flex;align-items:center;justify-content:center;gap:8px;width:fit-content;max-width:100%;margin:10px auto 0;padding:7px 14px;border:0;border-radius:99px;background:var(--tint);color:var(--ac);font-size:14px;font-weight:600}
.pill .ic{width:18px;height:18px}
.grid{max-width:460px;margin:0 auto 12px;display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:10px}
.tile{display:flex;align-items:center;gap:9px;min-height:68px;padding:12px;border:0;border-radius:20px;background:var(--card);box-shadow:var(--sh);text-align:left;color:var(--tx);min-width:0}
.tile .ic{color:var(--ac)}
.tile .w{flex:1;min-width:0}
.tile small{display:block;font-size:13px;color:var(--tx2)}
.tile b{display:block;font-size:16px;font-weight:600;line-height:1.25}
.tile.on{background:var(--tint)}
.bars{display:flex;align-items:flex-end;gap:3px;height:22px;flex:none}
.bars i{width:4px;border-radius:2px;background:var(--line)}
.bars i:nth-child(1){height:7px}.bars i:nth-child(2){height:12px}.bars i:nth-child(3){height:17px}.bars i:nth-child(4){height:22px}
.bars i.f{background:var(--ac)}
.bars.auto i{background:var(--ac);opacity:.35}
@media(max-width:359px){.tile .bars{display:none}.tile b{font-size:15px}.tile{padding:12px 10px}.dial{grid-template-columns:52px minmax(0,1fr) 52px}.step{width:52px;height:52px;border-radius:17px}}
.dis{opacity:.45;pointer-events:none}
.banner p{margin:0 0 12px;font-size:15px}
.btns{display:flex;gap:8px}.btns button{flex:1}
.opt{display:flex;align-items:center;gap:14px;width:100%;min-height:54px;padding:10px 14px;margin-top:6px;border:0;border-radius:16px;background:none;text-align:left;font-size:17px}
.opt .ic{color:var(--ac)}.opt span{flex:1}
.opt.sel{background:var(--tint);font-weight:600}
.tm{padding:14px 0;border-top:1px solid var(--line)}
.tm:first-of-type{border-top:0;padding-top:0}
.tm p{margin:0 0 10px;font-weight:600}
.tm .r{display:flex;align-items:center;gap:8px}
.tm .r .step{width:46px;height:46px;border-radius:15px;flex:none}
.tm .v{flex:1;text-align:center;font-size:19px;font-weight:600;font-variant-numeric:tabular-nums;white-space:nowrap}
.note{font-size:13px;color:var(--tx2);margin:4px 0 14px;line-height:1.4}
.full{width:100%}
</style></head><body data-m="auto">)HTML" WEB_SYMBOLS R"HTML(
<header class="head"><h1>%NAME%</h1><a class="hb" id="gear" href="/settings"><svg class="ic"><use href="#i-gear"/></svg></a></header>

<div class="card banner hide" id="cNew">
  <p id="newTxt"></p>
  <div class="btns"><button class="btn2 pri" id="newYes"></button><button class="btn2" id="newNo"></button></div>
</div>

<main class="card">
  <div class="top">
    <span class="badge"><svg class="ic"><use id="mIc" href="#i-auto"/></svg></span>
    <div class="ttl"><h1 id="state">…</h1><div class="sub" id="room">&nbsp;</div></div>
    <button class="rb" id="bTimer" disabled><svg class="ic"><use href="#i-timer"/></svg></button>
    <button class="rb dis" id="pwr" disabled><svg class="ic"><use href="#i-power"/></svg></button>
  </div>
  <div id="status" role="status"></div>
  <div class="dial dis" id="cTemp">
    <button class="step" id="tm"><svg class="ic"><use href="#i-minus"/></svg></button>
    <div class="arc">
      <svg viewBox="0 0 200 200" aria-hidden="true">
        <circle cx="100" cy="100" r="92" pathLength="360" stroke-dasharray="270 360" transform="rotate(135 100 100)"/>
        <circle id="prog" cx="100" cy="100" r="92" pathLength="360" stroke-dasharray="0 360" transform="rotate(135 100 100)"/>
      </svg>
      <div class="in"><span id="tv" class="na">--</span><span class="sub" data-t="setto"></span></div>
    </div>
    <button class="step" id="tp"><svg class="ic"><use href="#i-plus"/></svg></button>
  </div>
  <button class="pill hide" id="pOff"><svg class="ic"><use href="#i-timer"/></svg><span></span></button>
  <button class="pill hide" id="pOn"><svg class="ic"><use href="#i-timer"/></svg><span></span></button>
</main>

<div class="grid">
  <button class="tile dis" id="tMode"><svg class="ic"><use id="mIc2" href="#i-auto"/></svg><span class="w"><small data-t="mode"></small><b id="modeV">…</b></span></button>
  <button class="tile dis" id="tFan"><svg class="ic"><use href="#i-fan"/></svg><span class="w"><small data-t="fan"></small><b id="fanV">…</b></span><span class="bars" id="fanB"><i></i><i></i><i></i><i></i></span></button>
  <button class="tile dis" id="tEco"><svg class="ic"><use href="#i-eco"/></svg><span class="w"><small data-t="eco"></small><b id="ecoV">…</b></span></button>
  <a class="tile" id="tWeek" href="/schedule"><svg class="ic"><use href="#i-cal"/></svg><span class="w"><small data-t="week"></small><b id="weekV">…</b></span></a>
  <button class="tile hide" id="tSwing"><svg class="ic"><use href="#i-louver"/></svg><span class="w"><small data-t="swing"></small><b id="swingV">…</b></span></button>
  <button class="tile hide" id="tStep"><svg class="ic"><use href="#i-louver"/></svg><span class="w"><small data-t="louvers"></small><b data-t="step"></b></span></button>
</div>


<dialog id="dPick"><h2 id="pickT"></h2><div id="pickL"></div></dialog>

<dialog id="dTimer">
  <h2 data-t="timer"></h2>
  <div class="tm" id="xOff"></div>
  <div class="tm" id="xOn"></div>
  <p class="note" data-t="timerNote"></p>
  <button class="btn2 full" id="tClose" data-t="close"></button>
</dialog>

<script>
const LANG='%LANG%',TMIN=%TMIN%,TMAX=%TMAX%;
const TX={
 it:{off:'Spento',setto:'Impostata',mode:'Modalità',fan:'Ventola',eco:'Economy',yesS:'Attivo',noS:'Non attivo',
  settings:'Impostazioni',louvers:'Alette',swing:'Oscillazione alette',step:'Sposta di un passo',week:'Programma',
  weekOff:'Non attivo',weekNone:'Nessun orario',weekClock:'In attesa dell\'ora',today:'oggi',tomorrow:'domani',
  wOn:'Accende',wOff:'Spegne',
  timer:'Timer',tOff:'Spegni tra',tOn:'Accendi tra',start:'Avvia',cancel:'Annulla',close:'Chiudi',
  offAt:'Si spegne alle ',onAt:'Si accende alle ',less:'Meno',more:'Più',power:'Accendi o spegni',
  timerNote:'Il timer vale una sola volta. All\'accensione l\'unità riparte con modalità e temperatura dell\'ultimo uso.',
  newf:'Rilevata una nuova funzione: ',newq:'. Vuoi abilitarla? L\'Atom si riavvierà.',yes:'Abilita',no:'Non ora',restarting:'Riavvio in corso…',
  room:'Ambiente',nobus:'Unità non collegata al bus',neterr:'Connessione persa',
  err:'Errore unità',wd:['lun','mar','mer','gio','ven','sab','dom'],
  modes:{auto:'Auto',cool:'Freddo',heat:'Caldo',dry:'Deumidifica',fan:'Solo ventola'},
  fans:{auto:'Auto',quiet:'Silenziosa',low:'Bassa',med:'Media',high:'Alta'}},
 en:{off:'Off',setto:'Set to',mode:'Mode',fan:'Fan',eco:'Economy',yesS:'On',noS:'Off',
  settings:'Settings',louvers:'Louvers',swing:'Louver swing',step:'Move one step',week:'Schedule',
  weekOff:'Off',weekNone:'No events',weekClock:'Waiting for the time',today:'today',tomorrow:'tomorrow',
  wOn:'On',wOff:'Off',
  timer:'Timer',tOff:'Turn off in',tOn:'Turn on in',start:'Start',cancel:'Cancel',close:'Close',
  offAt:'Turns off at ',onAt:'Turns on at ',less:'Less',more:'More',power:'Turn on or off',
  timerNote:'The timer runs once. When it turns on, the unit starts with the mode and temperature used last.',
  newf:'New feature detected: ',newq:'. Enable it? The Atom will restart.',yes:'Enable',no:'Not now',restarting:'Restarting…',
  room:'Inside',nobus:'Unit not connected to the bus',neterr:'Connection lost',
  err:'Unit error',wd:['Mon','Tue','Wed','Thu','Fri','Sat','Sun'],
  modes:{auto:'Auto',cool:'Cool',heat:'Heat',dry:'Dry',fan:'Fan only'},
  fans:{auto:'Auto',quiet:'Quiet',low:'Low',med:'Medium',high:'High'}},
 es:{off:'Apagado',setto:'Ajustada',mode:'Modo',fan:'Ventilador',eco:'Economy',yesS:'Activo',noS:'No activo',
  settings:'Ajustes',louvers:'Lamas',swing:'Oscilación de lamas',step:'Mover un paso',week:'Programa',
  weekOff:'No activo',weekNone:'Sin horarios',weekClock:'Esperando la hora',today:'hoy',tomorrow:'mañana',
  wOn:'Enciende',wOff:'Apaga',
  timer:'Temporizador',tOff:'Apagar en',tOn:'Encender en',start:'Iniciar',cancel:'Cancelar',close:'Cerrar',
  offAt:'Se apaga a las ',onAt:'Se enciende a las ',less:'Menos',more:'Más',power:'Encender o apagar',
  timerNote:'El temporizador funciona una sola vez. Al encenderse, la unidad usa el modo y la temperatura del último uso.',
  newf:'Nueva función detectada: ',newq:'. ¿Quieres activarla? El Atom se reiniciará.',yes:'Activar',no:'Ahora no',restarting:'Reiniciando…',
  room:'Interior',nobus:'Unidad no conectada al bus',neterr:'Conexión perdida',
  err:'Error de la unidad',wd:['lun','mar','mié','jue','vie','sáb','dom'],
  modes:{auto:'Auto',cool:'Frío',heat:'Calor',dry:'Deshumidificar',fan:'Solo ventilador'},
  fans:{auto:'Auto',quiet:'Silencioso',low:'Baja',med:'Media',high:'Alta'}},
 de:{off:'Aus',setto:'Eingestellt',mode:'Modus',fan:'Lüfter',eco:'Economy',yesS:'Ein',noS:'Aus',
  settings:'Einstellungen',louvers:'Lamellen',swing:'Lamellen schwenken',step:'Einen Schritt bewegen',week:'Zeitplan',
  weekOff:'Aus',weekNone:'Keine Zeiten',weekClock:'Wartet auf die Uhrzeit',today:'heute',tomorrow:'morgen',
  wOn:'Ein',wOff:'Aus',
  timer:'Timer',tOff:'Ausschalten in',tOn:'Einschalten in',start:'Start',cancel:'Abbrechen',close:'Schließen',
  offAt:'Schaltet aus um ',onAt:'Schaltet ein um ',less:'Weniger',more:'Mehr',power:'Ein- oder ausschalten',
  timerNote:'Der Timer läuft einmal. Beim Einschalten startet das Gerät mit dem zuletzt verwendeten Modus und der letzten Temperatur.',
  newf:'Neue Funktion erkannt: ',newq:'. Aktivieren? Der Atom startet neu.',yes:'Aktivieren',no:'Nicht jetzt',restarting:'Neustart läuft…',
  room:'Innen',nobus:'Gerät nicht mit dem Bus verbunden',neterr:'Verbindung verloren',
  err:'Gerätefehler',wd:['Mo','Di','Mi','Do','Fr','Sa','So'],
  modes:{auto:'Auto',cool:'Kühlen',heat:'Heizen',dry:'Entfeuchten',fan:'Nur Lüfter'},
  fans:{auto:'Auto',quiet:'Leise',low:'Niedrig',med:'Mittel',high:'Hoch'}},
 fr:{off:"Éteint",setto:"Réglée à",mode:"Mode",fan:"Ventilateur",eco:"Economy",yesS:"Actif",noS:"Inactif",
  settings:"Réglages",louvers:"Volets",swing:"Oscillation des volets",step:"Déplacer d'un cran",week:"Programme",
  weekOff:"Inactif",weekNone:"Aucun horaire",weekClock:"En attente de l'heure",today:"aujourd'hui",tomorrow:"demain",
  wOn:"Allume",wOff:"Éteint",
  timer:"Minuterie",tOff:"Éteindre dans",tOn:"Allumer dans",start:"Démarrer",cancel:"Annuler",close:"Fermer",
  offAt:"S'éteint à ",onAt:"S'allume à ",less:"Moins",more:"Plus",power:"Allumer ou éteindre",
  timerNote:"La minuterie ne sert qu'une fois. À l'allumage, l'unité reprend le mode et la température de la dernière utilisation.",
  newf:"Nouvelle fonction détectée : ",newq:". L'activer ? L'Atom redémarrera.",yes:"Activer",no:"Pas maintenant",restarting:"Redémarrage…",
  room:"Intérieur",nobus:"Unité non connectée au bus",neterr:"Connexion perdue",
  err:"Erreur de l'unité",wd:["lun","mar","mer","jeu","ven","sam","dim"],
  modes:{auto:"Auto",cool:"Froid",heat:"Chaud",dry:"Déshumidifier",fan:"Ventilation"},
  fans:{auto:"Auto",quiet:"Silencieux",low:"Faible",med:"Moyen",high:"Fort"}}
}[LANG];
document.documentElement.lang=LANG;
const $=id=>document.getElementById(id);
document.querySelectorAll('[data-t]').forEach(e=>e.textContent=TX[e.dataset.t]);
$('newYes').textContent=TX.yes;$('newNo').textContent=TX.no;
$('gear').ariaLabel=TX.settings;$('bTimer').ariaLabel=TX.timer;$('pwr').ariaLabel=TX.power;$('tm').ariaLabel=TX.less;$('tp').ariaLabel=TX.more;

const MODES=['auto','cool','heat','dry','fan'],FANS=['auto','quiet','low','med','high'];
const p2=n=>String(n).padStart(2,'0'),hm=m=>p2(Math.floor(m/60))+':'+p2(m%60);
const ico=n=>{const d=document.createElement('div');d.innerHTML='<svg class="ic"><use href="#i-'+n+'"/></svg>';return d.firstChild};
// a tap outside a dialog closes it
document.querySelectorAll('dialog').forEach(d=>d.addEventListener('click',e=>{if(e.target==d)d.close()}));

let st=null,pend={},down=false;
function val(k){const p=pend[k];return(p&&Date.now()<p.t)?p.v:(st?st[k]:null)}
function bars(box,f){box.className='bars'+(f=='auto'?' auto':'');const n=FANS.indexOf(f);[...box.children].forEach((b,i)=>b.className=f!='auto'&&i<n?'f':'')}
// clock time (on this device) of an event in "s" seconds
function atTime(s){const d=new Date(Date.now()+s*1000);d.setSeconds(d.getSeconds()+30);return p2(d.getHours())+':'+p2(d.getMinutes())}
function weekText(w){
 if(!w.on)return TX.weekOff;
 if(!w.n)return TX.weekNone;
 if(!st.clock.ok)return TX.weekClock;
 const n=w.next;if(!n)return TX.weekNone;
 const days=Math.round((n.in+st.clock.min*60-n.min*60)/86400);
 const day=days==0?TX.today:days==1?TX.tomorrow:TX.wd[n.wd];
 return(n.act==0?TX.wOff:n.act==1?TX.wOn:n.temp+'°')+' '+day+' '+hm(n.min)}
function render(){
 if(!st)return;
 const on=val('on'),mode=val('mode'),fan=val('fan'),temp=val('temp'),eco=val('eco'),s=$('status');
 s.textContent=down?TX.neterr:!st.bound?TX.nobus:st.error?TX.err+' '+st.error:'';
 s.className='err';
 document.body.dataset.m=mode;
 $('mIc').setAttribute('href','#i-'+mode);$('mIc2').setAttribute('href','#i-'+mode);
 $('state').textContent=on?TX.modes[mode]:TX.off;
 $('room').textContent=TX.room+' '+st.room+'°';
 $('pwr').classList.toggle('on',!!on);
 $('pwr').disabled=!st.bound;$('pwr').classList.toggle('dis',!st.bound);
 $('modeV').textContent=TX.modes[mode];
 $('fanV').textContent=TX.fans[fan];bars($('fanB'),fan);
 $('ecoV').textContent=eco?TX.yesS:TX.noS;$('tEco').classList.toggle('on',!!eco);
 const tOk=on&&(mode=='auto'||mode=='cool'||mode=='heat');
 const noSet=mode=='dry'||mode=='fan';
 $('tv').textContent=noSet?'--':temp;$('tv').classList.toggle('na',noSet);
 $('prog').setAttribute('stroke-dasharray',(noSet?0:270*Math.max(0,Math.min(1,(temp-TMIN)/(TMAX-TMIN))))+' 360');
 $('cTemp').classList.toggle('dis',!st.bound||!tOk);
 ['tMode','tFan','tEco','tSwing','tStep'].forEach(c=>$(c).classList.toggle('dis',!st.bound));
 // timer and schedule
 const T=st.timer;
 $('bTimer').disabled=false;$('bTimer').classList.toggle('on',!!(T.on||T.off));
 $('pOff').classList.toggle('hide',!T.off);$('pOn').classList.toggle('hide',!T.on);
 if(T.off)$('pOff').lastChild.textContent=TX.offAt+atTime(T.off);
 if(T.on)$('pOn').lastChild.textContent=TX.onAt+atTime(T.on);
 $('weekV').textContent=weekText(st.week);$('tWeek').classList.toggle('on',st.week.on&&!!st.week.next);
 if($('dTimer').open)drawTimers();
 // optional features
 const F=st.feat||{},sw=val('swing');
 $('tSwing').classList.toggle('hide',!(F.swing&&F.swing.on));
 $('tStep').classList.toggle('hide',!(F.louver&&F.louver.on));
 $('tSwing').classList.toggle('on',!!sw);$('swingV').textContent=sw?TX.yesS:TX.noS;
 const nf=Object.keys(F).find(k=>F[k].det&&!F[k].on&&!F[k].dis);
 $('cNew').classList.toggle('hide',!nf);
 if(nf&&$('cNew').dataset.f!=nf){$('newTxt').textContent=TX.newf+F[nf].name+TX.newq;$('cNew').dataset.f=nf}
}
async function load(){
 try{const r=await fetch('/api/state',{cache:'no-store'});if(r.status==401){location='/login';return}if(!r.ok)throw 0;st=await r.json();down=false}
 catch(e){down=true;$('status').textContent=TX.neterr;$('status').className='err'}
 render()
}
async function post(u,p){try{const r=await fetch(u,{method:'POST',body:new URLSearchParams(p)});if(r.status==401)location='/login';return r.ok?await r.json():{}}catch(e){return{}}}
function send(p){
 if(!st)return;   // state not known yet
 const t=Date.now()+8000;
 for(const k in p){
  if(k=='power')pend.on={v:p[k]==1,t};
  else if(k=='mode'){pend.mode={v:p[k],t};pend.on={v:true,t}}
  else if(k=='eco'||k=='swing')pend[k]={v:p[k]==1,t};
  else if(k=='step')continue;
  else if(k=='temp')pend.temp={v:+p[k],t};
  else pend[k]={v:p[k],t};
 }
 render();post('/api/set',p);
}
$('pwr').onclick=()=>send({power:val('on')?0:1});
$('tm').onclick=()=>{const v=val('temp');if(v>TMIN)send({temp:v-1})};
$('tp').onclick=()=>{const v=val('temp');if(v<TMAX)send({temp:v+1})};
$('tEco').onclick=()=>send({eco:val('eco')?0:1});
$('tSwing').onclick=()=>send({swing:val('swing')?0:1});
$('tStep').onclick=()=>send({step:1});

// mode and fan lists
function pick(title,keys,names,key,cur,deco){
 $('pickT').textContent=title;const L=$('pickL');L.innerHTML='';
 keys.forEach(k=>{const b=document.createElement('button');b.className='opt'+(k==cur?' sel':'');
  if(k==cur)b.setAttribute('aria-current','true');
  const s=document.createElement('span');s.textContent=names[k];deco(b,k,s);
  b.onclick=()=>{$('dPick').close();send({[key]:k})};L.appendChild(b)});
 $('dPick').showModal()}
$('tMode').onclick=()=>pick(TX.mode,MODES,TX.modes,'mode',val('on')?val('mode'):null,(b,k,s)=>b.append(ico(k),s));
$('tFan').onclick=()=>pick(TX.fan,FANS,TX.fans,'fan',val('fan'),(b,k,s)=>{const x=document.createElement('div');
 x.innerHTML='<i></i><i></i><i></i><i></i>';bars(x,k);b.append(s,x)});

// timers: 30 minute steps up to 24 hours, like the wired remote
const sel={off:120,on:480};
const dur=m=>(m>=60?Math.floor(m/60)+' h':'')+(m%60?(m>=60?' ':'')+m%60+' min':'');
function drawTimers(){[['off','xOff',TX.tOff,TX.offAt],['on','xOn',TX.tOn,TX.onAt]].forEach(([k,id,lab,at])=>{
 const box=$(id),run=st.timer[k];
 const key=run?'run':'set';
 if(box.dataset.k!=key){box.dataset.k=key;
  box.innerHTML='<p></p><div class="r">'+(run?'':'<button class="step"></button>')+'<span class="v"></span>'+(run?'':'<button class="step"></button>')+'<button class="btn2'+(run?'':' pri')+'"></button></div>';
  const [p,r]=box.children,b=[...r.querySelectorAll('button')];p.textContent=lab;
  const act=b.pop();act.textContent=run?TX.cancel:TX.start;act.ariaLabel=act.textContent+': '+lab;
  act.onclick=async()=>{act.disabled=true;await post('/api/timer',{[k]:run?0:sel[k]});await load();act.disabled=false};
  if(!run){b[0].append(ico('minus'));b[1].append(ico('plus'));b[0].ariaLabel=TX.less;b[1].ariaLabel=TX.more;
   b[0].onclick=()=>{sel[k]=Math.max(30,sel[k]-30);drawTimers()};b[1].onclick=()=>{sel[k]=Math.min(1440,sel[k]+30);drawTimers()}}
 }
 box.querySelector('p').textContent=run?at+atTime(run):lab;
 box.querySelector('.v').textContent=run?dur(Math.ceil(run/60)):dur(sel[k])})}
const openTimer=()=>{if(st){drawTimers();$('dTimer').showModal()}};
$('bTimer').onclick=$('pOff').onclick=$('pOn').onclick=openTimer;
$('tClose').onclick=()=>$('dTimer').close();

$('newYes').onclick=async()=>{const f=$('cNew').dataset.f;$('newTxt').textContent=TX.restarting;
 document.querySelectorAll('#cNew button').forEach(b=>b.disabled=true);
 await post('/api/feature',{f,on:1});setTimeout(()=>location.reload(),12000)};
$('newNo').onclick=async()=>{const f=$('cNew').dataset.f;$('cNew').classList.add('hide');await post('/api/feature',{f,dismiss:1});load()};
load();setInterval(()=>{if(!document.hidden)load()},2000);
document.addEventListener('visibilitychange',()=>{if(!document.hidden)load()});
</script></body></html>)HTML";

// ------------------------------------------------------------------
// Weekly schedule page (item format: see schedule.h)
// ------------------------------------------------------------------
static const char SCHEDULE_PAGE[] = WEB_HEAD WEB_CSS R"HTML(
.row{display:flex;justify-content:space-between;align-items:center;gap:12px}
.t{font-size:17px;font-weight:600}.note{font-size:13px;color:var(--tx2);line-height:1.4;margin:6px 0 0}
#clk{margin-top:10px;font-size:14px}
#msg{font-size:14px;font-weight:600;text-align:center;min-height:20px;margin:0 0 8px}
.it{display:flex;align-items:center;gap:12px;border-top:1px solid var(--line);padding:4px 0}
.it:first-child{border-top:0}
.it .open{flex:1;min-width:0;display:flex;align-items:center;gap:14px;border:0;background:none;text-align:left;padding:10px 0}
.it .tm{font-size:24px;font-weight:700;font-variant-numeric:tabular-nums;width:72px;flex:none}
.it b{display:block;font-size:16px;font-weight:600}.it small{display:block;font-size:13px;color:var(--tx2);margin-top:1px}
.it.no .open{opacity:.5}
.empty{color:var(--tx2);margin:4px 0 10px;line-height:1.45}
.full{width:100%;margin-top:10px}
.seg{display:grid;gap:6px;grid-auto-flow:column;grid-auto-columns:minmax(0,1fr)}
.seg button{border:0;border-radius:13px;padding:0 2px;min-height:44px;background:var(--fill);font-size:15px}
@media(max-width:359px){.seg{gap:4px}.seg button{font-size:13px}}
.seg button.sel{background:var(--ac);color:var(--on);font-weight:600}
.f{margin-top:16px}.f>.lbl{margin-bottom:6px}
input[type=time],select{width:100%;min-height:48px;border-radius:14px;border:1px solid var(--line);background:var(--card);padding:8px 12px;font-size:18px}
.num{display:flex;align-items:center;gap:8px}
.num button{width:48px;height:48px;border:0;border-radius:15px;background:var(--fill);display:grid;place-items:center;padding:0}
.num span{flex:1;text-align:center;font-size:24px;font-weight:700}
.btns{display:flex;gap:8px;margin-top:20px}.btns button{flex:1}
.del{color:var(--red)}
#e-err{margin:12px 0 0;font-size:14px;font-weight:600}#e-err:empty{display:none}
</style></head><body>)HTML" WEB_SYMBOLS R"HTML(
<header class="head"><a class="hb" id="back" href="/">)HTML" WEB_BACK R"HTML(<h1 data-t="title"></h1></header>
<div class="card">
  <div class="row"><div data-t="intro"></div><button class="sw" id="on" role="switch"></button></div>
  <div id="clk"></div>
</div>
<div id="msg" role="status"></div>
<div class="card"><div id="list"></div><button class="btn2 pri full" id="add" data-t="add"></button></div>
<div class="card" id="cSkip">
  <div class="t" data-t="skip"></div><p class="note" style="margin:2px 0 12px" data-t="skipD"></p>
  <div class="seg" id="skip"></div>
</div>
<div class="card"><p class="note" style="margin:0" data-t="remote"></p></div>
<dialog id="ed">
  <h2 id="e-title"></h2>
  <div class="seg" id="e-act"></div>
  <div class="f"><label class="lbl" for="e-time" data-t="time"></label><input type="time" id="e-time" required></div>
  <div class="f"><p class="lbl" data-t="days"></p><div class="seg" id="e-days"></div></div>
  <div class="f" id="f-mode"><label class="lbl" for="e-mode" data-t="mode"></label><select id="e-mode"></select></div>
  <div class="f" id="f-temp"><p class="lbl" data-t="temp"></p><div class="num"><button id="e-tm"><svg class="ic"><use href="#i-minus"/></svg></button><span id="e-temp"></span><button id="e-tp"><svg class="ic"><use href="#i-plus"/></svg></button></div></div>
  <div class="f" id="f-fan"><label class="lbl" for="e-fan" data-t="fan"></label><select id="e-fan"></select></div>
  <p class="note" id="e-note"></p>
  <p class="err" id="e-err" role="alert"></p>
  <div class="btns"><button class="btn2 del" id="e-del" data-t="del"></button><button class="btn2" id="e-no" data-t="cancel"></button><button class="btn2 pri" id="e-ok" data-t="save"></button></div>
</dialog>

<script>
const LANG='%LANG%',TMIN=%TMIN%,TMAX=%TMAX%;
const TX={
 it:{title:'Programma settimanale',intro:'Accende, spegne o cambia temperatura agli orari scelti.',
  add:'Aggiungi orario',empty:'Nessun orario. Aggiungi per esempio un\'accensione alle 7:00 nei giorni feriali e uno spegnimento alle 23:00.',
  skip:'Giorni di pausa',skipD:'Nei giorni scelti il programma non viene eseguito, una volta sola. Poi riprende.',
  remote:'Gli orari sono eseguiti dall\'Atom, che usa l\'ora di internet. Se usi già i timer del comando a filo, disattivali lì: altrimenti valgono entrambi. Un orario perso da più di 10 minuti, per esempio per un blackout, viene saltato.',
  time:'Ora',days:'Giorni',mode:'Modalità',temp:'Temperatura',fan:'Ventola',fanIn:'ventola',del:'Elimina',cancel:'Annulla',save:'Salva',
  eNew:'Nuovo orario',eEdit:'Modifica orario',acts:['Spegni','Accendi','Temperatura'],keep:'Come impostata',
  nTemp:'Cambia solo la temperatura, se l\'unità è accesa in Auto, Freddo o Caldo.',
  noDays:'Scegli almeno un giorno',noTime:'Inserisci l\'ora',max:'Hai raggiunto il numero massimo di orari',
  saved:'Salvato',fail:'Non salvato: riprova',active:'Attiva',less:'Meno',more:'Più',
  clock:'Ora dell\'Atom: ',noClock:'L\'Atom non conosce ancora l\'ora: serve internet. Il programma resta fermo.',diff:'. È diversa da quella di questo dispositivo: controlla il fuso orario in Impostazioni.',
  all:'Tutti i giorni',work:'Lun–ven',wkend:'Sab e dom',wd:['Lun','Mar','Mer','Gio','Ven','Sab','Dom'],
  modes:['Auto','Freddo','Caldo','Deumidifica','Solo ventola'],fans:['Auto','Silenziosa','Bassa','Media','Alta']},
 en:{title:'Weekly schedule',intro:'Turns on, turns off or changes the temperature at the times you choose.',
  add:'Add a time',empty:'No times yet. For example, add a turn on at 7:00 on weekdays and a turn off at 23:00.',
  skip:'Days off',skipD:'On the chosen days the schedule does not run, once. Then it resumes.',
  remote:'The schedule runs on the Atom, which gets the time from the internet. If you already use the timers of the wired remote, turn them off there: otherwise both apply. A time missed by more than 10 minutes, for example because of a power cut, is skipped.',
  time:'Time',days:'Days',mode:'Mode',temp:'Temperature',fan:'Fan',fanIn:'fan',del:'Delete',cancel:'Cancel',save:'Save',
  eNew:'New time',eEdit:'Edit time',acts:['Turn off','Turn on','Temperature'],keep:'Leave as it is',
  nTemp:'Only changes the temperature, if the unit is on in Auto, Cool or Heat.',
  noDays:'Choose at least one day',noTime:'Enter the time',max:'You reached the maximum number of times',
  saved:'Saved',fail:'Not saved: try again',active:'Active',less:'Less',more:'More',
  clock:'Time on the Atom: ',noClock:'The Atom does not know the time yet: it needs internet. The schedule is paused.',diff:'. It differs from the time on this device: check the time zone in Settings.',
  all:'Every day',work:'Mon–Fri',wkend:'Sat and Sun',wd:['Mon','Tue','Wed','Thu','Fri','Sat','Sun'],
  modes:['Auto','Cool','Heat','Dry','Fan only'],fans:['Auto','Quiet','Low','Medium','High']},
 es:{title:'Programa semanal',intro:'Enciende, apaga o cambia la temperatura a las horas que elijas.',
  add:'Añadir horario',empty:'Sin horarios. Por ejemplo, añade un encendido a las 7:00 los días laborables y un apagado a las 23:00.',
  skip:'Días de pausa',skipD:'En los días elegidos el programa no se ejecuta, una sola vez. Después continúa.',
  remote:'Los horarios los ejecuta el Atom, que toma la hora de internet. Si ya usas los temporizadores del mando con cable, desactívalos allí: si no, valen los dos. Un horario perdido por más de 10 minutos, por ejemplo por un corte de luz, se omite.',
  time:'Hora',days:'Días',mode:'Modo',temp:'Temperatura',fan:'Ventilador',fanIn:'ventilador',del:'Eliminar',cancel:'Cancelar',save:'Guardar',
  eNew:'Nuevo horario',eEdit:'Editar horario',acts:['Apagar','Encender','Temperatura'],keep:'Dejar como está',
  nTemp:'Solo cambia la temperatura, si la unidad está encendida en Auto, Frío o Calor.',
  noDays:'Elige al menos un día',noTime:'Introduce la hora',max:'Has alcanzado el número máximo de horarios',
  saved:'Guardado',fail:'No guardado: inténtalo de nuevo',active:'Activo',less:'Menos',more:'Más',
  clock:'Hora del Atom: ',noClock:'El Atom aún no conoce la hora: necesita internet. El programa está en pausa.',diff:'. Es distinta de la de este dispositivo: comprueba la zona horaria en Ajustes.',
  all:'Todos los días',work:'Lun–vie',wkend:'Sáb y dom',wd:['Lun','Mar','Mié','Jue','Vie','Sáb','Dom'],
  modes:['Auto','Frío','Calor','Deshumidificar','Solo ventilador'],fans:['Auto','Silencioso','Baja','Media','Alta']},
 de:{title:'Wochenplan',intro:'Schaltet zu den gewählten Zeiten ein oder aus oder ändert die Temperatur.',
  add:'Zeit hinzufügen',empty:'Noch keine Zeiten. Füge zum Beispiel werktags Einschalten um 7:00 und täglich Ausschalten um 23:00 hinzu.',
  skip:'Pausentage',skipD:'An den gewählten Tagen läuft der Zeitplan einmal nicht. Danach geht er weiter.',
  remote:'Der Zeitplan läuft auf dem Atom, der die Uhrzeit aus dem Internet holt. Wenn du schon die Timer der Kabelfernbedienung nutzt, schalte sie dort aus, sonst gelten beide. Eine um mehr als 10 Minuten verpasste Zeit, zum Beispiel wegen eines Stromausfalls, wird übersprungen.',
  time:'Uhrzeit',days:'Tage',mode:'Modus',temp:'Temperatur',fan:'Lüfter',fanIn:'Lüfter',del:'Löschen',cancel:'Abbrechen',save:'Sichern',
  eNew:'Neue Zeit',eEdit:'Zeit bearbeiten',acts:['Aus','Ein','Temperatur'],keep:'Unverändert lassen',
  nTemp:'Ändert nur die Temperatur, wenn das Gerät in Auto, Kühlen oder Heizen läuft.',
  noDays:'Wähle mindestens einen Tag',noTime:'Gib die Uhrzeit ein',max:'Die maximale Anzahl an Zeiten ist erreicht',
  saved:'Gesichert',fail:'Nicht gesichert: versuche es erneut',active:'Aktiv',less:'Weniger',more:'Mehr',
  clock:'Uhrzeit des Atom: ',noClock:'Der Atom kennt die Uhrzeit noch nicht: Er braucht Internet. Der Zeitplan pausiert.',diff:'. Sie weicht von der Uhrzeit dieses Geräts ab: Prüfe die Zeitzone in den Einstellungen.',
  all:'Jeden Tag',work:'Mo–Fr',wkend:'Sa und So',wd:['Mo','Di','Mi','Do','Fr','Sa','So'],
  modes:['Auto','Kühlen','Heizen','Entfeuchten','Nur Lüfter'],fans:['Auto','Leise','Niedrig','Mittel','Hoch']},
 fr:{title:"Programme hebdomadaire",intro:"Allume, éteint ou change la température aux heures choisies.",
  add:"Ajouter un horaire",empty:"Aucun horaire. Ajoutez par exemple un allumage à 7:00 en semaine et une extinction à 23:00.",
  skip:"Jours de pause",skipD:"Les jours choisis, le programme n'est pas exécuté, une seule fois. Puis il reprend.",
  remote:"Les horaires sont exécutés par l'Atom, qui prend l'heure sur internet. Si vous utilisez déjà les minuteries de la télécommande filaire, désactivez-les : sinon les deux s'appliquent. Un horaire manqué de plus de 10 minutes, par exemple à cause d'une coupure de courant, est ignoré.",
  time:"Heure",days:"Jours",mode:"Mode",temp:"Température",fan:"Ventilateur",fanIn:"ventilateur",del:"Supprimer",cancel:"Annuler",save:"Enregistrer",
  eNew:"Nouvel horaire",eEdit:"Modifier l'horaire",acts:["Éteindre","Allumer","Température"],keep:"Laisser tel quel",
  nTemp:"Change seulement la température, si l'unité est allumée en Auto, Froid ou Chaud.",
  noDays:"Choisissez au moins un jour",noTime:"Saisissez l'heure",max:"Nombre maximal d'horaires atteint",
  saved:"Enregistré",fail:"Non enregistré : réessayez",active:"Actif",less:"Moins",more:"Plus",
  clock:"Heure de l'Atom : ",noClock:"L'Atom ne connaît pas encore l'heure : il a besoin d'internet. Le programme est en pause.",diff:". Elle est différente de celle de cet appareil : vérifiez le fuseau horaire dans les Réglages.",
  all:"Tous les jours",work:"Lun–ven",wkend:"Sam et dim",wd:["Lun","Mar","Mer","Jeu","Ven","Sam","Dim"],
  modes:["Auto","Froid","Chaud","Déshumidifier","Ventilation"],fans:["Auto","Silencieux","Faible","Moyen","Fort"]}
}[LANG];
document.documentElement.lang=LANG;
const $=id=>document.getElementById(id);
document.querySelectorAll('[data-t]').forEach(e=>e.textContent=TX[e.dataset.t]);
$('back').ariaLabel={it:'Indietro',en:'Back',es:'Atrás',de:'Zurück',fr:'Retour'}[LANG];
$('on').ariaLabel=TX.title;$('e-tm').ariaLabel=TX.less;$('e-tp').ariaLabel=TX.more;
const p2=n=>String(n).padStart(2,'0'),hm=m=>p2(Math.floor(m/60))+':'+p2(m%60);
const hasTemp=m=>m<3;
let st=null,items=[],cur=null,idx=-1;

function say(t,bad){$('msg').textContent=t;$('msg').className=bad?'err':'ok';if(!bad)setTimeout(()=>{if($('msg').textContent==t)$('msg').textContent=''},2500)}
function take(j){st=j;items=j.items?j.items.split(';').map(s=>{const v=s.split(',').map(Number);return{en:v[0],days:v[1],min:v[2],act:v[3],mode:v[4],temp:v[5],fan:v[6]}}):[];render()}
const text=l=>l.map(i=>[i.en?1:0,i.days,i.min,i.act,i.mode,i.temp,i.fan].join()).join(';');
async function load(){
 try{const r=await fetch('/api/schedule',{cache:'no-store'});if(r.status==401){location='/login?r=/schedule';return}if(!r.ok)throw 0;take(await r.json())}catch(e){say(TX.fail,1)}}
async function save(p){
 try{const r=await fetch('/api/schedule',{method:'POST',body:new URLSearchParams(p)});
  if(r.status==401){location='/login?r=/schedule';return false}if(!r.ok)throw 0;take(await r.json());say(TX.saved);return true}
 catch(e){say(TX.fail,1);if(st)render();return false}}

function daysText(d){if(d==127)return TX.all;if(d==31)return TX.work;if(d==96)return TX.wkend;return TX.wd.filter((x,i)=>d>>i&1).join(', ')}
function whatText(i){return i.act==0?TX.acts[0]:i.act==2?TX.acts[2]+' '+i.temp+'°':
 TX.acts[1]+' · '+TX.modes[i.mode]+(hasTemp(i.mode)?' '+i.temp+'°':'')+(i.fan?' · '+TX.fanIn+' '+TX.fans[i.fan-1].toLowerCase():'')}
function render(){
 $('on').classList.toggle('on',st.week.on);$('on').setAttribute('aria-checked',st.week.on);
 const c=st.clock,k=$('clk');
 if(!c.ok){k.textContent=TX.noClock;k.className='err'}
 else{const n=new Date(),d=Math.abs(n.getHours()*60+n.getMinutes()-c.min),bad=Math.min(d,1440-d)>3;
  k.textContent=TX.clock+(/en|de/.test(LANG)?TX.wd[c.wd]:TX.wd[c.wd].toLowerCase())+' '+hm(c.min)+(bad?TX.diff:'');k.className=bad?'err':'sub'}
 const L=$('list');L.innerHTML='';
 if(!items.length){const p=document.createElement('p');p.className='empty';p.textContent=TX.empty;L.append(p)}
 items.map((x,i)=>[x,i]).sort((a,b)=>a[0].min-b[0].min||a[1]-b[1]).forEach(([x,i])=>{
  const r=document.createElement('div');r.className='it'+(x.en?'':' no');
  r.innerHTML='<button class="open"><span class="tm"></span><span><b></b><small></small></span></button><button class="sw" role="switch"></button>';
  r.querySelector('.tm').textContent=hm(x.min);r.querySelector('b').textContent=whatText(x);r.querySelector('small').textContent=daysText(x.days);
  r.querySelector('.open').onclick=()=>edit(i);
  const s=r.querySelector('.sw');s.classList.toggle('on',!!x.en);s.setAttribute('aria-checked',!!x.en);s.ariaLabel=TX.active+' '+hm(x.min);
  s.onclick=()=>save({items:text(items.map((y,j)=>j==i?{...y,en:y.en?0:1}:y))});
  L.append(r)});
 $('add').disabled=items.length>=st.max;if($('add').disabled)$('add').textContent=TX.max;else $('add').textContent=TX.add;
 $('cSkip').classList.toggle('hide',!c.ok||!items.length);
 [...$('skip').children].forEach((b,i)=>{const on=st.skip>>i&1;b.classList.toggle('sel',!!on);b.setAttribute('aria-pressed',!!on)});
}
function chips(id,names,fn){names.forEach((n,i)=>{const b=document.createElement('button');b.textContent=n;b.onclick=()=>fn(i);$(id).append(b)})}
chips('skip',TX.wd,i=>save({skip:st.skip^1<<i}));
chips('e-act',TX.acts,i=>{cur.act=i;draw()});
chips('e-days',TX.wd,i=>{cur.days^=1<<i;draw()});
TX.modes.forEach((m,i)=>$('e-mode').add(new Option(m,i)));
[TX.keep,...TX.fans].forEach((m,i)=>$('e-fan').add(new Option(m,i)));
$('on').onclick=()=>save({on:st.week.on?0:1});

function draw(){
 [...$('e-act').children].forEach((b,i)=>{b.classList.toggle('sel',i==cur.act);b.setAttribute('aria-pressed',i==cur.act)});
 [...$('e-days').children].forEach((b,i)=>{const on=cur.days>>i&1;b.classList.toggle('sel',!!on);b.setAttribute('aria-pressed',!!on)});
 $('f-mode').classList.toggle('hide',cur.act!=1);$('f-fan').classList.toggle('hide',cur.act!=1);
 $('f-temp').classList.toggle('hide',cur.act==0||cur.act==1&&!hasTemp(cur.mode));
 $('e-mode').value=cur.mode;$('e-fan').value=cur.fan;$('e-temp').textContent=cur.temp+'°';
 $('e-note').textContent=cur.act==2?TX.nTemp:'';$('e-err').textContent='';
}
function edit(i){idx=i;cur=i<0?{en:1,days:31,min:420,act:1,mode:0,temp:22,fan:0}:{...items[i]};
 $('e-title').textContent=i<0?TX.eNew:TX.eEdit;$('e-del').classList.toggle('hide',i<0);
 $('e-time').value=hm(cur.min);draw();$('ed').showModal()}
$('add').onclick=()=>edit(-1);
$('e-mode').onchange=()=>{cur.mode=+$('e-mode').value;draw()};
$('e-fan').onchange=()=>{cur.fan=+$('e-fan').value};
$('e-tm').onclick=()=>{if(cur.temp>TMIN)cur.temp--;draw()};
$('e-tp').onclick=()=>{if(cur.temp<TMAX)cur.temp++;draw()};
$('e-no').onclick=()=>$('ed').close();
async function commit(l,p){$('e-ok').disabled=$('e-del').disabled=true;const ok=await save({items:text(l),...p});
 $('e-ok').disabled=$('e-del').disabled=false;if(ok)$('ed').close();else $('e-err').textContent=TX.fail}
$('e-ok').onclick=()=>{const v=$('e-time').value;
 if(!v){$('e-err').textContent=TX.noTime;return}if(!cur.days){$('e-err').textContent=TX.noDays;return}
 cur.min=+v.slice(0,2)*60+ +v.slice(3,5);
 // the first item also turns the schedule on
 commit(idx<0?[...items,cur]:items.map((x,i)=>i==idx?cur:x),idx<0&&!items.length?{on:1}:{})};
$('e-del').onclick=()=>commit(items.filter((x,i)=>i!=idx),{});
load();setInterval(()=>{if(!document.hidden&&!$('ed').open)load()},30000);
document.addEventListener('visibilitychange',()=>{if(!document.hidden&&!$('ed').open)load()});
</script></body></html>)HTML";

// ------------------------------------------------------------------
// Firmware update page
// ------------------------------------------------------------------
static const char UPDATE_PAGE[] = WEB_HEAD WEB_CSS R"HTML(
input[type=file]{width:100%;margin:8px 0 16px}
.btn{width:100%;padding:12px;border:0;border-radius:14px;background:var(--ac);color:var(--on);font-size:16px}
.btn:disabled{opacity:.45}
.bar{height:8px;background:var(--fill);border-radius:4px;overflow:hidden;margin-top:16px;display:none}
.fill{height:100%;width:0;background:var(--ac);transition:width .2s}
#msg{margin-top:12px;font-size:14px;min-height:20px}
.note{font-size:12px;color:var(--tx2);margin-top:16px}
</style></head><body>
<header class="head"><a class="hb" id="back" href="/settings">)HTML" WEB_BACK R"HTML(<h1 data-t="title"></h1></header>
<div class="card">
<div class="sub"><span data-t="installed"></span>: <b>%VER%</b></div>
<input type="file" id="f" accept=".bin">
<button class="btn" id="b" disabled data-t="go"></button>
<div class="bar" id="bar"><div class="fill" id="fill"></div></div>
<div id="msg"></div>
<div class="note" id="note"></div>
</div>
<script>
const LANG='%LANG%';
const TX={
 it:{title:'Aggiornamento firmware',installed:'Versione installata',go:'Aggiorna firmware',
  up:'Caricamento…',done:'Aggiornato. Riavvio in corso…',lost:'Connessione persa',
  note:'Usa il file <b>firmware.bin</b>, non firmware.factory.bin.<br>Durante l\'aggiornamento non togliere corrente all\'unità.',
  E_FACTORY:'Questo è il file factory: scegli firmware.bin',E_AUTH:'Non autorizzato',E_SPACE:'Spazio insufficiente',
  E_IMAGE:'Il file non è un firmware ESP32 valido',E_WRITE:'Errore di scrittura',E_END:'Aggiornamento non riuscito',E_ABORT:'Caricamento interrotto'},
 en:{title:'Firmware update',installed:'Installed version',go:'Update firmware',
  up:'Uploading…',done:'Updated. Restarting…',lost:'Connection lost',
  note:'Use <b>firmware.bin</b>, not firmware.factory.bin.<br>Do not power off the unit during the update.',
  E_FACTORY:'This is the factory file: choose firmware.bin',E_AUTH:'Unauthorized',E_SPACE:'Not enough space',
  E_IMAGE:'Not a valid ESP32 firmware',E_WRITE:'Write error',E_END:'Update failed',E_ABORT:'Upload aborted'},
 es:{title:'Actualizar firmware',installed:'Versión instalada',go:'Actualizar firmware',
  up:'Subiendo…',done:'Actualizado. Reiniciando…',lost:'Conexión perdida',
  note:'Usa el archivo <b>firmware.bin</b>, no firmware.factory.bin.<br>No cortes la corriente de la unidad durante la actualización.',
  E_FACTORY:'Este es el archivo factory: elige firmware.bin',E_AUTH:'No autorizado',E_SPACE:'Espacio insuficiente',
  E_IMAGE:'El archivo no es un firmware ESP32 válido',E_WRITE:'Error de escritura',E_END:'La actualización ha fallado',E_ABORT:'Subida interrumpida'},
 de:{title:'Firmware aktualisieren',installed:'Installierte Version',go:'Firmware aktualisieren',
  up:'Wird hochgeladen…',done:'Aktualisiert. Neustart läuft…',lost:'Verbindung verloren',
  note:'Verwende die Datei <b>firmware.bin</b>, nicht firmware.factory.bin.<br>Trenne das Gerät während der Aktualisierung nicht vom Strom.',
  E_FACTORY:'Das ist die Factory-Datei: Wähle firmware.bin',E_AUTH:'Nicht autorisiert',E_SPACE:'Nicht genug Speicherplatz',
  E_IMAGE:'Keine gültige ESP32-Firmware',E_WRITE:'Schreibfehler',E_END:'Aktualisierung fehlgeschlagen',E_ABORT:'Hochladen abgebrochen'},
 fr:{title:"Mise à jour du firmware",installed:"Version installée",go:"Mettre à jour",
  up:"Envoi…",done:"Mis à jour. Redémarrage…",lost:"Connexion perdue",
  note:"Utilisez le fichier <b>firmware.bin</b>, pas firmware.factory.bin.<br>Ne coupez pas le courant de l'unité pendant la mise à jour.",
  E_FACTORY:"C'est le fichier factory : choisissez firmware.bin",E_AUTH:"Non autorisé",E_SPACE:"Espace insuffisant",
  E_IMAGE:"Ce fichier n'est pas un firmware ESP32 valide",E_WRITE:"Erreur d'écriture",E_END:"Échec de la mise à jour",E_ABORT:"Envoi interrompu"}
}[LANG];
const $=id=>document.getElementById(id);
document.querySelectorAll('[data-t]').forEach(e=>e.textContent=TX[e.dataset.t]);
$('back').ariaLabel={it:'Indietro',en:'Back',es:'Atrás',de:'Zurück',fr:'Retour'}[LANG];
$('note').innerHTML=TX.note;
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
.logo{display:block;width:84px;height:84px;border-radius:19px;margin:calc(38px + env(safe-area-inset-top)) auto 12px;box-shadow:0 2px 8px rgba(0,0,0,.15)}
h1{text-align:center}.sub{text-align:center;margin-bottom:20px}
input[type=password]{width:100%;padding:12px;border-radius:14px;border:1px solid var(--line);font-size:16px;margin-bottom:12px;background:transparent;color:inherit}
.btn{width:100%;padding:12px;border:0;border-radius:14px;background:var(--ac);color:var(--on);font-size:16px}
#msg{text-align:center;margin-top:12px;font-size:14px;min-height:20px}
</style></head><body>
<img class="logo" src="/apple-touch-icon.png?v=2" alt="">
<div class="card">
<h1>%NAME%</h1><div class="sub" data-t="sub"></div>
<form method="POST" action="/login">
<input type="hidden" name="r" id="r">
<input type="password" name="p" id="p" autocomplete="current-password" autofocus>
<button class="btn" type="submit" data-t="go"></button>
</form>
<div id="msg" class="err"></div>
</div>
<script>
const LANG='%LANG%';
const TX={it:{sub:'Inserisci la password',go:'Accedi',bad:'Password errata',ph:'Password'},
          en:{sub:'Enter the password',go:'Sign in',bad:'Wrong password',ph:'Password'},
 es:{sub:'Introduce la contraseña',go:'Entrar',bad:'Contraseña incorrecta',ph:'Contraseña'},
 de:{sub:'Gib das Passwort ein',go:'Anmelden',bad:'Falsches Passwort',ph:'Passwort'},
 fr:{sub:"Saisissez le mot de passe",go:"Se connecter",bad:"Mot de passe incorrect",ph:"Mot de passe"}
}[LANG];
const $=id=>document.getElementById(id),q=new URLSearchParams(location.search);
document.querySelectorAll('[data-t]').forEach(e=>e.textContent=TX[e.dataset.t]);
$('p').placeholder=TX.ph;$('r').value=q.get('r')||'/';
if(q.get('e'))$('msg').textContent=TX.bad;
</script></body></html>)HTML";

// ------------------------------------------------------------------
// Settings page
// ------------------------------------------------------------------
static const char SETTINGS_PAGE[] = WEB_HEAD WEB_CSS R"HTML(
.row{display:flex;justify-content:space-between;align-items:center;gap:12px;padding:10px 0;border-top:1px solid var(--line)}
.row:first-of-type{border-top:0}
.row .t{font-size:16px}.row .d{font-size:13px;color:var(--tx2);margin-top:2px}
.tag{display:inline-block;font-size:11px;padding:2px 6px;border-radius:6px;background:var(--fill);color:var(--tx2);margin-left:6px;vertical-align:middle}
.tag.det{background:var(--org);color:var(--card)}
.note{font-size:12px;color:var(--tx2);margin-top:8px}
.link{display:block;padding:10px 0;border-top:1px solid var(--line)}.link:first-of-type{border-top:0}
.act{width:100%;border:0;border-radius:14px;padding:10px;font-size:15px;background:var(--fill);color:var(--ac);margin-top:8px}
#msg{position:sticky;top:calc(66px + env(safe-area-inset-top));z-index:6;max-width:460px;margin:0 auto 8px;padding:10px 14px;border-radius:14px;background:var(--ac);color:var(--on);font-size:15px;text-align:center}#msg:empty{display:none}
.f+.f{margin-top:12px}.f label{display:block;font-size:14px;color:var(--tx2);margin:0 0 4px}
.link{display:flex;justify-content:space-between;align-items:center;gap:10px}.link::after{content:"";width:8px;height:8px;border:solid var(--tx2);border-width:2px 2px 0 0;transform:rotate(45deg);flex:none;margin-right:3px}
.hstat{display:flex;align-items:center;gap:8px;font-size:16px}
.dot{width:10px;height:10px;border-radius:50%;background:var(--tx2);flex:none}.dot.ok{background:var(--ac)}.dot.no{background:var(--org)}
.qr{display:block;width:180px;height:180px;margin:16px auto 8px;border-radius:8px;background:#fff}
.code{text-align:center;font:600 22px ui-monospace,Menlo,monospace;letter-spacing:2px;margin:4px 0 12px}
.pri{display:block;text-align:center;padding:12px;border-radius:14px;background:var(--ac);color:var(--on)!important;font-size:16px;margin-top:8px}
.inrow{display:flex;flex-wrap:wrap;gap:8px;margin-top:8px}
.inrow input{flex:1;min-width:132px;padding:10px;border-radius:14px;border:1px solid var(--line);font:16px ui-monospace,Menlo,monospace;background:transparent;color:inherit}
.inrow button{flex-grow:1;border:0;border-radius:14px;padding:10px 12px;font-size:15px;background:var(--fill);color:var(--ac)}
select{width:100%;min-height:46px;padding:8px 10px;border-radius:14px;border:1px solid var(--line);background:var(--card);font-size:16px}
.danger{color:var(--red)!important}
#pf label{display:block;font-size:14px;color:var(--tx2);margin:10px 0 4px}
.pin{width:100%;padding:10px;border-radius:14px;border:1px solid var(--line);font-size:16px;background:transparent}
.note.err{color:var(--red)}.note.ok{color:var(--ac)}#pmsg:empty{display:none}
</style></head><body>
<header class="head"><a class="hb" id="back" href="/">)HTML" WEB_BACK R"HTML(<h1 data-t="title"></h1></header><div id="msg" role="status"></div>

<div class="card">
  <p class="lbl" data-t="region"></p>
  <div class="f"><label for="lang" data-t="lang"></label><select id="lang"></select></div>
  <div class="f"><label for="tz" data-t="tz"></label><select id="tz"></select></div>
  <div class="note" id="tzNow"></div>
</div>

<div class="card">
  <p class="lbl" id="kind"></p>
  <div class="hstat"><span class="dot" id="hdot"></span><span id="hstat">…</span></div>
  <div class="d note" id="hsub"></div>
  <div id="pairBox" class="hide">
    <img class="qr hide" id="qr" alt="QR">
    <div class="code" id="code"></div>
    <a class="pri hide" id="addHome" href="#" data-t="addHome"></a>
    <div class="note" id="pairNote"></div>
  </div>
  <div id="mBox" class="hide">
    <button class="act" id="mOpen"></button>
    <button class="act" id="mCode" data-t="mCode"></button>
    <div class="f" style="margin:14px 0 12px"><label for="mType" data-t="mType"></label><select id="mType"><option value="thermostat"></option><option value="ac"></option></select>
      <div class="note" id="mTypeD"></div></div>
    <div class="row"><div><div class="t" data-t="dry"></div><div class="d" data-t="dryD"></div></div><button class="sw" id="mDry"></button></div>
    <div class="row"><div><div class="t">Economy</div><div class="d" data-t="dryD"></div></div><button class="sw" id="mEco"></button></div>
  </div>
  <div class="row hide" id="hkCode" style="border-top:1px solid var(--line);margin-top:12px;display:block">
    <div class="t" data-t="newCode"></div>
    <div class="d" data-t="newCodeD"></div>
    <div class="inrow"><input id="codeIn" inputmode="numeric" maxlength="10" placeholder="123-45-678">
      <button id="rnd" data-t="random"></button><button id="saveCode" data-t="save"></button></div>
  </div>
  <button class="act danger" id="unpair" data-t="unpair"></button>
</div>

<div class="card">
  <p class="lbl">WiFi</p>
  <a class="link" href="/wifi" data-t="wifi"></a>
</div>

<div class="card">
  <p class="lbl" data-t="pass"></p>
  <div class="note err hide" id="defpass" style="margin:0 0 8px" data-t="passDef"></div>
  <form id="pf">
    <label for="pc" data-t="passCur"></label><input class="pin" id="pc" type="password" autocomplete="current-password" required>
    <label for="p1" data-t="passNew"></label><input class="pin" id="p1" type="password" autocomplete="new-password" maxlength="63" required>
    <label for="p2" data-t="passRep"></label><input class="pin" id="p2" type="password" autocomplete="new-password" maxlength="63" required>
    <button class="act" id="pgo" data-t="passGo"></button>
  </form>
  <div class="note" id="pmsg" role="alert"></div>
  <div class="note" data-t="passNote"></div>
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
  <a class="link" href="/logout" data-t="logout"></a>
</div>
<div class="note" style="text-align:center">%NAME% &middot; %VER%</div>

<script>
const LANG='%LANG%';
const TX={
 it:{title:'Impostazioni',region:'Lingua e ora',lang:'Lingua',wifi:'Reti salvate e hotspot',
  pass:'Password',passDef:'Stai usando la password iniziale, che è pubblica: cambiala.',passCur:'Password attuale',passNew:'Nuova password',passRep:'Ripeti la nuova password',passGo:'Cambia password',
  passNote:'Vale per queste pagine e per l\'hotspot. Gli altri dispositivi dovranno accedere di nuovo.',
  passOk:'Password cambiata',passWrong:'La password attuale non è corretta',passDiff:'Le due password nuove sono diverse',passBad:'Usa da 8 a 63 caratteri, senza lettere accentate',passErr:'Password non cambiata: riprova',tz:'Fuso orario',tzNow:'Ora dell\'Atom: ',tzNone:'Ora non ancora disponibile: serve internet.',tzOther:'Altro',features:'Funzioni opzionali',detection:'Riconoscimento automatico',diagnostics:'Diagnostica',
  featNote:'Attiva solo le funzioni che la tua unità supporta. Attivare o disattivare una funzione riavvia l\'Atom (circa 10 s).',
  auto:'Riconoscimento automatico',autoD:'Osserva il bus senza inviare nulla: se il comando a filo usa una funzione non attiva, ti propone di abilitarla.',
  reset:'Azzera i rilevamenti',diag:'Registra i bit sconosciuti',diagD:'Scrive nella pagina di stato i frame del bus quando cambiano bit non ancora decodificati. Utile per scoprire nuove funzioni.',
  status:'Pagina di stato e registro eventi',update:'Aggiornamento firmware',logout:'Esci',
  detected:'rilevata',notdet:'non rilevata',restarting:'Riavvio in corso…',saved:'Salvato',resetok:'Rilevamenti azzerati',
  paired:'Abbinato a Casa',notPaired:'Non abbinato',devices:'dispositivi Apple abbinati',conns:'connessioni attive',
  pairedNote:'Per abbinarlo a un\'altra casa, rimuovi prima l\'abbinamento.',
  scan:'Inquadra il QR con la fotocamera dell\'iPhone, oppure in Casa scegli Aggiungi accessorio e inserisci il codice.',
  unknown:'Codice sconosciuto: è stato impostato dal monitor seriale. Se non l\'hai mai cambiato è 466-37-726. Puoi impostarne uno nuovo qui sotto.',
  addHome:'Aggiungi a Casa',newCode:'Codice di abbinamento',newCodeD:'8 cifre. Serve per i nuovi abbinamenti, quelli esistenti restano validi.',
  random:'Casuale',save:'Salva',unpair:'Rimuovi abbinamento HomeKit',codeOk:'Codice salvato',codeBad:'Codice non valido: 8 cifre, non banali',
  confirmUnpair:'Rimuovere l\'abbinamento con Casa? L\'accessorio dovrà essere aggiunto di nuovo e stanza, scene e automazioni andranno rifatte.',
  unpaired:'Abbinamento rimosso. In Casa elimina l\'accessorio rimasto, poi aggiungilo di nuovo.',
  mWait:'In attesa del WiFi',mFail:'Matter non si è avviato: guarda la pagina di stato',mSafe:'Matter disattivato dopo errori ripetuti. Puoi riprovare o installare un altro firmware.',
  mPaired:'Abbinato',mOpenNow:'Abbinamento aperto ancora per ',min:' min',mOpen:'Aggiungi un altro sistema',mClose:'Chiudi abbinamento',mRetry:'Riprova ad avviare Matter',
  mScan:'Nell\'app (Casa, Google Home, Alexa, SmartThings, Home Assistant) scegli di aggiungere un dispositivo Matter e inquadra il QR o scrivi il codice. L\'app dirà che l\'accessorio non è certificato: è normale.',
  mType:'Tipo di dispositivo',mTypes:['Termostato','Condizionatore'],mTypeD:{thermostat:'Consigliato per Casa di Apple: termostato e ventola separati.',ac:'Consigliato per Alexa: un solo dispositivo, ventola compresa. In Casa di Apple, Auto diventa Freddo.'},
  mTypeC:'Cambiare tipo? L\'Atom si riavvia. Poi elimina l\'accessorio da ogni app e abbinalo di nuovo.',
  mCode:'Cambia codice di abbinamento',mUnpair:'Rimuovi tutti gli abbinamenti Matter',mConfirm:'Rimuovere tutti gli abbinamenti Matter? L\'accessorio andrà aggiunto di nuovo in ogni app. WiFi, programma e impostazioni restano.',
  dry:'Deumidificazione',dryD:'Aggiunge una presa nelle app. Riavvia l\'Atom. In Casa compare solo se la attivi prima dell\'abbinamento, e il nome va cambiato lì.',err:'Non riuscito, riprova',
  desc:{swing:'Oscillazione continua delle alette',louver:'Sposta le alette di un passo, come il tasto del comando a filo'}},
 en:{title:'Settings',region:'Language and time',lang:'Language',wifi:'Saved networks and hotspot',
  pass:'Password',passDef:'You are using the initial password, which is public: change it.',passCur:'Current password',passNew:'New password',passRep:'Repeat the new password',passGo:'Change password',
  passNote:'It is used for these pages and for the hotspot. Other devices will have to sign in again.',
  passOk:'Password changed',passWrong:'The current password is not correct',passDiff:'The two new passwords are different',passBad:'Use 8 to 63 characters, without accented letters',passErr:'Password not changed: try again',tz:'Time zone',tzNow:'Time on the Atom: ',tzNone:'Time not available yet: it needs internet.',tzOther:'Other',features:'Optional features',detection:'Auto-detection',diagnostics:'Diagnostics',
  featNote:'Enable only the features your unit supports. Enabling or disabling a feature restarts the Atom (about 10 s).',
  auto:'Auto-detection',autoD:'Watches the bus without sending anything: if the wired remote uses a feature that is not enabled, you are offered to enable it.',
  reset:'Reset detections',diag:'Log unknown bits',diagD:'Writes bus frames to the status page when bits that are not decoded yet change. Useful to discover new features.',
  status:'Status page and event log',update:'Firmware update',logout:'Log out',
  detected:'detected',notdet:'not detected',restarting:'Restarting…',saved:'Saved',resetok:'Detections reset',
  paired:'Paired with Home',notPaired:'Not paired',devices:'paired Apple devices',conns:'active connections',
  pairedNote:'To pair it with another home, remove the pairing first.',
  scan:'Scan the QR code with the iPhone camera, or in Home choose Add Accessory and enter the code.',
  unknown:'Unknown code: it was set from the serial monitor. If you never changed it, it is 466-37-726. You can set a new one below.',
  addHome:'Add to Home',newCode:'Pairing code',newCodeD:'8 digits. Used for new pairings, existing ones stay valid.',
  random:'Random',save:'Save',unpair:'Remove HomeKit pairing',codeOk:'Code saved',codeBad:'Invalid code: 8 digits, not trivial',
  confirmUnpair:'Remove the pairing with Home? The accessory must be added again, and rooms, scenes and automations set up again.',
  unpaired:'Pairing removed. In Home delete the leftover accessory, then add it again.',
  mWait:'Waiting for WiFi',mFail:'Matter could not start: see the status page',mSafe:'Matter disabled after repeated errors. You can try again or install another firmware.',
  mPaired:'Paired',mOpenNow:'Pairing open for ',min:' more min',mOpen:'Add another system',mClose:'Close pairing',mRetry:'Try to start Matter again',
  mScan:'In the app (Home, Google Home, Alexa, SmartThings, Home Assistant) choose to add a Matter device and scan the QR code or type the code. The app will say that the accessory is not certified: this is normal.',
  mType:'Device type',mTypes:['Thermostat','Air conditioner'],mTypeD:{thermostat:'Recommended for Apple Home: separate thermostat and fan.',ac:'Recommended for Alexa: a single device, fan included. In Apple Home, Auto becomes Cool.'},
  mTypeC:'Change the type? The Atom restarts. Then remove the accessory from every app and pair it again.',
  mCode:'Change the pairing code',mUnpair:'Remove all Matter pairings',mConfirm:'Remove all Matter pairings? The accessory must be added again in every app. WiFi, schedule and settings are kept.',
  dry:'Dry',dryD:'Adds an outlet in the apps. Restarts the Atom. Apple Home shows it only if you turn it on before pairing, and the name is to be changed there.',err:'It did not work, try again',
  desc:{swing:'Continuous louver swing',louver:'Moves the louvers one step, like the button on the wired remote'}},
 es:{title:'Ajustes',region:'Idioma y hora',lang:'Idioma',
  wifi:'Redes guardadas y punto de acceso',
  pass:'Contraseña',passDef:'Estás usando la contraseña inicial, que es pública: cámbiala.',passCur:'Contraseña actual',passNew:'Nueva contraseña',passRep:'Repite la nueva contraseña',passGo:'Cambiar contraseña',
  passNote:'Sirve para estas páginas y para el punto de acceso. Los demás dispositivos tendrán que entrar de nuevo.',
  passOk:'Contraseña cambiada',passWrong:'La contraseña actual no es correcta',passDiff:'Las dos contraseñas nuevas son distintas',passBad:'Usa de 8 a 63 caracteres, sin letras acentuadas',passErr:'Contraseña no cambiada: inténtalo de nuevo',tz:'Zona horaria',tzNow:'Hora del Atom: ',tzNone:'Hora aún no disponible: necesita internet.',tzOther:'Otra',features:'Funciones opcionales',detection:'Detección automática',diagnostics:'Diagnóstico',
  featNote:'Activa solo las funciones que tu unidad admite. Activar o desactivar una función reinicia el Atom (unos 10 s).',
  auto:'Detección automática',autoD:'Observa el bus sin enviar nada: si el mando con cable usa una función no activa, te propone activarla.',
  reset:'Borrar las detecciones',diag:'Registrar bits desconocidos',diagD:'Escribe en la página de estado las tramas del bus cuando cambian bits aún sin descifrar. Útil para descubrir nuevas funciones.',
  status:'Página de estado y registro de eventos',update:'Actualizar firmware',logout:'Cerrar sesión',
  detected:'detectada',notdet:'no detectada',restarting:'Reiniciando…',saved:'Guardado',resetok:'Detecciones borradas',
  paired:'Enlazado con Casa',notPaired:'No enlazado',devices:'dispositivos Apple enlazados',conns:'conexiones activas',
  pairedNote:'Para enlazarlo con otra casa, elimina antes el enlace.',
  scan:'Escanea el código QR con la cámara del iPhone, o en Casa elige Añadir accesorio e introduce el código.',
  unknown:'Código desconocido: se configuró desde el monitor serie. Si nunca lo cambiaste, es 466-37-726. Puedes poner uno nuevo aquí abajo.',
  addHome:'Añadir a Casa',newCode:'Código de enlace',newCodeD:'8 cifras. Sirve para enlaces nuevos, los existentes siguen siendo válidos.',
  random:'Aleatorio',save:'Guardar',unpair:'Eliminar enlace de HomeKit',codeOk:'Código guardado',codeBad:'Código no válido: 8 cifras, no triviales',
  confirmUnpair:'¿Eliminar el enlace con Casa? Habrá que añadir de nuevo el accesorio y rehacer habitación, escenas y automatizaciones.',
  unpaired:'Enlace eliminado. En Casa elimina el accesorio que queda y añádelo de nuevo.',
  mWait:'Esperando el WiFi',mFail:'Matter no se ha iniciado: mira la página de estado',mSafe:'Matter desactivado tras errores repetidos. Puedes reintentar o instalar otro firmware.',
  mPaired:'Enlazado',mOpenNow:'Enlace abierto durante ',min:' min más',mOpen:'Añadir otro sistema',mClose:'Cerrar el enlace',mRetry:'Volver a iniciar Matter',
  mScan:'En la app (Casa, Google Home, Alexa, SmartThings, Home Assistant) elige añadir un dispositivo Matter y escanea el código QR o escribe el código. La app dirá que el accesorio no está certificado: es normal.',
  mType:'Tipo de dispositivo',mTypes:['Termostato','Aire acondicionado'],mTypeD:{thermostat:'Recomendado para Casa de Apple: termostato y ventilador separados.',ac:'Recomendado para Alexa: un solo dispositivo, ventilador incluido. En Casa de Apple, Auto pasa a Frío.'},
  mTypeC:'¿Cambiar el tipo? El Atom se reinicia. Después elimina el accesorio de cada app y enlázalo de nuevo.',
  mCode:'Cambiar el código de enlace',mUnpair:'Eliminar todos los enlaces Matter',mConfirm:'¿Eliminar todos los enlaces Matter? Habrá que añadir de nuevo el accesorio en cada app. WiFi, programa y ajustes se conservan.',
  dry:'Deshumidificación',dryD:'Añade un enchufe en las apps. Reinicia el Atom. En Casa solo aparece si lo activas antes de enlazar, y el nombre se cambia allí.',err:'No ha funcionado, inténtalo de nuevo',
  desc:{swing:'Oscilación continua de las lamas',louver:'Mueve las lamas un paso, como el botón del mando con cable'}},
 de:{title:'Einstellungen',region:'Sprache und Uhrzeit',lang:'Sprache',
  wifi:'Gespeicherte Netzwerke und Hotspot',
  pass:'Passwort',passDef:'Du verwendest das öffentlich bekannte Startpasswort: Ändere es.',passCur:'Aktuelles Passwort',passNew:'Neues Passwort',passRep:'Neues Passwort wiederholen',passGo:'Passwort ändern',
  passNote:'Gilt für diese Seiten und für den Hotspot. Andere Geräte müssen sich neu anmelden.',
  passOk:'Passwort geändert',passWrong:'Das aktuelle Passwort ist nicht richtig',passDiff:'Die beiden neuen Passwörter sind verschieden',passBad:'Verwende 8 bis 63 Zeichen, ohne Umlaute oder Akzente',passErr:'Passwort nicht geändert: versuche es erneut',tz:'Zeitzone',tzNow:'Uhrzeit des Atom: ',tzNone:'Uhrzeit noch nicht verfügbar: Internet nötig.',tzOther:'Andere',features:'Optionale Funktionen',detection:'Automatische Erkennung',diagnostics:'Diagnose',
  featNote:'Aktiviere nur Funktionen, die dein Gerät unterstützt. Beim Ein- oder Ausschalten einer Funktion startet der Atom neu (etwa 10 s).',
  auto:'Automatische Erkennung',autoD:'Beobachtet den Bus, ohne etwas zu senden: Nutzt die Kabelfernbedienung eine nicht aktivierte Funktion, wird sie dir vorgeschlagen.',
  reset:'Erkennungen zurücksetzen',diag:'Unbekannte Bits protokollieren',diagD:'Schreibt Bus-Frames auf die Statusseite, wenn sich noch nicht entschlüsselte Bits ändern. Hilft, neue Funktionen zu finden.',
  status:'Statusseite und Ereignisprotokoll',update:'Firmware aktualisieren',logout:'Abmelden',
  detected:'erkannt',notdet:'nicht erkannt',restarting:'Neustart läuft…',saved:'Gesichert',resetok:'Erkennungen zurückgesetzt',
  paired:'Mit Home gekoppelt',notPaired:'Nicht gekoppelt',devices:'gekoppelte Apple-Geräte',conns:'aktive Verbindungen',
  pairedNote:'Um es mit einem anderen Zuhause zu koppeln, entferne zuerst die Kopplung.',
  scan:'Scanne den QR-Code mit der iPhone-Kamera oder wähle in Home „Gerät hinzufügen“ und gib den Code ein.',
  unknown:'Unbekannter Code: Er wurde über den seriellen Monitor gesetzt. Falls du ihn nie geändert hast, ist er 466-37-726. Unten kannst du einen neuen setzen.',
  addHome:'Zu Home hinzufügen',newCode:'Kopplungscode',newCodeD:'8 Ziffern. Gilt für neue Kopplungen, bestehende bleiben gültig.',
  random:'Zufällig',save:'Sichern',unpair:'HomeKit-Kopplung entfernen',codeOk:'Code gesichert',codeBad:'Ungültiger Code: 8 Ziffern, nicht trivial',
  confirmUnpair:'Kopplung mit Home entfernen? Das Gerät muss neu hinzugefügt und Raum, Szenen und Automationen müssen neu eingerichtet werden.',
  unpaired:'Kopplung entfernt. Lösche in Home das übrig gebliebene Gerät und füge es neu hinzu.',
  mWait:'Wartet auf WLAN',mFail:'Matter konnte nicht starten: siehe Statusseite',mSafe:'Matter nach wiederholten Fehlern deaktiviert. Du kannst es erneut versuchen oder eine andere Firmware installieren.',
  mPaired:'Gekoppelt',mOpenNow:'Kopplung noch offen für ',min:' min',mOpen:'Weiteres System hinzufügen',mClose:'Kopplung schließen',mRetry:'Matter erneut starten',
  mScan:'Wähle in der App (Home, Google Home, Alexa, SmartThings, Home Assistant) ein Matter-Gerät hinzuzufügen und scanne den QR-Code oder gib den Code ein. Die App meldet, dass das Gerät nicht zertifiziert ist: Das ist normal.',
  mType:'Gerätetyp',mTypes:['Thermostat','Klimaanlage'],mTypeD:{thermostat:'Empfohlen für Apple Home: Thermostat und Lüfter getrennt.',ac:'Empfohlen für Alexa: ein einziges Gerät, mit Lüfter. In Apple Home wird aus Auto Kühlen.'},
  mTypeC:'Typ ändern? Der Atom startet neu. Entferne danach das Gerät aus jeder App und kopple es erneut.',
  mCode:'Kopplungscode ändern',mUnpair:'Alle Matter-Kopplungen entfernen',mConfirm:'Alle Matter-Kopplungen entfernen? Das Gerät muss in jeder App neu hinzugefügt werden. WLAN, Zeitplan und Einstellungen bleiben erhalten.',
  dry:'Entfeuchten',dryD:'Fügt in den Apps eine Steckdose hinzu. Startet den Atom neu. In Home erscheint sie nur, wenn du sie vor dem Koppeln aktivierst, und der Name wird dort geändert.',err:'Fehlgeschlagen, versuche es erneut',
  desc:{swing:'Lamellen schwenken dauerhaft',louver:'Bewegt die Lamellen einen Schritt, wie die Taste der Kabelfernbedienung'}},
 fr:{title:"Réglages",region:"Langue et heure",lang:"Langue",
  wifi:"Réseaux enregistrés et point d'accès",
  pass:"Mot de passe",passDef:"Vous utilisez le mot de passe initial, qui est public : changez-le.",passCur:"Mot de passe actuel",passNew:"Nouveau mot de passe",passRep:"Répétez le nouveau mot de passe",passGo:"Changer le mot de passe",
  passNote:"Il sert pour ces pages et pour le point d'accès. Les autres appareils devront se reconnecter.",
  passOk:"Mot de passe changé",passWrong:"Le mot de passe actuel est incorrect",passDiff:"Les deux nouveaux mots de passe sont différents",passBad:"Utilisez de 8 à 63 caractères, sans lettres accentuées",passErr:"Mot de passe non changé : réessayez",tz:"Fuseau horaire",tzNow:"Heure de l'Atom : ",tzNone:"Heure pas encore disponible : internet est nécessaire.",tzOther:"Autre",features:"Fonctions optionnelles",detection:"Détection automatique",diagnostics:"Diagnostic",
  featNote:"Activez seulement les fonctions prises en charge par votre unité. Activer ou désactiver une fonction redémarre l'Atom (environ 10 s).",
  auto:"Détection automatique",autoD:"Observe le bus sans rien envoyer : si la télécommande filaire utilise une fonction inactive, il vous est proposé de l'activer.",
  reset:"Effacer les détections",diag:"Enregistrer les bits inconnus",diagD:"Écrit dans la page d'état les trames du bus quand des bits pas encore décodés changent. Utile pour découvrir de nouvelles fonctions.",
  status:"Page d'état et journal",update:"Mise à jour du firmware",logout:"Se déconnecter",
  detected:"détectée",notdet:"non détectée",restarting:"Redémarrage…",saved:"Enregistré",resetok:"Détections effacées",
  paired:"Jumelé avec Maison",notPaired:"Non jumelé",devices:"appareils Apple jumelés",conns:"connexions actives",
  pairedNote:"Pour le jumeler avec un autre domicile, supprimez d'abord le jumelage.",
  scan:"Scannez le code QR avec l'appareil photo de l'iPhone, ou dans Maison choisissez Ajouter un accessoire et saisissez le code.",
  unknown:"Code inconnu : il a été défini depuis le moniteur série. Si vous ne l'avez jamais changé, c'est 466-37-726. Vous pouvez en définir un nouveau ci-dessous.",
  addHome:"Ajouter à Maison",newCode:"Code de jumelage",newCodeD:"8 chiffres. Sert aux nouveaux jumelages, les existants restent valables.",
  random:"Aléatoire",save:"Enregistrer",unpair:"Supprimer le jumelage HomeKit",codeOk:"Code enregistré",codeBad:"Code non valide : 8 chiffres, pas trop simples",
  confirmUnpair:"Supprimer le jumelage avec Maison ? Il faudra ajouter à nouveau l'accessoire et refaire pièce, scènes et automatisations.",
  unpaired:"Jumelage supprimé. Dans Maison, supprimez l'accessoire restant, puis ajoutez-le à nouveau.",
  mWait:"En attente du Wi-Fi",mFail:"Matter n'a pas démarré : consultez la page d'état",mSafe:"Matter désactivé après des erreurs répétées. Vous pouvez réessayer ou installer un autre firmware.",
  mPaired:"Jumelé",mOpenNow:"Jumelage encore ouvert pendant ",min:" min",mOpen:"Ajouter un autre système",mClose:"Fermer le jumelage",mRetry:"Relancer Matter",
  mScan:"Dans l'app (Maison, Google Home, Alexa, SmartThings, Home Assistant), choisissez d'ajouter un appareil Matter et scannez le code QR ou saisissez le code. L'app dira que l'accessoire n'est pas certifié : c'est normal.",
  mType:"Type d'appareil",mTypes:["Thermostat","Climatiseur"],mTypeD:{thermostat:"Conseillé pour Maison d'Apple : thermostat et ventilateur séparés.",ac:"Conseillé pour Alexa : un seul appareil, ventilateur compris. Dans Maison d'Apple, Auto devient Froid."},
  mTypeC:"Changer le type ? L'Atom redémarre. Supprimez ensuite l'accessoire de chaque app et jumelez-le à nouveau.",
  mCode:"Changer le code de jumelage",mUnpair:"Supprimer tous les jumelages Matter",mConfirm:"Supprimer tous les jumelages Matter ? Il faudra ajouter à nouveau l'accessoire dans chaque app. Le Wi-Fi, le programme et les réglages sont conservés.",
  dry:"Déshumidification",dryD:"Ajoute une prise dans les apps. Redémarre l'Atom. Dans Maison, elle n'apparaît que si vous l'activez avant le jumelage, et son nom se change là-bas.",err:"Échec, réessayez",
  desc:{swing:"Oscillation continue des volets",louver:"Déplace les volets d'un cran, comme la touche de la télécommande filaire"}}
}[LANG];
const $=id=>document.getElementById(id);
document.querySelectorAll('[data-t]').forEach(e=>e.textContent=TX[e.dataset.t]);
$('back').ariaLabel={it:'Indietro',en:'Back',es:'Atrás',de:'Zurück',fr:'Retour'}[LANG];
$('lst').href='http://'+location.hostname+'/status';
function say(t){$('msg').textContent=t;setTimeout(()=>{if($('msg').textContent==t)$('msg').textContent=''},3000)}
async function post(u,p){const r=await fetch(u,{method:'POST',body:new URLSearchParams(p)});
 if(r.status==401){location='/login?r=/settings';return{}}return r.json()}
const ZONES=[['Lisbon, London, Dublin','WET0WEST,M3.5.0/1,M10.5.0'],['Rome, Paris, Berlin, Madrid','CET-1CEST,M3.5.0,M10.5.0/3'],
 ['Athens, Helsinki, Kyiv','EET-2EEST,M3.5.0/3,M10.5.0/4'],['Istanbul, Riyadh','<+03>-3'],['Dubai','<+04>-4'],['India','IST-5:30'],
 ['Bangkok, Jakarta','<+07>-7'],['Singapore, Hong Kong, Perth','<+08>-8'],['Tokyo, Seoul','JST-9'],['Brisbane','AEST-10'],
 ['Adelaide','ACST-9:30ACDT,M10.1.0,M4.1.0/3'],['Sydney, Melbourne','AEST-10AEDT,M10.1.0,M4.1.0/3'],['Auckland','NZST-12NZDT,M9.5.0,M4.1.0/3'],
 ['South Africa','SAST-2'],['São Paulo, Buenos Aires','<-03>3'],['New York, Toronto','EST5EDT,M3.2.0,M11.1.0'],['Chicago','CST6CDT,M3.2.0,M11.1.0'],
 ['Denver','MST7MDT,M3.2.0,M11.1.0'],['Phoenix','MST7'],['Los Angeles','PST8PDT,M3.2.0,M11.1.0'],['Honolulu','HST10'],['UTC','UTC0']];
ZONES.forEach(z=>$('tz').add(new Option(z[0],z[1])));
[['it','Italiano'],['en','English'],['es','Español'],['de','Deutsch'],['fr','Français']].forEach(l=>$('lang').add(new Option(l[1],l[0])));
$('lang').value=LANG;
$('lang').onchange=()=>{location='/lang?l='+$('lang').value+'&r=/settings'};
$('tz').onchange=async()=>{await post('/api/settings',{tz:$('tz').value});say(TX.saved);load()};
let st=null;
function render(){
 if(![...$('tz').options].some(o=>o.value==st.tz))$('tz').add(new Option(TX.tzOther+' ('+st.tz+')',st.tz));
 $('tz').value=st.tz;
 const ck=st.clock;$('tzNow').textContent=ck.ok?TX.tzNow+String(Math.floor(ck.min/60)).padStart(2,'0')+':'+String(ck.min%60).padStart(2,'0'):TX.tzNone;
 $('defpass').classList.toggle('hide',!st.defpass);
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
 if(p.kind=='matter'){loadMatter(p);return}
 $('kind').textContent='HomeKit';$('hkCode').classList.remove('hide');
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
let pm=null;
function loadMatter(p){
 const on=p.state=='on';pm=p;
 $('kind').textContent='Matter';$('lst').href='/status';$('unpair').textContent=TX.mUnpair;$('mBox').classList.remove('hide');
 $('hdot').className='dot '+(p.paired?'ok':'no');
 $('hstat').textContent=on?(p.paired?TX.mPaired:TX.notPaired):{wait:TX.mWait,fail:TX.mFail,safe:TX.mSafe}[p.state];
 $('hsub').textContent=p.systems.join(' · ');
 const open=on&&p.window>0;
 $('pairBox').classList.toggle('hide',!open);$('qr').classList.toggle('hide',!open);
 if(open&&$('qr').dataset.p!=p.payload){$('qr').dataset.p=p.payload;$('qr').src='/api/qr.svg?'+Date.now()}
 $('code').textContent=p.code.slice(0,4)+'-'+p.code.slice(4,7)+'-'+p.code.slice(7);
 $('pairNote').textContent=TX.mScan+' '+TX.mOpenNow+Math.ceil(p.window/60)+TX.min+'.';
 $('mOpen').classList.toggle('hide',p.state=='wait'||(on&&!p.paired));
 $('mOpen').textContent=!on?TX.mRetry:open?TX.mClose:TX.mOpen;
 $('mCode').classList.toggle('hide',!open);
 $('unpair').classList.toggle('hide',!on||!p.paired);
 if(document.activeElement!=$('mType'))$('mType').value=p.type;
 $('mTypeD').textContent=TX.mTypeD[p.type];
 [...$('mType').options].forEach((o,i)=>o.textContent=TX.mTypes[i]);
 $('mDry').classList.toggle('on',p.dry);$('mEco').classList.toggle('on',p.eco);
}
async function mPost(a,restart){
 const r=await fetch('/api/pairing',{method:'POST',body:new URLSearchParams(a)});
 if(!r.ok){say(TX.err);return}
 if(restart){$('msg').textContent=TX.restarting;setTimeout(()=>location.reload(),15000)}else{say(TX.saved);loadPair()}}
$('mOpen').onclick=()=>pm.state!='on'?mPost({retry:1},1):mPost({open:pm.window>0?0:1});
$('mCode').onclick=()=>mPost({newcode:1});
$('mType').onchange=()=>{const t=$('mType').value;$('mType').blur();
 if(pm.paired&&!confirm(TX.mTypeC)){$('mType').value=pm.type;return}
 mPost({type:t},1)};
$('mDry').onclick=()=>mPost({dry:pm.dry?0:1},1);
$('mEco').onclick=()=>mPost({eco:pm.eco?0:1},1);
$('unpair').onclick=async()=>{
 if(pm){if(confirm(TX.mConfirm))mPost({unpair:1},1);return}
 if(!confirm(TX.confirmUnpair))return;
 await post('/api/pairing',{unpair:1});say(TX.unpaired);setTimeout(loadPair,1000)};
$('pf').onsubmit=async e=>{e.preventDefault();
 const m=(t,ok)=>{$('pmsg').textContent=t;$('pmsg').className='note '+(ok?'ok':'err')},n=$('p1').value;
 if(!/^[ -~]{8,63}$/.test(n)){m(TX.passBad);return}
 if(n!=$('p2').value){m(TX.passDiff);return}
 m('');$('pgo').disabled=true;
 try{const r=await fetch('/api/password',{method:'POST',body:new URLSearchParams({cur:$('pc').value,new:n})});
  if(r.status==401){location='/login?r=/settings';return}
  if(r.ok){$('pf').reset();m(TX.passOk,1);load()}else m(r.status==403?TX.passWrong:r.status==400?TX.passBad:TX.passErr)}
 catch(x){m(TX.passErr)}
 $('pgo').disabled=false};
load();loadPair();setInterval(()=>{if(!document.hidden)loadPair()},10000);
</script></body></html>)HTML";

// ------------------------------------------------------------------
// WiFi page: opened by itself on the phone that joins the hotspot, and linked
// from Settings. It must also work in the captive portal window of iPhone and
// Android, where confirm() and external resources are not available.
// ------------------------------------------------------------------
static const char WIFI_PAGE[] = WEB_HEAD WEB_CSS R"HTML(
.hstat{display:flex;align-items:center;gap:8px;font-size:16px}
.dot{width:10px;height:10px;border-radius:50%;background:var(--tx2);flex:none}.dot.ok{background:var(--ac)}.dot.no{background:var(--org)}
.note{font-size:13px;color:var(--tx2);margin-top:8px}
.net{display:flex;justify-content:space-between;align-items:center;gap:12px;width:100%;min-height:46px;padding:8px 0;border:0;border-top:1px solid var(--line);background:none;text-align:left;font-size:16px}
.net:first-child{border-top:0}
.net span:first-child{overflow-wrap:anywhere;min-width:0}
.net small{color:var(--tx2);white-space:nowrap}
.net button{border:0;border-radius:14px;padding:9px 12px;font-size:15px;background:var(--fill);color:var(--red);flex:none}
label{display:block;font-size:14px;color:var(--tx2);margin:12px 0 4px}
input{width:100%;padding:12px;border-radius:14px;border:1px solid var(--line);font-size:16px;background:transparent}
.act{width:100%;border:0;border-radius:14px;min-height:46px;padding:10px;font-size:15px;background:var(--fill);color:var(--ac);margin-top:8px}
.go{width:100%;min-height:46px;border:0;border-radius:14px;background:var(--ac);color:var(--on);font-size:16px;font-weight:600;margin-top:14px}
#msg{font-size:14px;margin-top:10px}#msg:empty{display:none}
button:disabled{opacity:.5}
</style></head><body>
<header class="head"><a class="hb" id="back" href="/settings">)HTML" WEB_BACK R"HTML(<h1>WiFi</h1></header>
<div class="card">
  <div class="hstat"><span class="dot" id="dot"></span><span id="stat" role="status">…</span></div>
  <div class="note" id="sub"></div>
</div>

<div class="card">
  <p class="lbl" data-t="add"></p>
  <div id="seen"></div>
  <button class="act" id="scan"></button>
  <form id="f">
    <label for="ssid" data-t="name"></label>
    <input id="ssid" maxlength="32" autocomplete="off" autocapitalize="none" autocorrect="off" spellcheck="false" required>
    <label for="pwd" data-t="pwd"></label>
    <input id="pwd" type="password" maxlength="64" autocomplete="off" autocapitalize="none" autocorrect="off" spellcheck="false">
    <button class="act" type="button" id="show"></button>
    <button class="go" id="go"></button>
  </form>
  <div id="msg" class="err" role="alert"></div>
</div>

<div class="card" id="savedBox">
  <p class="lbl" data-t="saved"></p>
  <div id="saved"></div>
  <div class="note" data-t="savedNote"></div>
</div>

<div class="card">
  <p class="lbl">Hotspot</p>
  <div class="note" id="apNote" style="margin-top:0"></div>
</div>

<script>
const LANG='%LANG%';
const TX={
 it:{add:'Aggiungi una rete',name:'Nome della rete',pwd:'Password',show:'Mostra password',hide:'Nascondi password',
  scan:'Cerca di nuovo',scanning:'Ricerca in corso…',none:'Nessuna rete trovata',open:'aperta',
  join:'Collega',save:'Salva',saved:'Reti salvate',remove:'Rimuovi',sure:'Conferma',inuse:'in uso',
  savedNote:'L\'Atom si collega alla rete salvata con il segnale più forte.',
  on:s=>'Collegato a '+s,ing:s=>'Collegamento a '+s+'…',off:'Non collegato',
  ingD:'Può servire mezzo minuto. Se il telefono perde l\'hotspot, ricollegalo: se non lo trovi più, l\'Atom si è collegato alla rete.',
  addr:u=>'L\'hotspot si chiude da solo. Ricollega il telefono alla tua rete e apri '+u,
  error:{password:'Collegamento rifiutato: controlla la password.',absent:'Nessuna rete salvata trovata. L\'Atom continua a cercarle.',other:'Collegamento non riuscito. L\'Atom riproverà da solo.','':'Scegli la tua rete e scrivi la password.'},
  absent1:()=>'Rete non trovata. L\'Atom usa solo WiFi a 2,4 GHz: controlla il nome.',
  bad:'La password deve avere almeno 8 caratteri, oppure essere vuota per una rete aperta.',full:'Hai già 5 reti salvate: rimuovine una.',
  ok:'Rete salvata. La password non è stata controllata, perché l\'Atom è già collegato a un\'altra rete',fail:'Collegamento non riuscito.',nosave:'La rete non è stata salvata.',lost:'Connessione con l\'Atom persa. Se l\'hotspot non compare più, si è collegato alla tua rete.',
  ap:n=>'Dopo l\'accensione, se non trova nessuna rete salvata, l\'Atom apre l\'hotspot '+n+'. ',
  apSame:'La password è la stessa di queste pagine.',apDef:'La password è fujiatom, perché quella di queste pagine ha meno di 8 caratteri o contiene lettere accentate.'},
 en:{add:'Add a network',name:'Network name',pwd:'Password',show:'Show password',hide:'Hide password',
  scan:'Search again',scanning:'Searching…',none:'No networks found',open:'open',
  join:'Connect',save:'Save',saved:'Saved networks',remove:'Remove',sure:'Confirm',inuse:'in use',
  savedNote:'The Atom joins the saved network with the strongest signal.',
  on:s=>'Connected to '+s,ing:s=>'Connecting to '+s+'…',off:'Not connected',
  ingD:'It can take half a minute. If the phone loses the hotspot, join it again: if you cannot find it, the Atom has joined the network.',
  addr:u=>'The hotspot closes by itself. Join your network again with the phone and open '+u,
  error:{password:'Connection refused: check the password.',absent:'No saved network found. The Atom keeps looking for them.',other:'Connection failed. The Atom will try again by itself.','':'Choose your network and type the password.'},
  absent1:()=>'Network not found. The Atom uses 2.4 GHz WiFi only: check the name.',
  bad:'The password must have at least 8 characters, or be empty for an open network.',full:'You already have 5 saved networks: remove one.',
  ok:'Network saved. The password was not checked, because the Atom is already connected to another network',fail:'Connection failed.',nosave:'The network was not saved.',lost:'Connection with the Atom lost. If the hotspot is gone, it has joined your network.',
  ap:n=>'After power on, if it finds no saved network, the Atom opens the hotspot '+n+'. ',
  apSame:'Its password is the same as these pages.',apDef:'Its password is fujiatom, because the one of these pages is shorter than 8 characters or has accented letters.'},
 es:{add:'Añadir una red',name:'Nombre de la red',pwd:'Contraseña',show:'Mostrar contraseña',hide:'Ocultar contraseña',
  scan:'Buscar de nuevo',scanning:'Buscando…',none:'No se han encontrado redes',open:'abierta',
  join:'Conectar',save:'Guardar',saved:'Redes guardadas',remove:'Eliminar',sure:'Confirmar',inuse:'en uso',
  savedNote:'El Atom se conecta a la red guardada con la señal más fuerte.',
  on:s=>'Conectado a '+s,ing:s=>'Conectando a '+s+'…',off:'No conectado',
  ingD:'Puede tardar medio minuto. Si el teléfono pierde el punto de acceso, conéctalo de nuevo: si ya no aparece, el Atom se ha conectado a la red.',
  addr:u=>'El punto de acceso se cierra solo. Vuelve a conectar el teléfono a tu red y abre '+u,
  error:{password:'Conexión rechazada: comprueba la contraseña.',absent:'No se ha encontrado ninguna red guardada. El Atom sigue buscando.',other:'La conexión ha fallado. El Atom lo intentará de nuevo solo.','':'Elige tu red y escribe la contraseña.'},
  absent1:()=>'Red no encontrada. El Atom solo usa WiFi de 2,4 GHz: comprueba el nombre.',
  bad:'La contraseña debe tener al menos 8 caracteres, o estar vacía para una red abierta.',full:'Ya tienes 5 redes guardadas: elimina una.',
  ok:'Red guardada. La contraseña no se ha comprobado, porque el Atom ya está conectado a otra red',fail:'La conexión ha fallado.',nosave:'La red no se ha guardado.',lost:'Conexión con el Atom perdida. Si el punto de acceso ya no aparece, se ha conectado a tu red.',
  ap:n=>'Al encenderse, si no encuentra ninguna red guardada, el Atom abre el punto de acceso '+n+'. ',
  apSame:'La contraseña es la misma de estas páginas.',apDef:'La contraseña es fujiatom, porque la de estas páginas tiene menos de 8 caracteres o contiene letras acentuadas.'},
 de:{add:'Netzwerk hinzufügen',name:'Name des Netzwerks',pwd:'Passwort',show:'Passwort anzeigen',hide:'Passwort verbergen',
  scan:'Erneut suchen',scanning:'Suche läuft…',none:'Keine Netzwerke gefunden',open:'offen',
  join:'Verbinden',save:'Sichern',saved:'Gespeicherte Netzwerke',remove:'Entfernen',sure:'Bestätigen',inuse:'verbunden',
  savedNote:'Der Atom verbindet sich mit dem gespeicherten Netzwerk mit dem stärksten Signal.',
  on:s=>'Verbunden mit '+s,ing:s=>'Verbindung mit '+s+'…',off:'Nicht verbunden',
  ingD:'Das kann eine halbe Minute dauern. Verliert das Telefon den Hotspot, verbinde es neu: Ist er weg, hat sich der Atom mit dem Netzwerk verbunden.',
  addr:u=>'Der Hotspot schließt sich von selbst. Verbinde das Telefon wieder mit deinem Netzwerk und öffne '+u,
  error:{password:'Verbindung abgelehnt: Prüfe das Passwort.',absent:'Kein gespeichertes Netzwerk gefunden. Der Atom sucht weiter.',other:'Verbindung fehlgeschlagen. Der Atom versucht es selbst erneut.','':'Wähle dein Netzwerk und gib das Passwort ein.'},
  absent1:()=>'Netzwerk nicht gefunden. Der Atom nutzt nur WLAN mit 2,4 GHz: Prüfe den Namen.',
  bad:'Das Passwort braucht mindestens 8 Zeichen oder bleibt bei einem offenen Netzwerk leer.',full:'Du hast schon 5 Netzwerke gespeichert: Entferne eines.',
  ok:'Netzwerk gesichert. Das Passwort wurde nicht geprüft, weil der Atom schon mit einem anderen Netzwerk verbunden ist',fail:'Verbindung fehlgeschlagen.',nosave:'Das Netzwerk wurde nicht gesichert.',lost:'Verbindung zum Atom verloren. Ist der Hotspot weg, hat er sich mit deinem Netzwerk verbunden.',
  ap:n=>'Findet der Atom nach dem Einschalten kein gespeichertes Netzwerk, öffnet er den Hotspot '+n+'. ',
  apSame:'Das Passwort ist dasselbe wie für diese Seiten.',apDef:'Das Passwort ist fujiatom, weil das dieser Seiten weniger als 8 Zeichen oder Umlaute oder Akzente enthält.'},
 fr:{add:"Ajouter un réseau",name:"Nom du réseau",pwd:"Mot de passe",show:"Afficher le mot de passe",hide:"Masquer le mot de passe",
  scan:"Chercher à nouveau",scanning:"Recherche…",none:"Aucun réseau trouvé",open:"ouvert",
  join:"Connecter",save:"Enregistrer",saved:"Réseaux enregistrés",remove:"Supprimer",sure:"Confirmer",inuse:"utilisé",
  savedNote:"L'Atom se connecte au réseau enregistré dont le signal est le plus fort.",
  on:s=>"Connecté à "+s,ing:s=>"Connexion à "+s+"…",off:"Non connecté",
  ingD:"Cela peut prendre une demi-minute. Si le téléphone perd le point d'accès, reconnectez-le : s'il n'apparaît plus, l'Atom s'est connecté au réseau.",
  addr:u=>"Le point d'accès se ferme tout seul. Reconnectez le téléphone à votre réseau et ouvrez "+u,
  error:{password:"Connexion refusée : vérifiez le mot de passe.",absent:"Aucun réseau enregistré trouvé. L'Atom continue à chercher.",other:"Échec de la connexion. L'Atom réessaiera tout seul.","":"Choisissez votre réseau et saisissez le mot de passe."},
  absent1:()=>"Réseau introuvable. L'Atom utilise seulement le Wi-Fi 2,4 GHz : vérifiez le nom.",
  bad:"Le mot de passe doit avoir au moins 8 caractères, ou être vide pour un réseau ouvert.",full:"Vous avez déjà 5 réseaux enregistrés : supprimez-en un.",
  ok:"Réseau enregistré. Le mot de passe n'a pas été vérifié, car l'Atom est déjà connecté à un autre réseau",fail:"Échec de la connexion.",nosave:"Le réseau n'a pas été enregistré.",lost:"Connexion avec l'Atom perdue. Si le point d'accès n'apparaît plus, il s'est connecté à votre réseau.",
  ap:n=>"Après la mise sous tension, s'il ne trouve aucun réseau enregistré, l'Atom ouvre le point d'accès "+n+". ",
  apSame:"Le mot de passe est le même que pour ces pages.",apDef:"Le mot de passe est fujiatom, car celui de ces pages a moins de 8 caractères ou contient des lettres accentuées."}
}[LANG];
const $=id=>document.getElementById(id),el=(t,c,x)=>{const e=document.createElement(t);if(c)e.className=c;if(x!=null)e.textContent=x;return e};
document.querySelectorAll('[data-t]').forEach(e=>e.textContent=TX[e.dataset.t]);
$('back').ariaLabel={it:'Indietro',en:'Back',es:'Atrás',de:'Zurück',fr:'Retour'}[LANG];
$('show').textContent=TX.show;
$('show').onclick=()=>{const h=$('pwd').type=='password';$('pwd').type=h?'text':'password';$('show').textContent=h?TX.hide:TX.show};
let st=null,misses=0,drawn='',told='';
function msg(t,ok){$('msg').textContent=t;$('msg').className=ok?'ok':'err'}
async function api(p){
 const r=p&&p!='use'?await fetch('/api/wifi',{method:'POST',body:new URLSearchParams(p)}):await fetch('/api/wifi'+(p?'?use=1':''),{cache:'no-store'});
 if(r.status==401){location='/login?r=/wifi';throw 0}
 return r}
function render(){
 const up=st.state=='connected',ing=st.state=='connecting';
 $('dot').className='dot '+(up?'ok':'no');
 $('stat').textContent=up?TX.on(st.ssid):ing?TX.ing(st.ssid):TX.off;
 $('sub').textContent=up?(st.hotspot?TX.addr('http://'+st.ip+':'+st.port+'/'):st.ip):ing?(st.hotspot?TX.ingD:''):
  st.rejected?'':TX.error[st.error];
 // the network just tried was refused: tell it next to the password
 if(st.rejected&&!up&&!ing){const f=st.rejected+': '+(st.error=='absent'?TX.absent1():st.error=='password'?TX.error.password:TX.fail)+' '+TX.nosave;
  if(told!=f){told=f;msg(f);if(!$('ssid').value)$('ssid').value=st.rejected}}
 $('go').textContent=up?TX.save:TX.join;$('go').disabled=ing;
 $('scan').textContent=st.scanning?TX.scanning:TX.scan;$('scan').disabled=st.scanning||ing;
 $('apNote').textContent=TX.ap(st.ap)+(st.apDefault?TX.apDef:TX.apSame);
 // lists are redrawn only when they change, not to lose a tap
 const key=JSON.stringify([st.seen,st.saved,up&&st.ssid,st.scanning]);
 if(key==drawn)return;
 drawn=key;
 const box=$('seen');box.innerHTML='';
 st.seen.sort((a,b)=>b.rssi-a.rssi).forEach(n=>{
  const b=el('button','net');b.type='button';b.append(el('span','',n.ssid),el('small','',(n.lock?'':TX.open+' · ')+n.rssi+' dBm'));
  b.onclick=()=>{$('ssid').value=n.ssid;$('pwd').value='';msg('');(n.lock?$('pwd'):$('go')).focus()};
  box.append(b)});
 if(!st.seen.length&&!st.scanning)box.append(el('div','note',TX.none));
 $('savedBox').classList.toggle('hide',!st.saved.length);
 const sv=$('saved');sv.innerHTML='';
 st.saved.forEach(s=>{
  const d=el('div','net');d.append(el('span','',s));
  if(up&&s==st.ssid)d.append(el('small','',TX.inuse));
  else{const b=el('button','',TX.remove);b.type='button';
   b.onclick=async()=>{if(b.textContent!=TX.sure){b.textContent=TX.sure;setTimeout(()=>b.textContent=TX.remove,4000);return}
    b.disabled=true;await api({remove:s});load()};
   d.append(b)}
  sv.append(d)});
}
async function load(first){
 try{const r=await api(first?'use':'');st=await r.json();misses=0;if($('msg').textContent==TX.lost)msg('');render()}
 catch(e){if(++misses==4)msg(TX.lost)}
}
$('scan').onclick=async()=>{await api({scan:1});load()};
$('f').onsubmit=async e=>{e.preventDefault();
 const s=$('ssid').value,p=$('pwd').value;
 if(p&&p.length<8){msg(TX.bad);return}
 msg('');$('go').disabled=true;
 try{const r=await api({ssid:s,pwd:p});
  if(!r.ok){msg((await r.text())=='E_FULL'?TX.full:TX.bad);$('go').disabled=false;return}
  told='';$('pwd').value='';
  if(st&&st.state=='connected')msg(TX.ok,1);
  load()}
 catch(e){$('go').disabled=false}};
load(1);setInterval(()=>{if(!document.hidden)load()},2500);
</script></body></html>)HTML";
