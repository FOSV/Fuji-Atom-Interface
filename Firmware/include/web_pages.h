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
*{box-sizing:border-box;touch-action:manipulation}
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
.inf{display:flex;gap:10px;margin-top:12px;padding:11px 13px;border-radius:15px;background:var(--fill);font-size:14px;line-height:1.35}
.inf b{display:block}#ecN{display:block;margin-top:4px;color:var(--tx2)}#ecN.hide{display:none}.inf .ic{width:22px;height:22px;color:var(--ac)}.inf.w .ic{color:var(--org)}
/* notices below the dial, in a space that is always there: they never move or resize it */
.dw{position:relative;padding-bottom:12px}#status,#warn{position:absolute;left:50%;transform:translateX(-50%)}
#status{bottom:2px;width:100%;text-align:center;font-size:14px;font-weight:600}
#warn{bottom:-8px;display:flex;gap:8px;padding:8px;border:0;background:none}
/* warning lights: always there, lit only with their notice */
#warn .ic{width:22px;height:22px;color:var(--tx2);opacity:.35}#warn .l{color:var(--org);opacity:1}#warn .l:first-child,#ntE .ic{color:var(--red)}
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
/* fan in Auto: A between two arrows, as on the wired remote, in place of the bars */
.bars{position:relative}.bars svg{display:none}.bars.auto i{visibility:hidden}.bars.auto svg{display:block;position:absolute;left:-2px;top:-3px;width:28px;height:28px;overflow:visible;color:var(--ac)}
@media(max-width:359px){.tile .bars{display:none}.tile b{font-size:15px}.tile{padding:12px 10px}.dial{grid-template-columns:52px minmax(0,1fr) 52px}.step{width:52px;height:52px;border-radius:17px}}
.dis{opacity:.45;pointer-events:none}
#bell{border:0;padding:0;position:relative}#bellN{position:absolute;top:-4px;right:-4px;min-width:20px;padding:0 5px;border-radius:10px;background:var(--ac);color:var(--on);font-size:12px;line-height:20px}#bellN.u{background:var(--red)}
#ntL{margin-bottom:16px}#ntL p{margin:0 0 10px}#ntL .btn2{background:var(--card)}#ntL .pri{background:var(--ac)}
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
#day{display:block;padding:0 0 12px;color:var(--tx)}#day .tile{background:none;box-shadow:none;padding-bottom:4px}#day .go{color:var(--tx2)}#day:active{filter:brightness(.95)}#day.min{padding:0}#day.min .tile{padding-bottom:12px}.min small,.min #dayC{display:none}
#dayC{display:block;width:calc(100% - 28px);height:142px;margin:4px 14px 0}#dayC text{fill:var(--tx2);font-size:12px}#dayC .g{stroke:var(--line)}
#dayC .v{fill:none;stroke:var(--ac);stroke-width:2.5;stroke-linejoin:round;stroke-linecap:round}
:root{--c0:#f2a600;--c1:#257de0;--c2:#f47230;--c3:#00b894;--c4:#6a4ce2}
@media(prefers-color-scheme:dark){:root{--c0:#d28e05;--c1:#338ced;--c2:#e76624;--c3:#00a888;--c4:#9887ef}}
</style></head><body data-m="auto">)HTML" WEB_SYMBOLS R"HTML(
<header class="head"><h1>%NAME%</h1><button class="hb" id="bell"><svg class="ic" viewBox="0 0 24 24"><path d="M6 16.5V11a6 6 0 0 1 12 0v5.5l1.5 1.5h-15zM10 21h4"/></svg><b id="bellN" class="hide"></b></button><a class="hb" id="gear" href="/settings"><svg class="ic"><use href="#i-gear"/></svg></a></header>

<main class="card">
  <div class="top">
    <span class="badge"><svg class="ic"><use id="mIc" href="#i-auto"/></svg></span>
    <div class="ttl"><h1 id="state">…</h1><div class="sub" id="room">&nbsp;</div></div>
    <button class="rb" id="bTimer" disabled><svg class="ic"><use href="#i-timer"/></svg></button>
    <button class="rb dis" id="pwr" disabled><svg class="ic"><use href="#i-power"/></svg></button>
  </div>
  <div class="dw">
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
  <div id="status" role="status"></div>
  <button id="warn" class="hide"></button>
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

<a class="card min" id="day" href="/history">
  <span class="tile"><svg class="ic" viewBox="0 0 24 24"><path d="M4 4v16h16M7.5 15l3.5-4.5 3 2.5 5-6.5"/></svg><span class="w"><small data-t="today1"></small><b id="dayV" data-t="hist"></b></span><svg class="ic go" viewBox="0 0 24 24"><path d="M9.5 5.5 16 12l-6.5 6.5"/></svg></span>
  <svg id="dayC" aria-hidden="true"></svg>
</a>

<dialog id="dPick"><h2 id="pickT"></h2><div id="pickL"></div></dialog>

<dialog id="dNt">
  <h2 data-t="nt"></h2>
  <div id="ntL">
  <div class="inf hide" id="ntE"><svg class="ic" viewBox="0 0 24 24"><path d="M12 4 21 19.5H3zM12 10v4.5M12 17v.1"/></svg><span><b></b><span id="ecT"></span><small id="ecN" data-t="ecOld"></small></span></div>
  <div class="inf w hide" id="stby"><svg class="ic" viewBox="0 0 24 24"><circle cx="12" cy="12" r="8.5"/><path d="M10 9v6M14 9v6"/></svg><span><b data-t="stbyT"></b><span data-t="stbyD"></span></span></div>
  <div class="inf w hide" id="filt"><svg class="ic" viewBox="0 0 24 24"><rect x="4" y="4" width="16" height="16" rx="2.5"/><path d="M4 9.3h16M4 14.7h16M9.3 4v16M14.7 4v16"/></svg><span><b data-t="filtT"></b><span data-t="filtD"></span></span></div>
  <div class="inf hide" id="cNew"><svg class="ic"><use href="#i-plus"/></svg><div class="full"><p id="newTxt"></p><div class="btns"><button class="btn2 pri" id="newYes"></button><button class="btn2" id="newNo"></button></div></div></div>
  <div class="sub" id="ntNo" data-t="ntNo"></div>
  </div>
  <button class="btn2 full" id="nClose" data-t="close"></button>
</dialog>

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
 it:{ecNo:"Codice non presente nella tabella del manuale.",ecOld:"Sulle unità più vecchie questo codice può avere un altro significato.",nt:"Notifiche",ntNo:"Nessuna notifica",stbyT:"Pausa tecnica in corso",stbyD:"Di solito è lo sbrinamento. L'unità riprende da sola.",filtT:"Filtro da pulire",filtD:"Dopo la pulizia azzera l'avviso dal comando a filo.",today1:"Andamento di oggi",hist:"Storico",onFor:"Acceso per",off:'Spento',setto:'Impostata',mode:'Modalità',fan:'Ventola',eco:'Economy',yesS:'Attivo',noS:'Non attivo',
  settings:'Impostazioni',louvers:'Alette',swing:'Oscillazione alette',step:'Sposta di un passo',week:'Programma',
  weekOff:'Non attivo',weekNone:'Nessun orario',weekClock:'In attesa dell\'ora',today:'oggi',tomorrow:'domani',
  wOn:'Accende',wOff:'Spegne',
  timer:'Timer',tOff:'Spegni tra',tOn:'Accendi tra',start:'Avvia',cancel:'Annulla',close:'Chiudi',
  offAt:'Si spegne alle ',onAt:'Si accende alle ',less:'Meno',more:'Più',power:'Accendi o spegni',
  timerNote:'Il timer vale una sola volta. All\'accensione l\'unità riparte con modalità e temperatura dell\'ultimo uso.',
  newf:'Rilevata una nuova funzione: ',newq:'. Vuoi abilitarla?',yes:'Abilita',no:'Non ora',restarting:'Riavvio in corso…',
  room:'Ambiente',nobus:'Unità non collegata al bus',neterr:'Connessione persa',
  err:'Errore unità',wd:['lun','mar','mer','gio','ven','sab','dom'],
  modes:{auto:'Auto',cool:'Freddo',heat:'Caldo',dry:'Deumidifica',fan:'Solo ventola'},
  fans:{auto:'Auto',quiet:'Silenziosa',low:'Bassa',med:'Media',high:'Alta'}},
 en:{ecNo:"This code is not in the table of the manual.",ecOld:"On older units this code can have another meaning.",nt:"Notifications",ntNo:"No notifications",stbyT:"Technical pause",stbyD:"Usually it is defrosting. The unit resumes by itself.",filtT:"Filter to be cleaned",filtD:"After cleaning, reset the notice from the wired remote.",today1:"Today",hist:"History",onFor:"On for",off:'Off',setto:'Set to',mode:'Mode',fan:'Fan',eco:'Economy',yesS:'On',noS:'Off',
  settings:'Settings',louvers:'Louvers',swing:'Louver swing',step:'Move one step',week:'Schedule',
  weekOff:'Off',weekNone:'No events',weekClock:'Waiting for the time',today:'today',tomorrow:'tomorrow',
  wOn:'On',wOff:'Off',
  timer:'Timer',tOff:'Turn off in',tOn:'Turn on in',start:'Start',cancel:'Cancel',close:'Close',
  offAt:'Turns off at ',onAt:'Turns on at ',less:'Less',more:'More',power:'Turn on or off',
  timerNote:'The timer runs once. When it turns on, the unit starts with the mode and temperature used last.',
  newf:'New feature detected: ',newq:'. Enable it?',yes:'Enable',no:'Not now',restarting:'Restarting…',
  room:'Inside',nobus:'Unit not connected to the bus',neterr:'Connection lost',
  err:'Unit error',wd:['Mon','Tue','Wed','Thu','Fri','Sat','Sun'],
  modes:{auto:'Auto',cool:'Cool',heat:'Heat',dry:'Dry',fan:'Fan only'},
  fans:{auto:'Auto',quiet:'Quiet',low:'Low',med:'Medium',high:'High'}},
 es:{ecNo:"Este código no está en la tabla del manual.",ecOld:"En unidades más antiguas este código puede tener otro significado.",nt:"Notificaciones",ntNo:"Sin notificaciones",stbyT:"Pausa técnica en curso",stbyD:"Suele ser el desescarche. La unidad continúa sola.",filtT:"Filtro por limpiar",filtD:"Después de limpiarlo, borra el aviso desde el mando con cable.",today1:"Evolución de hoy",hist:"Historial",onFor:"Encendido",off:'Apagado',setto:'Ajustada',mode:'Modo',fan:'Ventilador',eco:'Economy',yesS:'Activo',noS:'No activo',
  settings:'Ajustes',louvers:'Lamas',swing:'Oscilación de lamas',step:'Mover un paso',week:'Programa',
  weekOff:'No activo',weekNone:'Sin horarios',weekClock:'Esperando la hora',today:'hoy',tomorrow:'mañana',
  wOn:'Enciende',wOff:'Apaga',
  timer:'Temporizador',tOff:'Apagar en',tOn:'Encender en',start:'Iniciar',cancel:'Cancelar',close:'Cerrar',
  offAt:'Se apaga a las ',onAt:'Se enciende a las ',less:'Menos',more:'Más',power:'Encender o apagar',
  timerNote:'El temporizador funciona una sola vez. Al encenderse, la unidad usa el modo y la temperatura del último uso.',
  newf:'Nueva función detectada: ',newq:'. ¿Quieres activarla?',yes:'Activar',no:'Ahora no',restarting:'Reiniciando…',
  room:'Interior',nobus:'Unidad no conectada al bus',neterr:'Conexión perdida',
  err:'Error de la unidad',wd:['lun','mar','mié','jue','vie','sáb','dom'],
  modes:{auto:'Auto',cool:'Frío',heat:'Calor',dry:'Deshumidificar',fan:'Solo ventilador'},
  fans:{auto:'Auto',quiet:'Silencioso',low:'Baja',med:'Media',high:'Alta'}},
 de:{ecNo:"Dieser Code steht nicht in der Tabelle der Anleitung.",ecOld:"Bei älteren Geräten kann dieser Code eine andere Bedeutung haben.",nt:"Mitteilungen",ntNo:"Keine Mitteilungen",stbyT:"Technische Pause",stbyD:"Meist ist es die Abtauung. Das Gerät läuft von selbst weiter.",filtT:"Filter reinigen",filtD:"Danach die Meldung an der Kabelfernbedienung zurücksetzen.",today1:"Verlauf heute",hist:"Verlauf",onFor:"Eingeschaltet:",off:'Aus',setto:'Eingestellt',mode:'Modus',fan:'Lüfter',eco:'Economy',yesS:'Ein',noS:'Aus',
  settings:'Einstellungen',louvers:'Lamellen',swing:'Lamellen schwenken',step:'Einen Schritt bewegen',week:'Zeitplan',
  weekOff:'Aus',weekNone:'Keine Zeiten',weekClock:'Wartet auf die Uhrzeit',today:'heute',tomorrow:'morgen',
  wOn:'Ein',wOff:'Aus',
  timer:'Timer',tOff:'Ausschalten in',tOn:'Einschalten in',start:'Start',cancel:'Abbrechen',close:'Schließen',
  offAt:'Schaltet aus um ',onAt:'Schaltet ein um ',less:'Weniger',more:'Mehr',power:'Ein- oder ausschalten',
  timerNote:'Der Timer läuft einmal. Beim Einschalten startet das Gerät mit dem zuletzt verwendeten Modus und der letzten Temperatur.',
  newf:'Neue Funktion erkannt: ',newq:'. Aktivieren?',yes:'Aktivieren',no:'Nicht jetzt',restarting:'Neustart läuft…',
  room:'Innen',nobus:'Gerät nicht mit dem Bus verbunden',neterr:'Verbindung verloren',
  err:'Gerätefehler',wd:['Mo','Di','Mi','Do','Fr','Sa','So'],
  modes:{auto:'Auto',cool:'Kühlen',heat:'Heizen',dry:'Entfeuchten',fan:'Nur Lüfter'},
  fans:{auto:'Auto',quiet:'Leise',low:'Niedrig',med:'Mittel',high:'Hoch'}},
 fr:{ecNo:"Ce code n'est pas dans le tableau du manuel.",ecOld:"Sur les unités plus anciennes, ce code peut avoir une autre signification.",nt:"Notifications",ntNo:"Aucune notification",stbyT:"Pause technique en cours",stbyD:"En général, c'est le dégivrage. L'unité reprend toute seule.",filtT:"Filtre à nettoyer",filtD:"Après le nettoyage, effacez l'alerte depuis la télécommande filaire.",today1:"Évolution du jour",hist:"Historique",onFor:"Allumé pendant",off:"Éteint",setto:"Réglée à",mode:"Mode",fan:"Ventilateur",eco:"Economy",yesS:"Actif",noS:"Inactif",
  settings:"Réglages",louvers:"Volets",swing:"Oscillation des volets",step:"Déplacer d'un cran",week:"Programme",
  weekOff:"Inactif",weekNone:"Aucun horaire",weekClock:"En attente de l'heure",today:"aujourd'hui",tomorrow:"demain",
  wOn:"Allume",wOff:"Éteint",
  timer:"Minuterie",tOff:"Éteindre dans",tOn:"Allumer dans",start:"Démarrer",cancel:"Annuler",close:"Fermer",
  offAt:"S'éteint à ",onAt:"S'allume à ",less:"Moins",more:"Plus",power:"Allumer ou éteindre",
  timerNote:"La minuterie ne sert qu'une fois. À l'allumage, l'unité reprend le mode et la température de la dernière utilisation.",
  newf:"Nouvelle fonction détectée : ",newq:". L'activer ?",yes:"Activer",no:"Pas maintenant",restarting:"Redémarrage…",
  room:"Intérieur",nobus:"Unité non connectée au bus",neterr:"Connexion perdue",
  err:"Erreur de l'unité",wd:["lun","mar","mer","jeu","ven","sam","dim"],
  modes:{auto:"Auto",cool:"Froid",heat:"Chaud",dry:"Déshumidifier",fan:"Ventilation"},
  fans:{auto:"Auto",quiet:"Silencieux",low:"Faible",med:"Moyen",high:"Fort"}}
}[LANG];
// error codes of the wired remote, from the installation manual of the G series (ARYG30LMLE). On older units 11-38 mean something else
const EC="11 12 15 21 22 23 24 27 31 32 35 41 42 51 53 57 5U 62 63 64 65 6A 71 72 73 74 75 76 77 82 83 84 86 94 95 97 98 99 9A A1 A3 A4 A5 J2".split(' '),ED={
 it:"Errore di comunicazione tra unità interna ed esterna|Errore di comunicazione del comando a filo|Ciclo di prova non completato|Errore di impostazione del numero (indirizzo) dell'unità o dell'indirizzo del circuito refrigerante|Errore di capacità dell'unità interna|Combinazione errata tra unità interna ed esterna|Errore nel numero (indirizzo) delle unità collegate|Errore di impostazione unità principale o secondaria|Interruzione dell'alimentazione elettrica|Errore nei dati del modello sulla scheda dell'unità interna|Errore dell'interruttore Manual/Auto dell'unità interna|Errore del sensore della temperatura ambiente|Errore del sensore di temperatura dello scambiatore interno (parte centrale)|Errore del motore della ventola interna|Errore della pompa di scarico condensa|Errore della serranda dell'aria|Errore generico dell'unità interna|Errore della scheda principale dell'unità esterna (dati del modello o comunicazione)|Errore dell'inverter|Errore del filtro attivo o del circuito PFC (alimentazione dell'unità esterna)|Intervento della protezione del modulo di potenza (IPM) dell'unità esterna|Errore di comunicazione della scheda display dell'unità esterna|Errore del sensore di temperatura di mandata del compressore|Errore del sensore di temperatura del compressore|Errore del sensore di temperatura del liquido nello scambiatore esterno|Errore del sensore della temperatura esterna|Errore del sensore di temperatura del gas di aspirazione|Errore del sensore di temperatura della valvola a 2 o 3 vie|Errore del sensore di temperatura del dissipatore|Errore del sensore di temperatura del gas nello scambiatore di sottoraffreddamento (ingresso o uscita)|Errore del sensore di temperatura del tubo del liquido|Errore del sensore di corrente|Errore di un sensore di pressione o del pressostato di alta pressione|Intervento di una protezione dell'unità esterna|Errore nel rilevare la posizione del rotore del compressore (arresto permanente)|Errore del motore 1 della ventola esterna|Errore del motore 2 della ventola esterna|Errore della valvola a 4 vie|Errore della bobina della valvola di espansione|Errore: temperatura di mandata del compressore|Errore: temperatura del compressore|Errore di alta pressione|Errore di bassa pressione|Errore delle scatole di derivazione (impianti multisplit)",
 en:"Communication error between indoor and outdoor unit|Wired remote communication error|Check run not completed|Unit number (address) or refrigerant circuit address setting error|Indoor unit capacity error|Wrong combination of indoor and outdoor unit|Error in the number (address) of the connected units|Primary or secondary unit setting error|Power supply interruption|Model information error on the indoor unit board|Indoor unit manual/auto switch error|Room temperature sensor error|Indoor heat exchanger temperature sensor (middle) error|Indoor fan motor error|Drain pump error|Air damper error|Indoor unit error (general)|Outdoor unit main board error (model information or communication)|Inverter error|Active filter or PFC circuit error (outdoor unit power supply)|Outdoor unit power module (IPM) protection tripped|Outdoor unit display board communication error|Discharge temperature sensor error|Compressor temperature sensor error|Outdoor heat exchanger liquid temperature sensor error|Outdoor temperature sensor error|Suction gas temperature sensor error|2-way or 3-way valve temperature sensor error|Heat sink temperature sensor error|Sub-cooling heat exchanger gas temperature sensor error (inlet or outlet)|Liquid pipe temperature sensor error|Current sensor error|Pressure sensor or high pressure switch error|Outdoor unit protection tripped|Compressor rotor position detection error (permanent stop)|Outdoor fan motor 1 error|Outdoor fan motor 2 error|4-way valve error|Expansion valve coil error|Discharge temperature error|Compressor temperature error|High pressure error|Low pressure error|Branch box error (multi-split systems)",
 es:"Error de comunicación entre la unidad interior y la exterior|Error de comunicación del mando con cable|Ciclo de prueba sin completar|Error de ajuste del número (dirección) de la unidad o de la dirección del circuito frigorífico|Error de capacidad de la unidad interior|Combinación incorrecta de unidad interior y exterior|Error en el número (dirección) de las unidades conectadas|Error de ajuste de unidad principal o secundaria|Interrupción de la alimentación eléctrica|Error en los datos del modelo en la placa de la unidad interior|Error del interruptor Manual/Auto de la unidad interior|Error del sensor de temperatura ambiente|Error del sensor de temperatura del intercambiador interior (parte central)|Error del motor del ventilador interior|Error de la bomba de desagüe|Error de la compuerta de aire|Error general de la unidad interior|Error de la placa principal de la unidad exterior (datos del modelo o comunicación)|Error del inverter|Error del filtro activo o del circuito PFC (alimentación de la unidad exterior)|Actuó la protección del módulo de potencia (IPM) de la unidad exterior|Error de comunicación de la placa de la pantalla de la unidad exterior|Error del sensor de temperatura de descarga|Error del sensor de temperatura del compresor|Error del sensor de temperatura del líquido en el intercambiador exterior|Error del sensor de temperatura exterior|Error del sensor de temperatura del gas de aspiración|Error del sensor de temperatura de la válvula de 2 o 3 vías|Error del sensor de temperatura del disipador|Error del sensor de temperatura del gas en el intercambiador de subenfriamiento (entrada o salida)|Error del sensor de temperatura de la tubería de líquido|Error del sensor de corriente|Error de un sensor de presión o del presostato de alta presión|Actuó una protección de la unidad exterior|Error al detectar la posición del rotor del compresor (parada permanente)|Error del motor 1 del ventilador exterior|Error del motor 2 del ventilador exterior|Error de la válvula de 4 vías|Error de la bobina de la válvula de expansión|Error de temperatura de descarga|Error de temperatura del compresor|Error de alta presión|Error de baja presión|Error de las cajas de derivación (sistemas multisplit)",
 de:"Kommunikationsfehler zwischen Innen- und Außengerät|Kommunikationsfehler der Kabelfernbedienung|Prüflauf nicht abgeschlossen|Einstellungsfehler der Gerätenummer (Adresse) oder der Kältekreisadresse|Leistungsfehler des Innengeräts|Falsche Kombination von Innen- und Außengerät|Fehler bei der Nummer (Adresse) der angeschlossenen Geräte|Einstellungsfehler von Haupt- oder Nebengerät|Unterbrechung der Stromversorgung|Fehler der Modelldaten auf der Platine des Innengeräts|Fehler des Schalters Manual/Auto am Innengerät|Fehler des Raumtemperatursensors|Fehler des Temperatursensors am Wärmetauscher innen (Mitte)|Fehler des Lüftermotors innen|Fehler der Kondensatpumpe|Fehler der Luftklappe|Allgemeiner Fehler des Innengeräts|Fehler der Hauptplatine des Außengeräts (Modelldaten oder Kommunikation)|Inverterfehler|Fehler des aktiven Filters oder der PFC-Schaltung (Stromversorgung des Außengeräts)|Schutz des Leistungsmoduls (IPM) im Außengerät ausgelöst|Kommunikationsfehler der Displayplatine im Außengerät|Fehler des Heißgas-Temperatursensors|Fehler des Kompressor-Temperatursensors|Fehler des Flüssigkeits-Temperatursensors am Wärmetauscher außen|Fehler des Außentemperatursensors|Fehler des Sauggas-Temperatursensors|Fehler des Temperatursensors am 2- oder 3-Wege-Ventil|Fehler des Kühlkörper-Temperatursensors|Fehler des Gas-Temperatursensors am Unterkühlungs-Wärmetauscher (Ein- oder Austritt)|Fehler des Temperatursensors an der Flüssigkeitsleitung|Fehler des Stromsensors|Fehler eines Drucksensors oder des Hochdruckschalters|Schutzabschaltung des Außengeräts|Fehler bei der Erkennung der Rotorposition des Kompressors (dauerhafter Stopp)|Fehler des Lüftermotors 1 außen|Fehler des Lüftermotors 2 außen|Fehler des 4-Wege-Ventils|Fehler der Spule des Expansionsventils|Fehler: Heißgastemperatur|Fehler: Kompressortemperatur|Hochdruckfehler|Niederdruckfehler|Fehler der Verteilerboxen (Multisplit-Anlagen)",
 fr:"Erreur de communication entre l'unité intérieure et l'unité extérieure|Erreur de communication de la télécommande filaire|Cycle de contrôle non terminé|Erreur de réglage du numéro (adresse) de l'unité ou de l'adresse du circuit frigorifique|Erreur de capacité de l'unité intérieure|Mauvaise combinaison d'unités intérieure et extérieure|Erreur du numéro (adresse) des unités connectées|Erreur de réglage de l'unité principale ou secondaire|Interruption de l'alimentation électrique|Erreur des données du modèle sur la carte de l'unité intérieure|Erreur de l'interrupteur Manual/Auto de l'unité intérieure|Erreur du capteur de température ambiante|Erreur du capteur de température de l'échangeur intérieur (partie centrale)|Erreur du moteur du ventilateur intérieur|Erreur de la pompe à condensats|Erreur du volet d'air|Erreur générale de l'unité intérieure|Erreur de la carte principale de l'unité extérieure (données du modèle ou communication)|Erreur de l'inverter|Erreur du filtre actif ou du circuit PFC (alimentation de l'unité extérieure)|Déclenchement de la protection du module de puissance (IPM) de l'unité extérieure|Erreur de communication de la carte d'affichage de l'unité extérieure|Erreur du capteur de température de refoulement|Erreur du capteur de température du compresseur|Erreur du capteur de température du liquide dans l'échangeur extérieur|Erreur du capteur de température extérieure|Erreur du capteur de température du gaz d'aspiration|Erreur du capteur de température de la vanne 2 ou 3 voies|Erreur du capteur de température du dissipateur|Erreur du capteur de température du gaz de l'échangeur de sous-refroidissement (entrée ou sortie)|Erreur du capteur de température du tuyau de liquide|Erreur du capteur de courant|Erreur d'un capteur de pression ou du pressostat haute pression|Déclenchement d'une protection de l'unité extérieure|Erreur de détection de la position du rotor du compresseur (arrêt permanent)|Erreur du moteur 1 du ventilateur extérieur|Erreur du moteur 2 du ventilateur extérieur|Erreur de la vanne 4 voies|Erreur de la bobine du détendeur|Erreur de température de refoulement|Erreur de température du compresseur|Erreur de haute pression|Erreur de basse pression|Erreur des boîtiers de dérivation (systèmes multisplit)"}[LANG].split('|');
document.documentElement.lang=LANG;
const $=id=>document.getElementById(id);
document.querySelectorAll('[data-t]').forEach(e=>e.textContent=TX[e.dataset.t]);
$('newYes').textContent=TX.yes;$('newNo').textContent=TX.no;
$('gear').ariaLabel=TX.settings;$('bell').ariaLabel=TX.nt;$('bTimer').ariaLabel=TX.timer;$('pwr').ariaLabel=TX.power;$('tm').ariaLabel=TX.less;$('tp').ariaLabel=TX.more;

const MODES=['auto','cool','heat','dry','fan'],FANS=['auto','quiet','low','med','high'];
const p2=n=>String(n).padStart(2,'0'),hm=m=>p2(Math.floor(m/60))+':'+p2(m%60);
const ico=n=>{const d=document.createElement('div');d.innerHTML='<svg class="ic"><use href="#i-'+n+'"/></svg>';return d.firstChild};
// a tap outside a dialog closes it
document.querySelectorAll('dialog').forEach(d=>d.addEventListener('click',e=>{if(e.target==d)d.close()}));

let st=null,pend={},down=false;
function val(k){const p=pend[k];return(p&&Date.now()<p.t)?p.v:(st?st[k]:null)}
function bars(box,f){box.className='bars'+(f=='auto'?' auto':'');const n=FANS.indexOf(f);if(!box.children[4])box.insertAdjacentHTML('beforeend','<svg class="ic" viewBox="0 0 24 24"><path d="M16.1 3.3a9.6 9.6 0 0 1-3.3 18.3M7.9 20.7a9.6 9.6 0 0 1 3.3-18.3M15.5 23.3l-2.7-1.7 1.8-2.6M8.5.7l2.7 1.7L9.4 5M8.8 15.8 12 7.8l3.2 8M9.9 13.2h4.2"/></svg>');[...box.children].slice(0,4).forEach((b,i)=>b.className=f!='auto'&&i<n?'f':'')}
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
 const u=s.textContent=down?TX.neterr:!st.bound?TX.nobus:'',er=!u&&st.error?TX.err+(st.errcode?' '+st.errcode:''):'';
 s.className='err';
 document.body.dataset.m=mode;
 $('mIc').setAttribute('href','#i-'+mode);$('mIc2').setAttribute('href','#i-'+mode);
 $('state').textContent=on?TX.modes[mode]:TX.off;
 $('room').textContent=TX.room+' '+st.room.toLocaleString(LANG)+'°';
 $('stby').classList.toggle('hide',down||!st.bound||!st.standby);$('filt').classList.toggle('hide',down||!st.bound||!st.filter);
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
 // bell: number of notices, red for a fault (unit error, bus, connection)
 $('ntE').querySelector('b').textContent=u||er;
 const c=er&&st.errcode,ci=EC.indexOf(c);$('ecT').textContent=c?ci<0?TX.ecNo:ED[ci]+'.':'';$('ecN').classList.toggle('hide',ci<0||c>'39');$('ntE').classList.toggle('hide',!(u||er));
 const nn=document.querySelectorAll('#ntL>.inf:not(.hide)').length,B=$('bellN');
 B.textContent=nn;B.className=nn?u||er?'u':'':'hide';$('ntNo').classList.toggle('hide',!!nn);$('bell').ariaLabel=TX.nt+(nn?': '+nn:'');
 // icons of the notices below the dial: a tap opens the list
 const wl=[er,!u&&st.standby&&TX.stbyT,!u&&st.filter&&TX.filtT],W=$('warn');wl.forEach((x,i)=>W.children[i].classList.toggle('l',!!x));
 W.title=W.ariaLabel=wl.filter(x=>x).join(', ')||TX.ntNo;W.classList.toggle('hide',!!u);
}
async function load(){
 const was=st&&st.today;
 try{const r=await fetch('/api/state',{cache:'no-store'});if(r.status==401){location='/login';return}if(!r.ok)throw 0;st=await r.json();down=false}
 catch(e){down=true;$('status').textContent=TX.neterr;$('status').className='err'}
 render();if(st&&st.today!=was)loadDay()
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
['ntE','stby','filt'].forEach(i=>$('warn').append($(i).firstElementChild.cloneNode(true)));
$('bell').onclick=$('warn').onclick=()=>$('dNt').showModal();$('nClose').onclick=()=>$('dNt').close();

$('newYes').onclick=()=>{location='/settings#feat'};
$('newNo').onclick=async()=>{const f=$('cNew').dataset.f;$('cNew').classList.add('hide');await post('/api/feature',{f,dismiss:1});load()};
load();setInterval(()=>{if(!document.hidden)load()},2000);
document.addEventListener('visibilitychange',()=>{if(!document.hidden)load()});
// chart of today: line = temperature, coloured band = unit on, by mode
let dayB=null;
function drawDay(){
 const l=[],c=$('dayC');let on=0;
 if(dayB&&st.today)for(let i=0;i<48;i++){const a=dayB[2*i],b=dayB[2*i+1];if(a<255){l.push({i,a:a/4,m:b>>5,n:b&31});on+=b&31}}
 $('day').classList.toggle('min',!l.length);   // no data, or hidden in Settings
 if(!l.length){$('dayV').textContent=TX.hist;return}
 const v=l.map(p=>p.a),mn=Math.min(...v),mx=Math.max(...v),R=x=>(Math.round(x*2)/2).toLocaleString(LANG),r=x=>R(x)+'°',h=Math.floor(on/60);
 $('dayV').innerHTML=(r(mn)==r(mx)?r(mn):R(mn)+'–'+r(mx))+(on?' · <span style="display:inline-block">'+TX.onFor+' '+(h?h+' h ':'')+(on%60||!h?on%60+' min':'')+'</span>':'');
 const w=c.clientWidth,X=i=>+(28+i/48*(w-30)).toFixed(1);let lo=Math.floor(mn-.3),hi=Math.ceil(mx+.3),s=1;while((hi-lo)/s>3)s++;hi=lo+Math.ceil((hi-lo)/s)*s;
 const Y=t=>+(6+(hi-t)/(hi-lo)*94).toFixed(1);let g='';
 for(let t=lo;t<=hi;t+=s)g+='<path class="g" d="M28 '+Y(t)+'H'+w+'"/><text x="0" y="'+(Y(t)+4)+'">'+t+'°</text>';
 [0,6,12,18,24].forEach(t=>g+='<text x="'+X(t*2)+'" y="140" text-anchor="'+(t==24?'end':'middle')+'">'+t+'</text>');
 g+='<svg x="3" y="107" width="15" height="15" viewBox="0 0 24 24" fill="none" stroke="var(--tx2)" stroke-width="2.4" stroke-linecap="round"><use href="#i-power"/></svg><rect x="28" y="111" width="'+(w-30)+'" height="7" rx="3.5" fill="var(--fill)"/>';
 let q='';l.forEach((p,j)=>{const prev=l[j-1];q+=(prev&&prev.i==p.i-1?'L':(prev?'H'+X(prev.i+1):'')+'M'+X(p.i)+' '+Y(p.a)+'L')+X(p.i+.5)+' '+Y(p.a);
  // a half hour that is only partly on: the band touches the neighbour that is on
  if(p.n){const f=p.n/30,nx=l[j+1],end=f<1&&nx&&nx.n?1-f:0;g+='<rect x="'+X(p.i+end)+'" y="111" width="'+Math.max(2,(w-30)/48*f+.4)+'" height="7" fill="var(--c'+p.m+')"/>'}});
 c.innerHTML=g+'<path class="v" d="'+q+'"/>'}
async function loadDay(){if(st&&st.today)try{const r=await fetch('/api/today',{cache:'no-store'});if(!r.ok)throw 0;dayB=new Uint8Array(await r.arrayBuffer());if(dayB.length<96)dayB=null}catch(e){}drawDay()}
setInterval(()=>{if(!document.hidden)loadDay()},60000);
document.addEventListener('visibilitychange',()=>{if(!document.hidden)loadDay()});addEventListener('resize',drawDay);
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
// History page. The format of the data is described in history.h
// ------------------------------------------------------------------
static const char HISTORY_PAGE[] = WEB_HEAD WEB_CSS R"HTML(
.top{display:flex;flex-direction:column;gap:6px;max-width:460px;margin:0 auto 12px}
.seg{display:grid;gap:6px;grid-template-columns:repeat(4,minmax(0,1fr))}
.seg button{border:0;padding:0;border-radius:13px;min-height:44px;background:var(--card);font-size:15px;box-shadow:var(--sh)}
.seg button.sel{background:var(--ac);color:var(--on);font-weight:600}
.nav{display:flex;align-items:center;gap:8px}
.nav b{flex:1;text-align:center;font-size:17px;font-weight:600}
.nav small{display:block;font-size:13px;font-weight:400;color:var(--tx2);min-height:18px}.nav small:empty{display:none}#per::first-letter{text-transform:uppercase}
.nav button{width:46px;height:46px;border:0;border-radius:15px;padding:0;background:none;display:grid;place-items:center}
.nav button:disabled{opacity:.25}
.rd{display:flex;align-items:center;gap:10px;min-height:73px;align-items:flex-start;margin-bottom:4px}
.rd div{flex:1;min-width:0}.rd b{display:block;font-size:30px;line-height:1.15}.rd small{display:block;font-size:14px;color:var(--tx2);margin-top:2px;min-height:20px}
.st{display:flex;gap:6px}.st button{width:46px;height:46px;border:0;border-radius:15px;padding:0;background:var(--fill);display:grid;place-items:center}
.go{border:0;border-radius:99px;min-height:44px;padding:0 16px;background:var(--tint);color:var(--ac);font-size:14px;font-weight:600;flex:none}
.cu{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:4px 12px;min-height:51px;margin-bottom:8px;font-size:14px;align-content:center}
.cu span{color:var(--tx2);min-width:0}.cu b{color:var(--tx);font-weight:600}.cu p{grid-column:1/-1;margin:0;color:var(--tx2)}
.ch{display:block;width:100%;touch-action:pan-y;cursor:pointer;user-select:none;-webkit-user-select:none;border-radius:8px}
.ch,.ch:focus-visible{outline:0}.kb .ch:focus{outline:2px solid var(--ac);outline-offset:2px}
.ch text{fill:var(--tx2);font-size:12px;font-variant-numeric:tabular-nums}
.v{fill:none;stroke:var(--ac);stroke-linejoin:round;stroke-linecap:round}
.ch .g{stroke:var(--line)}.ch .x{stroke:var(--tx2)}
.lg{display:flex;flex-wrap:wrap;gap:6px 16px;margin-top:10px;font-size:14px;color:var(--tx2)}
.lg span{display:flex;align-items:center;gap:6px}.lg b{color:var(--tx);font-weight:600}
.lg svg{flex:none}
details{margin-top:12px;border-top:1px solid var(--line)}
summary{padding:12px 0 0;font-size:15px;color:var(--ac);cursor:pointer;min-height:32px}
table{width:100%;border-collapse:collapse;font-size:14px;margin-top:8px;font-variant-numeric:tabular-nums}
td,th{text-align:right;padding:7px 0 7px 6px;border-top:1px solid var(--line);font-weight:400}
th{color:var(--tx2);border:0;font-size:13px}td:first-child,th:first-child{text-align:left;padding-left:0}
.note{font-size:13px;color:var(--tx2);line-height:1.4;margin:12px 0 0}.full{width:100%}
@media(max-width:374px){.cu{min-height:72px}.seg button{font-size:13px}}
#msg{text-align:center;font-weight:600}#msg:empty{display:none}
:root{--cool:#257de0;--heat:#f47230;--dry:#00b894;--fan:#6a4ce2;--auto:#f2a600}
@media(prefers-color-scheme:dark){:root{--cool:#338ced;--heat:#e76624;--dry:#00a888;--fan:#9887ef;--auto:#d28e05}}
</style></head><body>
<header class="head"><a class="hb" id="back" href="/">)HTML" WEB_BACK R"HTML(<h1 data-t="title"></h1></header>
<div class="card" id="msg" role="status"></div>
<div id="main" class="hide">
<div class="top">
  <div class="seg" id="seg"></div>
  <div class="nav"><button id="prev"><svg class="ic" viewBox="0 0 24 24"><path d="M14.5 5.5 8 12l6.5 6.5"/></svg></button><b aria-live="polite"><span id="per" style="display:inline-block"></span><small id="res"></small></b><button id="next"><svg class="ic" viewBox="0 0 24 24"><path d="M9.5 5.5 16 12l-6.5 6.5"/></svg></button></div>
</div>
<div class="card">
  <p class="lbl" data-t="room"></p>
  <div class="rd"><div aria-live="polite"><b id="t1"></b><small id="t2"></small></div><span class="st hide" id="ts"><button id="sp"><svg class="ic" viewBox="0 0 24 24"><path d="M14.5 5.5 8 12l6.5 6.5"/></svg></button><button id="sn"><svg class="ic" viewBox="0 0 24 24"><path d="M9.5 5.5 16 12l-6.5 6.5"/></svg></button></span><button class="go hide" id="tg"></button></div>
  <div class="cu" id="cu"></div>
  <svg class="ch" id="tc" tabindex="0" role="img"></svg>
  <div class="lg" id="tl"></div>
</div>
<div class="card">
  <p class="lbl" data-t="run"></p>
  <div class="rd"><div aria-live="polite"><b id="r1"></b><small id="r2"></small></div><button class="go hide" id="rg"></button></div>
  <svg class="ch" id="rc" tabindex="0" role="img"></svg>
  <div class="lg" id="rl"></div>
</div>
<div class="card">
  <button class="btn2 full" id="csv" data-t="csv"></button>
  <details id="det"><summary data-t="table"></summary><div id="tb"></div></details>
  <p class="note" data-t="note"></p>
</div>
</div>

<script>
const LANG='%LANG%';
const TX={
 it:{hint:'Scorri il dito sul grafico per vedere modalità, temperatura impostata, ventola ed Economy.',cu:['Modalità','Impostata','Ventola','Economy'],yes:'Attivo',no:'Non attivo',fans:['Auto','Silenziosa','Bassa','Media','Alta'],title:'Storico',res:['un dato al minuto','un dato ogni mezz\'ora','un dato all\'ora'],v:['Giorno','Settimana','Mese','Anno'],room:'Temperatura ambiente',run:'Ore di accensione',avg:'media',set:'impostata',off:'Spento',none:'Nessun dato',
  today:'Oggi',yest:'Ieri',last:'Ultimi 12 mesi',goD:'Apri giorno',goM:'Apri mese',perDay:'al giorno',csv:'Scarica tutti i dati in CSV',table:'Mostra la tabella',when:'Quando',on:'Acceso',
  prev:'Precedente',next:'Successivo',load:'Caricamento…',fail:'Dati non disponibili: riprova',empty:'Lo storico comincia adesso: il primo dato arriva tra un minuto.',
  note:'L\'Atom registra un dato al minuto per questa settimana e la precedente, uno ogni mezz\'ora per questo mese e il precedente, uno all\'ora per il resto dell\'anno. Quando lo spazio finisce si cancellano i dati più vecchi. Il comando a filo misura la temperatura a mezzi gradi: gli altri decimali sono medie. Fino alla versione 3.4.1 si salvavano i gradi interi. Le ore contano il tempo in cui l\'unità è accesa, non il consumo.',
  modes:['Auto','Freddo','Caldo','Deumidifica','Solo ventola'],h:['data e ora','durata (min)','media','minima','massima','impostata','modalità','minuti acceso','ventola','economy']},
 en:{hint:'Slide your finger on the chart to see mode, set temperature, fan and Economy.',cu:['Mode','Set to','Fan','Economy'],yes:'On',no:'Off',fans:['Auto','Quiet','Low','Medium','High'],title:'History',res:['one value per minute','one value every half hour','one value per hour'],v:['Day','Week','Month','Year'],room:'Room temperature',run:'Running hours',avg:'average',set:'set to',off:'Off',none:'No data',
  today:'Today',yest:'Yesterday',last:'Last 12 months',goD:'Open day',goM:'Open month',perDay:'per day',csv:'Download all data as CSV',table:'Show the table',when:'When',on:'On',
  prev:'Previous',next:'Next',load:'Loading…',fail:'Data not available: try again',empty:'The history starts now: the first value arrives in a minute.',
  note:'The Atom stores one value per minute for this week and the previous one, one every half hour for this month and the previous one, and one per hour for the rest of the year. When the space runs out, the oldest data is erased. The wired remote measures the temperature in half degrees: other decimals are averages. Up to version 3.4.1 whole degrees were stored. Hours count the time the unit is on, not its consumption.',
  modes:['Auto','Cool','Heat','Dry','Fan only'],h:['date and time','duration (min)','average','minimum','maximum','set to','mode','minutes on','fan','economy']},
 es:{hint:'Desliza el dedo por el gráfico para ver modo, temperatura ajustada, ventilador y Economy.',cu:['Modo','Ajustada','Ventilador','Economy'],yes:'Activo',no:'No activo',fans:['Auto','Silencioso','Baja','Media','Alta'],title:'Historial',res:['un dato por minuto','un dato cada media hora','un dato por hora'],v:['Día','Semana','Mes','Año'],room:'Temperatura interior',run:'Horas de encendido',avg:'media',set:'ajustada',off:'Apagado',none:'Sin datos',
  today:'Hoy',yest:'Ayer',last:'Últimos 12 meses',goD:'Abrir día',goM:'Abrir mes',perDay:'al día',csv:'Descargar todos los datos en CSV',table:'Mostrar la tabla',when:'Cuándo',on:'Encendido',
  prev:'Anterior',next:'Siguiente',load:'Cargando…',fail:'Datos no disponibles: inténtalo de nuevo',empty:'El historial empieza ahora: el primer dato llega en un minuto.',
  note:'El Atom guarda un dato por minuto de esta semana y la anterior, uno cada media hora de este mes y el anterior, y uno por hora del resto del año. Cuando se acaba el espacio, se borran los datos más antiguos. El mando con cable mide la temperatura en medios grados: los demás decimales son medias. Hasta la versión 3.4.1 se guardaban grados enteros. Las horas cuentan el tiempo en que la unidad está encendida, no el consumo.',
  modes:['Auto','Frío','Calor','Deshumidificar','Solo ventilador'],h:['fecha y hora','duración (min)','media','mínima','máxima','ajustada','modo','minutos encendido','ventilador','economy']},
 de:{hint:'Mit dem Finger über das Diagramm streichen: Modus, eingestellte Temperatur, Lüfter und Economy.',cu:['Modus','Eingestellt','Lüfter','Economy'],yes:'Ein',no:'Aus',fans:['Auto','Leise','Niedrig','Mittel','Hoch'],title:'Verlauf',res:['ein Wert pro Minute','ein Wert pro halbe Stunde','ein Wert pro Stunde'],v:['Tag','Woche','Monat','Jahr'],room:'Raumtemperatur',run:'Betriebsstunden',avg:'Mittel',set:'eingestellt',off:'Aus',none:'Keine Daten',
  today:'Heute',yest:'Gestern',last:'Letzte 12 Monate',goD:'Tag öffnen',goM:'Monat öffnen',perDay:'pro Tag',csv:'Alle Daten als CSV laden',table:'Tabelle anzeigen',when:'Wann',on:'Ein',
  prev:'Zurück',next:'Weiter',load:'Wird geladen…',fail:'Daten nicht verfügbar: versuche es erneut',empty:'Der Verlauf beginnt jetzt: Der erste Wert kommt in einer Minute.',
  note:'Der Atom speichert für diese und die vorige Woche einen Wert pro Minute, für diesen und den vorigen Monat einen pro halbe Stunde und für den Rest des Jahres einen pro Stunde. Wenn der Platz ausgeht, werden die ältesten Daten gelöscht. Die Kabelfernbedienung misst die Temperatur in halben Grad: andere Nachkommastellen sind Mittelwerte. Bis Version 3.4.1 wurden ganze Grad gespeichert. Gezählt wird die eingeschaltete Zeit, nicht der Verbrauch.',
  modes:['Auto','Kühlen','Heizen','Entfeuchten','Nur Lüfter'],h:['Datum und Uhrzeit','Dauer (min)','Mittel','Minimum','Maximum','eingestellt','Modus','Minuten ein','Lüfter','Economy']},
 fr:{hint:'Glissez le doigt sur le graphique pour voir mode, température réglée, ventilateur et Economy.',cu:['Mode','Réglée à','Ventilateur','Economy'],yes:'Actif',no:'Inactif',fans:['Auto','Silencieux','Faible','Moyen','Fort'],title:"Historique",res:['une valeur par minute','une valeur par demi-heure','une valeur par heure'],v:["Jour",'Semaine',"Mois","Année"],room:"Température intérieure",run:"Heures de marche",avg:"moyenne",set:"réglée à",off:"Éteint",none:"Aucune donnée",
  today:"Aujourd'hui",yest:"Hier",last:"12 derniers mois",goD:"Ouvrir le jour",goM:"Ouvrir le mois",perDay:"par jour",csv:"Télécharger les données en CSV",table:"Afficher le tableau",when:"Quand",on:"Allumé",
  prev:"Précédent",next:"Suivant",load:"Chargement…",fail:"Données indisponibles : réessayez",empty:'L\'historique commence maintenant : la première valeur arrive dans une minute.',
  note:"L'Atom enregistre une valeur par minute pour cette semaine et la précédente, une par demi-heure pour ce mois et le précédent, et une par heure pour le reste de l'année. Quand il n'y a plus de place, les données les plus anciennes sont effacées. La télécommande filaire mesure la température en demi-degrés : les autres décimales sont des moyennes. Jusqu'à la version 3.4.1, des degrés entiers étaient enregistrés. Les heures comptent le temps où l'unité est allumée, pas la consommation.",
  modes:["Auto","Froid","Chaud","Déshumidifier","Ventilation"],h:["date et heure",'durée (min)',"moyenne","minimum","maximum","réglée à","mode","minutes allumé",'ventilateur','economy']}
}[LANG];
document.documentElement.lang=LANG;
const $=id=>document.getElementById(id);
document.querySelectorAll('[data-t]').forEach(e=>e.textContent=TX[e.dataset.t]);
$('back').ariaLabel={it:'Indietro',en:'Back',es:'Atrás',de:'Zurück',fr:'Retour'}[LANG];
$('prev').ariaLabel=TX.prev;$('next').ariaLabel=TX.next;$('tc').ariaLabel=TX.room;$('rc').ariaLabel=TX.run;

// /api/history: the 8 blocks of history.h, then the hour and the half hour in progress (16 bytes each)
const ORD=[1,2,3,4,0],COL=['auto','cool','heat','dry','fan'];
const DF=(o,d)=>new Intl.DateTimeFormat(LANG,o).format(d);
const nf=(n,k=1)=>n.toLocaleString(LANG,{minimumFractionDigits:k,maximumFractionDigits:k});
const d1=n=>nf(n,n%1?1:0);
const p2=n=>String(n).padStart(2,'0');
const dur=m=>{m=Math.round(m);const h=Math.floor(m/60);return h>99?Math.round(m/60).toLocaleString(LANG)+' h':(h?h+' h ':'')+(m%60||!h?m%60+' min':'')};
const D=(y,m,d)=>new Date(y,m,d,12),key=d=>d.getFullYear()*372+d.getMonth()*31+d.getDate()-1;
let s0,days=new Map(),first,last,view=0,cur,T=[],R=[],sT=-1,sR=-1,G={};

const one=(i,n)=>[0,1,2,3,4].map(j=>j==i?n:0);
function sum(l){ // l: samples, or sums of them. w: minutes that a sample stands for
 const s={n:0,w:0,a:0,lo:99,hi:0,on:0,m:[0,0,0,0,0],f:[0,0,0,0,0],s0:99,s1:0,eco:0};
 for(const r of l)if(r&&r.n){s.n+=r.n;s.w+=r.w;s.a+=r.a*r.w;s.lo=Math.min(s.lo,r.lo);s.hi=Math.max(s.hi,r.hi);s.on+=r.on;s.eco+=r.eco;
  for(let i=0;i<5;i++){s.m[i]+=r.m[i];s.f[i]+=r.f[i]}s.s0=Math.min(s.s0,r.s0);s.s1=Math.max(s.s1,r.s1)}
 if(s.n)s.a/=s.w;return s}
// k: 0 minutes, 1 half hours, 2 hours
const SL=[1440,48,24],W=[1,30,60];
function add(k,time,r){
 const d=new Date(time*W[k]*6e4),y=key(d);if(!days.has(y))days.set(y,[[],[],[]]);
 const l=days.get(y)[k],i=Math.floor((d.getHours()*60+d.getMinutes())/W[k]);l[i]=l[i]&&k?sum([l[i],r]):r}
function sample(a,lo,hi,set,mode,fan,eco,on,w){set=on?set:0;return{n:1,w,a,lo,hi,on,s0:set||99,s1:set,eco:eco*on,m:one(mode,on),f:one(fan,on)}}
function take(b){
 const u=new Uint8Array(b),u4=o=>(u[o]|u[o+1]<<8|u[o+2]<<16|u[o+3]<<24)>>>0;days=new Map();if(!u.length)return;
 // h: unit of minimum and maximum, in quarters of a degree
 const bits=(o,e,k)=>{let t=u4(o),p=(o+8)*8,a=80,on=0,h=4,q=[];if(t==0xFFFFFFFF)return;s0[k]=Math.min(s0[k],t);
  const b=n=>{let v=0;while(n--){v=v*2+(p<e*8?u[p>>3]>>7-(p&7)&1:1);p++}return v};
  for(;;){let n=0;while(n<10&&b(1))n++;
   if(n>9)return;if(n==9){const g=b(14);t+=g;if(!g)h=6-h;continue}
   const z=2**n-1+b(n);a+=z&1?-(z+1)/2:z/2;
   let lo=Math.floor(a/h),hi=Math.ceil(a/h);if(b(1)){lo-=b(2);hi+=b(2)}
   if(b(1))on=b(1)?b(6):on?0:W[k];
   if(on&&b(1))q=[b(4),b(3),b(3),b(1),b(1)];   // the last one is not used
   add(k,t++,sample(a/4,lo*h/4,hi*h/4,q[0]&&q[0]+15,q[1],q[2],q[3],on,W[k]))}};
 s0=[1e12,1e12,1e12];
 for(let i=0;i<6;i++)bits(i*4096,(i+1)*4096,i<4?2:1);
 bits(32768,32784,2);bits(32784,32800,1);
 const now=Math.floor(Date.now()/6e4);let s,m;
 [6,7].map(i=>i*4096).filter(o=>u4(o)!=0xFFFFFFFF).sort((x,y)=>u4(x)-u4(y)).forEach(o=>{
  const e=o+4096;let c=u4(o),r=null;s0[0]=Math.min(s0[0],c);
  const to=n=>{if(r)while(m<n)add(0,m++,r);m=n};
  if(s&&c-m<=10)r=s,to(c);r=null;m=c;
  for(let q=o+8;q<e&&u[q]<255;){
   const x=u[q];
   if(x==0xC0){r=null;m=u4(q+1);q+=5;continue}
   if(x>127){const v=(u[q]<<24|u[q+1]<<16|u[q+2]<<8|u[q+3])>>>0,g=(p,n)=>v>>>p&(1<<n)-1;to(m+g(25,5));
    const T=g(19,6)+g(5,1)/2,st=g(14,4);r=sample(T,T,T,st&&st+15,g(11,3),g(8,3),g(7,1),g(18,1),1);q+=4}
   else{to(m+(x&31));const d=[0,1,-1,r&&r.a%1?-.5:.5][x>>5];if(d&&r)r={...r,a:r.a+d,lo:r.a+d,hi:r.a+d};q++}}
  s=r});
 if(s)for(const e=Math.min(now,m+10);m<=e;)add(0,m++,s);
 days.forEach(x=>x.s=sum(x[2]));
 const f=[...days.keys()].sort((a,b)=>a-b)[0],l=new Date();
 first=D(Math.floor(f/372),Math.floor(f%372/31),f%31+1);last=D(l.getFullYear(),l.getMonth(),l.getDate());if(!cur)cur=last}
const day=d=>(days.get(key(d))||{}).s,dim=d=>new Date(d.getFullYear(),d.getMonth()+1,0).getDate(),plus=(d,n)=>D(d.getFullYear(),d.getMonth(),d.getDate()+n);
const age=d=>Math.round((last-d)/864e5),monday=d=>plus(d,-((d.getDay()+6)%7));
// minutes in the current and in the previous week, half hours in the current and in the previous month, then hours
// (or the next level, if the finer one was already erased)
const fine=d=>{let k=d>=plus(monday(last),-7)?0:d>=D(last.getFullYear(),last.getMonth()-1,1)?1:2;while(k<2&&s0[k]*W[k]*6e4>d-432e5&&key(d)!=key(first))k++;return k};

// T: points of the temperature chart, R: bars. x from 0 to 1
const clock=m=>p2(Math.floor(m/60))+':'+p2(m%60),WD={weekday:'short',day:'numeric',month:'short'};let kT;
function slots(d,k,f){const x=days.get(key(d)),l=[];for(let i=0;i<SL[k];i++)l.push(f({s:x&&x[k][i]},i*W[k],i));return l}
function build(){
 const y=cur.getFullYear(),m=cur.getMonth();T=[];R=[];kT=-1;
 const hours=k=>slots(cur,k,(p,a,i)=>({...p,x:(i+.5)/SL[k],t:clock(a)+(k?'–'+clock(a+W[k]):''),k:clock(a)}));
 if(view==0){kT=fine(cur);R=hours(kT||1);T=kT?R:hours(0)}
 else if(view==1){kT=fine(monday(cur))||1;
  for(let j=0;j<7;j++){const d=plus(monday(cur),j),w=DF({weekday:'short'},d);
   T.push(...slots(d,kT,(p,a,i)=>({...p,d,x:(j+(i+.5)/SL[kT])/7,t:w+' '+clock(a)+'–'+clock(a+W[kT])})));
   R.push({x:(j+.5)/7,d,s:day(d),t:DF(WD,d),k:DF({weekday:'short',day:'numeric'},d),l:w})}}
 else if(view==2){const n=dim(cur);
  for(let i=1;i<=n;i++){const d=D(y,m,i);T.push({x:(i-.5)/n,d,s:day(d),t:DF(WD,d),k:DF({weekday:'short',day:'numeric'},d)})}R=T}
 else for(let i=0;i<12;i++){const a=D(last.getFullYear(),last.getMonth()-11+i,1),n=dim(a),l=[];
  for(let j=1;j<=n;j++){const d=D(a.getFullYear(),a.getMonth(),j),s=day(d);l.push(s);T.push({x:(i+(j-.5)/n)/12,d,s,t:DF(WD,d)})}
  R.push({x:(i+.5)/12,d:a,s:sum(l),nd:l.filter(s=>s&&s.n).length,t:DF({month:'short',year:'numeric'},a),k:DF({month:'short',year:'2-digit'},a)})}
}
const L=30,H=168,B=22,P=8,has=p=>p&&p.s&&p.s.n;
function step(r,l){return l.find(x=>r/x<=4)||l[l.length-1]}
function frame(id,lo,hi,st,u){
 const w=$(id).clientWidth,X=x=>L+x*(w-L-2),Y=v=>P+(hi-v)/(hi-lo)*(H-B-P);
 $(id).setAttribute('viewBox','0 0 '+w+' '+H);$(id).setAttribute('height',H);
 let g='';for(let v=lo;v<=hi+.01;v+=st)g+='<path class="g" d="M'+L+' '+Y(v)+'H'+w+'"/><text x="0" y="'+(Y(v)+4)+'">'+v+u+'</text>';
 const t=(x,s,a='middle')=>g+='<text x="'+X(x)+'" y="'+(H-4)+'" text-anchor="'+a+'">'+s+'</text>';
 if(view==0)[0,6,12,18,24].forEach(h=>t(h/24,h,h==24?'end':'middle'));
 else if(view==1)R.forEach(p=>t(p.x,p.l));
 else if(view==2)[1,8,15,22,29].forEach(i=>i<=T.length&&t((i-.5)/T.length,i));
 else R.forEach(p=>t(p.x,DF({month:'narrow'},p.d)));
 return{w,X,Y,g}}
let okT;
function drawT(){
 const ok=okT=T.filter(has);let lo=99,hi=0;
 ok.forEach(({s})=>{lo=Math.min(lo,s.lo,view?99:s.s0);hi=Math.max(hi,s.hi,view?0:s.s1)});
 if(!ok.length){lo=16;hi=28}
 const st=step(hi-lo+1,[1,2,5,10]);lo=Math.floor((lo-.5)/st)*st;hi=Math.ceil((hi+.5)/st)*st;
 const f=frame('tc',lo,hi,st,'°'),X=x=>+f.X(x).toFixed(1),Y=v=>+f.Y(v).toFixed(1),e=.5/T.length;let g=f.g,q=[],z='';
 // steps: a horizontal line for each run of equal values
 const steps=val=>{let d='',pv=0;T.forEach((p,i)=>{const v=has(p)?val(p.s):0;if(v!=pv){if(pv)d+='H'+X(p.x-e);if(v)d+=(pv?'V':'M'+X(p.x-e)+' ')+Y(v)}pv=v;if(v&&i==T.length-1)d+='H'+X(1)});return d};
 const flush=()=>{if(q.length){const n=q.length,x0=X(q[0].x-e),x1=X(q[n-1].x+e),l=v=>x0+' '+Y(v(q[0].s))+'L'+q.map(p=>X(p.x)+' '+Y(v(p.s))).join('L')+'L'+x1+' '+Y(v(q[n-1].s));
   g+='<path d="M'+l(s=>s.hi)+'L'+l(s=>s.lo).split('L').reverse().join('L')+'z" fill="var(--ac)" opacity=".2"/><path d="M'+l(s=>s.a)+'" class="v" stroke-width="'+(T.length>99?1.5:2.5)+'"/>'}q=[]};
 if(kT)T.forEach(p=>has(p)?q.push(p):flush()),flush();
 // minutes: the temperature has steps of half a degree, so draw the average of the hour around each minute (less near a gap)
 // (at midnight also the minutes of the day before and after)
 else{const o=n=>(days.get(key(plus(cur,n)))||[[]])[0],q=T.map(p=>p.s),B=o(-1),A=o(1);let d='',c=[],b=0;
  for(let i=0;i<30;i++){q.push(A[i]);q.unshift(B[1439-i])}
  const end=i=>{const n=c.length-1;for(let j=0;j<n;j++){const m=b+j-30,p=T[m],l=Math.max(0,j-30),h=Math.min(n,j+31);if(!p)continue;
    p.v=(c[h]-c[l])/(h-l);if(!(m%5)||!d||j==n-1||m==1439||!j)d+=(d&&j&&m?'L':'M')+X(p.x)+' '+Y(p.v)}c=[0];b=i+1};
  c=[0];q.forEach((s,i)=>s&&s.n?c.push(c[c.length-1]+s.a):end(i));end();g+='<path d="'+d+'" class="v" stroke-width="2.5"/>'}
 if(!view)z=steps(s=>s.on&&s.s1);
 if(z)g+='<path d="'+z+'" fill="none" stroke="var(--tx)" stroke-width="1.5" stroke-dasharray="6 4"/>';
 $('tc').innerHTML=g+'<g id="to"></g>';G.t=f;
 const k=(i,t)=>'<span><svg width="18" height="12">'+i+'</svg>'+t+'</span>';
 $('tl').innerHTML=ok.length?k('<path d="M1 6h16" class="v" stroke-width="2.5"/>',TX.avg)+(kT?k('<path d="M0 0h18v12H0z" fill="var(--ac)" opacity=".25"/>','min–max'):'')+(z?k('<path d="M0 6h18" stroke="var(--tx)" stroke-width="1.5" stroke-dasharray="6 4"/>',TX.set):''):'';
 readT()}
function readT(){
 const p=T[sT],{X,Y}=G.t,s=p?p.s:sum(okT.map(p=>p.s)),y=s&&s.n,one=p&&!kT;
 $('to').innerHTML=p?'<path class="x" d="M'+X(p.x)+' '+P+'V'+(H-B)+'"/>'+(y?'<circle cx="'+X(p.x)+'" cy="'+Y(p.v||s.a)+'" r="6" fill="var(--ac)" stroke="var(--card)" stroke-width="2"/>':''):'';
 $('t1').textContent=y?nf(s.a)+'°':'–';
 $('t2').textContent=[p&&p.t,!y?TX.none:p?'':TX.avg,y&&!one&&!(p&&s.lo==s.hi)&&'min '+d1(s.lo)+'° · max '+d1(s.hi)+'°'].filter(x=>x).join(' · ');
 cursor(p&&s);$('ts').classList.toggle('hide',!!view||!p);
 $('tg').classList.toggle('hide',!view||!y||!p);$('tg').textContent=TX.goD}
// values under the cursor: for a day or a month mode and fan are the ones used longest
function cursor(s){
 const c=$('cu'),y=s&&s.n,on=y&&s.on,top=a=>a.indexOf(Math.max(...a)),eco=s&&s.eco?view>1?dur(s.eco):TX.yes:TX.no;
 if(!y){c.innerHTML='<p>'+TX.hint+'</p>';return}
 c.innerHTML=[on?TX.modes[top(s.m)]:TX.off,on&&s.s1?(s.s0<s.s1?s.s0+'–':'')+s.s1+'°':'–',on?TX.fans[top(s.f)]:'–',on?eco:'–'].map((v,i)=>'<span>'+TX.cu[i]+' <b>'+v+'</b></span>').join('')}
function drawR(){
 const u=view?60:1,top=Math.max(...R.map(p=>has(p)?p.s.on/u:0));
 const st=view?step(Math.max(top,1),[1,2,4,6,10,20,50,100,200]):R.length<48?30:10,hi=view?Math.max(st,Math.ceil(top/st)*st):R.length<48?60:30;
 const f=frame('rc',0,hi,st,view?'':"'"),{X,Y}=f,sl=(f.w-L-2)/R.length,bw=Math.min(24,sl-2);let g=f.g;
 const p=R[sR];g+=p?'<rect x="'+(X(p.x)-sl/2)+'" y="'+P+'" width="'+sl+'" height="'+(H-B-P)+'" rx="4" fill="var(--tx2)" opacity=".18"/>':'';
 R.forEach(p=>{if(!has(p)||!p.s.on)return;
  const x=X(p.x)-bw/2,l=ORD.filter(i=>p.s.m[i]);let v=0;
  l.forEach((i,j)=>{const a=Y(v/u),b=Y((v+=p.s.m[i])/u),e=j==l.length-1,h=Math.max(1,a-b-(j?2:0)),y=a-(j?2:0)-h,r=e?Math.min(4,bw/2,h):0;
   g+='<path d="M'+x+' '+(y+h)+'V'+(y+r)+'q0 '+-r+' '+r+' '+-r+'h'+(bw-2*r)+'q'+r+' 0 '+r+' '+r+'V'+(y+h)+'z" fill="var(--'+COL[i]+')"/>'})});
 $('rc').innerHTML=g;
 const ok=R.filter(has),s=p?p.s||{}:sum(ok.map(p=>p.s)),n=view==3?(p?p.nd:R.reduce((a,p)=>a+p.nd,0)):p?0:ok.length;
 $('r1').textContent=s.n?s.on?dur(s.on):TX.off:'–';
 $('r2').textContent=[p&&p.t,!s.n?TX.none:view&&n&&s.on?dur(s.on/n)+' '+TX.perDay:''].filter(x=>x).join(' · ');
 $('rl').innerHTML=s.n?ORD.filter(i=>s.m[i]).map(i=>'<span><svg width="12" height="12"><rect width="12" height="12" rx="3" fill="var(--'+COL[i]+')"/></svg>'+TX.modes[i]+' <b>'+dur(s.m[i])+'</b></span>').join(''):'';
 $('rg').classList.toggle('hide',!view||!s.n||!p);$('rg').textContent=view==3?TX.goM:TX.goD}
function table(){
 if(!$('det').open)return;
 $('tb').innerHTML='<table><tr>'+[TX.when,TX.avg,'min–max',TX.on].map(x=>'<th>'+x+'</th>').join('')+'</tr>'+
  R.filter(has).map(p=>'<tr><td>'+p.k+'</td><td>'+nf(p.s.a)+'°</td><td>'+d1(p.s.lo)+'–'+d1(p.s.hi)+'°</td><td>'+(p.s.on?dur(p.s.on):'–')+'</td></tr>').join('')+'</table>'}
const move=n=>{const d=view<2?plus(cur,view?7*n:n):D(cur.getFullYear(),cur.getMonth()+n,1);return d};
const inside=d=>view==1?monday(d)<=last&&plus(monday(d),6)>=first:view==2?D(d.getFullYear(),d.getMonth(),dim(d))>=first&&D(d.getFullYear(),d.getMonth(),1)<=last:d>=first&&d<=last;
function show(){
 [...$('seg').children].forEach((b,i)=>{b.classList.toggle('sel',i==view);b.setAttribute('aria-pressed',i==view)});
 const n=age(cur),dm=d=>DF({day:'numeric',month:'short'},d);
 build();
 $('per').textContent=view==3?TX.last:view==2?DF({month:'long',year:'numeric'},cur):view?dm(monday(cur))+' – '+dm(plus(monday(cur),6)):n==0?TX.today:n==1?TX.yest:DF({...WD,year:cur.getFullYear()==last.getFullYear()?undefined:'numeric'},cur);
 $('res').textContent=view?'':TX.res[kT];
 ['prev','next'].forEach((b,i)=>{const n=i?1:-1;$(b).style.visibility=view==3?'hidden':'';$(b).disabled=!inside(move(n))});
 drawT();drawR();table()}
const go=(v,d)=>{view=v;cur=d||cur;sT=sR=-1;show()};
TX.v.forEach((t,i)=>{const b=document.createElement('button');b.textContent=t;b.onclick=()=>go(i);$('seg').append(b)});
$('prev').onclick=()=>go(view,move(-1));$('next').onclick=()=>go(view,move(1));
$('tg').onclick=()=>go(0,T[sT].d);$('rg').onclick=()=>go(view==3?2:0,R[sR].d);
$('sp').onclick=()=>pick('tc',sT-1);$('sn').onclick=()=>pick('tc',sT+1);$('sp').ariaLabel=TX.prev;$('sn').ariaLabel=TX.next;
// a tap or a drag selects; the charts follow each other
function pick(id,i){
 const l=id=='tc'?T:R;i=Math.max(0,Math.min(l.length-1,i));
 if(id=='tc'){sT=i;sR=Math.floor(T[i].x*R.length)}else{sR=i;sT=view%2?-1:Math.floor(R[i].x*T.length)}
 readT();drawR()}
['tc','rc'].forEach(id=>{const e=$(id),at=v=>{const r=e.getBoundingClientRect(),n=(id=='tc'?T:R).length;pick(id,Math.floor((v.clientX-r.left-L)/(r.width-L-2)*n))};
 let dn=0;e.onpointerdown=v=>{dn=1;try{e.setPointerCapture(v.pointerId)}catch(x){}at(v)};e.onpointermove=v=>{if(dn)at(v)};e.onpointerup=e.onpointercancel=()=>dn=0;
 e.onkeydown=v=>{const k={ArrowLeft:-1,ArrowRight:1}[v.key],s=id=='tc'?sT:sR;if(k){v.preventDefault();pick(id,s<0?(k>0?0:999):s+k)}}});
document.addEventListener('keydown',()=>document.body.classList.add('kb'),true);document.addEventListener('pointerdown',()=>document.body.classList.remove('kb'),true);
document.addEventListener('click',e=>{if(sR>=0&&!e.target.closest('.ch,button,summary')){sT=sR=-1;readT();drawR()}});
$('det').ontoggle=table;addEventListener('resize',()=>days.size&&show());

function saveFile(name,text){const a=document.createElement('a');a.href=URL.createObjectURL(new Blob([text],{type:'text/csv'}));a.download=name;a.click();setTimeout(()=>URL.revokeObjectURL(a.href),60000)}
$('csv').onclick=()=>{const en=LANG=='en',s=en?',':';',n=x=>en?String(x):String(x).replace('.',',');
 const t=d=>d.getFullYear()+'-'+p2(d.getMonth()+1)+'-'+p2(d.getDate()),o=[];
 for(let d=first;d<=last;d=plus(d,1)){const k=fine(d),x=days.get(key(d)),top=a=>a.indexOf(Math.max(...a));
  if(x)x[k].forEach((r,i)=>o.push([t(d)+' '+clock(i*W[k]),W[k],n(r.a),n(r.lo),n(r.hi),r.s1||'',r.on?TX.modes[top(r.m)]:TX.off,r.on,...r.on?[TX.fans[top(r.f)],r.eco?1:0]:['','']].join(s)))}
 saveFile('fuji-atom-'+t(last)+'.csv','\ufeff'+TX.h.join(s)+'\r\n'+o.join('\r\n')+'\r\n')};
async function load(){
 if(!days.size)$('msg').textContent=TX.load;
 try{const r=await fetch('/api/history',{cache:'no-store'});if(r.status==401){location='/login?r=/history';return}if(!r.ok)throw 0;take(await r.arrayBuffer());
  $('msg').textContent=days.size?'':TX.empty;$('main').classList.toggle('hide',!days.size);if(days.size)show()}
 catch(e){$('msg').textContent=TX.fail}}
load();let seen=Date.now();
document.addEventListener('visibilitychange',()=>{if(!document.hidden&&Date.now()-seen>6e5){seen=Date.now();load()}});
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
// Settings page: a menu, and one view for each topic (#name in the address). The views of the
// advanced settings are shown after the web password has been typed again; they stay open for 10 minutes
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
.link .t{font-size:16px}.link .d{font-size:13px;color:var(--tx2);margin-top:1px}.link .d.warn{color:var(--org)}
</style></head><body>
<header class="head"><a class="hb" id="back" href="/">)HTML" WEB_BACK R"HTML(<h1 data-t="title"></h1></header><div id="msg" role="status"></div>

<div class="card hide" data-p="">
  <a class="link" href="#gen"><span><span class="t" data-t="n_gen"></span><div class="d" id="d_gen"></div></span></a>
  <a class="link" href="/wifi"><span><span class="t" data-t="n_wifi"></span><div class="d" id="d_wifi"></div></span></a>
  <a class="link" href="#matter"><span><span class="t" data-t="n_matter"></span><div class="d" id="d_matter"></div></span></a>
  <a class="link" href="#pass"><span><span class="t" data-t="n_pass"></span><div class="d" id="d_pass"></div></span></a>
</div>

<div class="card hide" data-p="">
  <a class="link" href="#adv"><span><span class="t" data-t="n_adv"></span><div class="d" id="d_adv"></div></span></a>
</div>

<div class="card hide" data-p="">
  <a class="link" href="/update"><span><span class="t" data-t="n_upd"></span><div class="d"><span data-t="d_upd"></span>%VER%</div></span></a>
  <a class="link" href="/status"><span><span class="t" data-t="n_stat"></span><div class="d" id="d_stat"></div></span></a>
</div>

<div class="card hide" data-p="">
  <a class="link" href="/logout" data-t="logout"></a>
</div>

<div class="card hide" data-p="gen">
  <p class="lbl" data-t="region"></p>
  <div class="f"><label for="lang" data-t="lang"></label><select id="lang"></select></div>
  <div class="f"><label for="tz" data-t="tz"></label><select id="tz"></select></div>
  <div class="note" id="tzNow"></div>
</div>

<div class="card hide" data-p="gen">
  <p class="lbl" data-t="main"></p>
  <div class="row"><div><div class="t" data-t="day"></div><div class="d" data-t="dayD"></div></div><button class="sw" id="today"></button></div>
</div>

<div class="card hide" data-p="matter">
  <div class="hstat"><span class="dot" id="hdot"></span><span id="hstat">…</span></div>
  <div class="d note" id="hsub"></div>
  <div id="pairBox" class="hide">
    <img class="qr hide" id="qr" alt="QR">
    <div class="code" id="code"></div>
    <div class="note" id="pairNote"></div>
  </div>
  <div id="mBox">
    <button class="act" id="mOpen"></button>
    <button class="act" id="mCode" data-t="mCode"></button>
  </div>
  <div class="note" id="mHint" data-t="mHint"></div>
</div>

<div class="card hide" data-p="pass">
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

<div class="card hide" data-p="lock">
  <div data-t="lckD"></div>
  <form id="af"><input class="pin" id="ap" type="password" autocomplete="current-password" required style="margin-top:12px">
  <button class="act" id="ago" data-t="lckGo"></button></form>
  <div class="note err" id="amsg" role="alert"></div>
  <div class="note" data-t="lckN"></div>
</div>

<div class="card hide" data-p="adv">
  <a class="link" href="#bus"><span><span class="t" data-t="n_bus"></span><div class="d" id="d_bus"></div></span></a>
  <a class="link" href="#feat"><span><span class="t" data-t="n_feat"></span><div class="d" id="d_feat"></div></span></a>
  <a class="link" href="#mopt"><span><span class="t" data-t="n_mopt"></span><div class="d" id="d_mopt"></div></span></a>
  <a class="link" href="#diag"><span><span class="t" data-t="n_diag"></span><div class="d" id="d_diag"></div></span></a>
</div>

<div class="card hide" data-p="adv">
  <button class="act" id="rst" data-t="rst" style="margin-top:0"></button>
  <div class="note" data-t="rstD"></div>
</div>

<div class="card hide" data-p="bus">
  <div class="hstat"><span class="dot" id="bdot"></span><span id="bstat">…</span></div>
  <div class="note" id="bsub"></div>
  <div class="f" style="margin-top:14px"><label for="bRole" data-t="role"></label><select id="bRole"><option value="slave"></option><option value="master"></option></select>
    <div class="note" id="bRoleD"></div></div>
</div>

<div class="card hide" data-p="feat">
  <div id="feats"></div>
  <div class="note" data-t="featNote"></div>
</div>

<div class="card hide" data-p="feat">
  <div class="row"><div><div class="t" data-t="auto"></div><div class="d" data-t="autoD"></div></div><button class="sw" id="autodet"></button></div>
  <button class="act" id="reset" data-t="reset"></button>
</div>

<div class="card hide" data-p="mopt">
  <div class="f" style="margin:0 0 12px"><label for="mType" data-t="mType"></label><select id="mType"><option value="thermostat"></option><option value="ac"></option></select>
    <div class="note" id="mTypeD"></div></div>
  <div class="row"><div><div class="t" data-t="dry"></div><div class="d" data-t="dryD"></div></div><button class="sw" id="mDry"></button></div>
  <div class="row"><div><div class="t">Economy</div><div class="d" data-t="dryD"></div></div><button class="sw" id="mEco"></button></div>
  <button class="act danger" id="unpair" data-t="mUnpair"></button>
</div>

<div class="card hide" data-p="diag">
  <div class="row"><div><div class="t" data-t="diag"></div><div class="d" data-t="diagD"></div></div><button class="sw" id="diag"></button></div>
  <div class="row"><div><div class="t" data-t="cr"></div><div class="d" id="crD"></div></div></div>
  <div id="crB" class="hide"><button class="act" id="crG" data-t="crGo"></button><div class="note" data-t="crNote"></div></div>
</div>

<div class="note" style="text-align:center">%NAME% &middot; %VER%</div>

<script>
const LANG='%LANG%';
const TX={
 it:{rst:"Riavvia l'Atom",rstD:"Il condizionatore resta com'è. Webapp e app tornano dopo circa 15 secondi.",rstC:"Riavviare l'Atom?",n_gen:"Generali",n_wifi:"WiFi",n_matter:"Casa e assistenti vocali",n_pass:"Password",n_upd:"Aggiornamento firmware",n_stat:"Stato e registro eventi",n_adv:"Impostazioni avanzate",n_bus:"Collegamento al condizionatore",n_feat:"Funzioni opzionali",n_mopt:"Opzioni Matter",n_diag:"Diagnostica",d_gen:"Lingua, ora e pagina principale",d_pass:"Di queste pagine e dell'hotspot",d_upd:"Versione installata: ",d_stat:"Per controllare che tutto funzioni",d_adv:"Opzioni delicate, protette da password",d_bus:"Ruolo Master/Slave",d_feat:"Alette e riconoscimento automatico",d_mopt:"Tipo di dispositivo, prese, abbinamenti",d_diag:"Blocchi del firmware e bit sconosciuti",lckD:"Qui ci sono opzioni che possono interrompere il funzionamento o richiedere un nuovo abbinamento.",lckGo:"Apri",lckN:"È la stessa password di queste pagine. Restano aperte per 10 minuti su questo dispositivo.",lckBad:"Password errata",mHint:"Prima di abbinare, scegli il tipo di dispositivo in Impostazioni avanzate › Opzioni Matter: cambiarlo dopo richiede un nuovo abbinamento.",lckP:"Password",
  busOk:"Collegato",busNo:"Non collegato",rem:{master:"Comando a filo rilevato: Master",slave:"Comando a filo rilevato: Slave",none:"Nessun comando a filo rilevato"},busTip:{slave:"Serve un comando a filo Master (DIP-Switch 1-2 su OFF). Se non ne hai uno, scegli Master.",master:"Controlla i fili. Se hai appena cambiato ruolo, togli e ridai corrente al condizionatore."},role:"Ruolo dell'Atom",roles:["Slave: con il comando a filo","Master: senza comando a filo"],roleD:{slave:"Consigliato se hai un comando a filo: il Master resta lui (DIP-Switch 1-2 su OFF).",master:"Per chi ha solo il telecomando. Se c'è un comando a filo, va impostato come Slave (DIP-Switch 1-2 su ON). Non ancora provato su un'unità vera."},two:"Ci sono due Master: riporta l'Atom a Slave.",roleC:{slave:"Passare a Slave? Serve un comando a filo Master: senza, l'Atom non può comandare il condizionatore. L'Atom si riavvia.",master:"Passare a Master? Fallo solo se non hai un comando a filo, o se è impostato come Slave. L'Atom si riavvia.",two:"Il tuo comando a filo è già Master: due Master si disturbano e il condizionatore può non rispondere. Passare lo stesso a Master? L'Atom si riavvia."},
  main:"Pagina principale",day:"Grafico di oggi",dayD:"Se lo nascondi resta il tasto Storico e i dati si registrano comunque. Vale solo per questo dispositivo.",cr:"Ultimo blocco del firmware",crNo:"Nessuno registrato.",crYes:"Registrato",crGo:"Scarica la diagnostica",crNote:"Il file serve a capire la causa. Può contenere dati riservati, come la password del WiFi: non pubblicarlo.",crErr:"Non disponibile: riprova",title:'Impostazioni',region:'Lingua e ora',lang:'Lingua',wifi:'Reti salvate e hotspot',
  pass:'Password',passDef:'Stai usando la password iniziale, che è pubblica: cambiala.',passCur:'Password attuale',passNew:'Nuova password',passRep:'Ripeti la nuova password',passGo:'Cambia password',
  passNote:'Vale per queste pagine e per l\'hotspot. Gli altri dispositivi dovranno accedere di nuovo.',
  passOk:'Password cambiata',passWrong:'La password attuale non è corretta',passDiff:'Le due password nuove sono diverse',passBad:'Usa da 8 a 63 caratteri, senza lettere accentate',passErr:'Password non cambiata: riprova',tz:'Fuso orario',tzNow:'Ora dell\'Atom: ',tzNone:'Ora non ancora disponibile: serve internet.',tzOther:'Altro',
  featNote:'Attiva solo le funzioni che la tua unità supporta. Attivare o disattivare una funzione riavvia l\'Atom (circa 10 s).',
  auto:'Riconoscimento automatico',autoD:'Osserva il bus senza inviare nulla: se il comando a filo usa una funzione non attiva, ti propone di abilitarla.',
  reset:'Azzera i rilevamenti',diag:'Registra i bit sconosciuti',diagD:'Scrive nella pagina di stato i frame del bus quando cambiano bit non ancora decodificati. Utile per scoprire nuove funzioni.',
  logout:'Esci',
  detected:'rilevata',notdet:'non rilevata',restarting:'Riavvio in corso…',saved:'Salvato',resetok:'Rilevamenti azzerati',
  notPaired:'Non abbinato',
  mWait:'In attesa del WiFi',mFail:'Matter non si è avviato: guarda la pagina di stato',mSafe:'Matter disattivato dopo errori ripetuti. Puoi riprovare o installare un altro firmware.',
  mPaired:'Abbinato',mOpenNow:'Abbinamento aperto ancora per ',min:' min',mOpen:'Aggiungi un altro sistema',mClose:'Chiudi abbinamento',mRetry:'Riprova ad avviare Matter',
  mScan:'Nell\'app (Casa, Google Home, Alexa, SmartThings, Home Assistant) scegli di aggiungere un dispositivo Matter e inquadra il QR o scrivi il codice. L\'app dirà che l\'accessorio non è certificato: è normale.',
  mType:'Tipo di dispositivo',mTypes:['Termostato','Condizionatore'],mTypeD:{thermostat:'Consigliato per Casa di Apple: termostato e ventola separati.',ac:'Consigliato per Alexa: un solo dispositivo, ventola compresa. In Casa di Apple, Auto diventa Freddo.'},
  mTypeC:'Cambiare tipo? L\'Atom si riavvia. Poi elimina l\'accessorio da ogni app e abbinalo di nuovo.',
  mCode:'Cambia codice di abbinamento',mUnpair:'Rimuovi tutti gli abbinamenti Matter',mConfirm:'Rimuovere tutti gli abbinamenti Matter? L\'accessorio andrà aggiunto di nuovo in ogni app. WiFi, programma e impostazioni restano.',
  dry:'Deumidificazione',dryD:'Aggiunge una presa nelle app. Riavvia l\'Atom. In Casa compare solo se la attivi prima dell\'abbinamento, e il nome va cambiato lì.',err:'Non riuscito, riprova',
  desc:{swing:'Oscillazione continua delle alette',louver:'Sposta le alette di un passo, come il tasto del comando a filo'}},
 en:{rst:"Restart the Atom",rstD:"The air conditioner stays as it is. The web app and the other apps are back in about 15 seconds.",rstC:"Restart the Atom?",n_gen:"General",n_wifi:"WiFi",n_matter:"Home and voice assistants",n_pass:"Password",n_upd:"Firmware update",n_stat:"Status and event log",n_adv:"Advanced settings",n_bus:"Connection to the air conditioner",n_feat:"Optional features",n_mopt:"Matter options",n_diag:"Diagnostics",d_gen:"Language, time and main page",d_pass:"For these pages and the hotspot",d_upd:"Installed version: ",d_stat:"To check that everything works",d_adv:"Delicate options, protected by password",d_bus:"Master/Slave role",d_feat:"Louvers and auto-detection",d_mopt:"Device type, outlets, pairings",d_diag:"Firmware crashes and unknown bits",lckD:"These options can stop the Atom from working properly or require a new pairing.",lckGo:"Open",lckN:"It is the same password as these pages. They stay open for 10 minutes on this device.",lckBad:"Wrong password",mHint:"Before pairing, choose the device type in Advanced settings › Matter options: changing it later requires a new pairing.",lckP:"Password",
  busOk:"Connected",busNo:"Not connected",rem:{master:"Wired remote detected: Master",slave:"Wired remote detected: Slave",none:"No wired remote detected"},busTip:{slave:"It needs a wired remote set as Master (DIP-Switch 1-2 OFF). If you have none, choose Master.",master:"Check the wires. If you have just changed the role, turn the power of the air conditioner off and on."},role:"Role of the Atom",roles:["Slave: with the wired remote","Master: no wired remote"],roleD:{slave:"Recommended if you have a wired remote: it stays the Master (DIP-Switch 1-2 OFF).",master:"If you only have the infrared remote. A wired remote, if any, must be set as Slave (DIP-Switch 1-2 ON). Not tested on a real unit yet."},two:"There are two Masters: set the Atom back to Slave.",roleC:{slave:"Switch to Slave? It needs a wired remote set as Master: without one, the Atom cannot control the air conditioner. The Atom restarts.",master:"Switch to Master? Do it only if you have no wired remote, or if it is set as Slave. The Atom restarts.",two:"Your wired remote is already the Master: two Masters disturb each other and the air conditioner may not respond. Switch to Master anyway? The Atom restarts."},
  main:"Main page",day:"Chart of today",dayD:"If you hide it, the History button stays and the data is still recorded. It applies to this device only.",cr:"Last firmware crash",crNo:"None recorded.",crYes:"Recorded",crGo:"Download the crash report",crNote:"The file helps to find the cause. It may contain private data, such as the WiFi password: do not publish it.",crErr:"Not available: try again",title:'Settings',region:'Language and time',lang:'Language',wifi:'Saved networks and hotspot',
  pass:'Password',passDef:'You are using the initial password, which is public: change it.',passCur:'Current password',passNew:'New password',passRep:'Repeat the new password',passGo:'Change password',
  passNote:'It is used for these pages and for the hotspot. Other devices will have to sign in again.',
  passOk:'Password changed',passWrong:'The current password is not correct',passDiff:'The two new passwords are different',passBad:'Use 8 to 63 characters, without accented letters',passErr:'Password not changed: try again',tz:'Time zone',tzNow:'Time on the Atom: ',tzNone:'Time not available yet: it needs internet.',tzOther:'Other',
  featNote:'Enable only the features your unit supports. Enabling or disabling a feature restarts the Atom (about 10 s).',
  auto:'Auto-detection',autoD:'Watches the bus without sending anything: if the wired remote uses a feature that is not enabled, you are offered to enable it.',
  reset:'Reset detections',diag:'Log unknown bits',diagD:'Writes bus frames to the status page when bits that are not decoded yet change. Useful to discover new features.',
  logout:'Log out',
  detected:'detected',notdet:'not detected',restarting:'Restarting…',saved:'Saved',resetok:'Detections reset',
  notPaired:'Not paired',
  mWait:'Waiting for WiFi',mFail:'Matter could not start: see the status page',mSafe:'Matter disabled after repeated errors. You can try again or install another firmware.',
  mPaired:'Paired',mOpenNow:'Pairing open for ',min:' more min',mOpen:'Add another system',mClose:'Close pairing',mRetry:'Try to start Matter again',
  mScan:'In the app (Home, Google Home, Alexa, SmartThings, Home Assistant) choose to add a Matter device and scan the QR code or type the code. The app will say that the accessory is not certified: this is normal.',
  mType:'Device type',mTypes:['Thermostat','Air conditioner'],mTypeD:{thermostat:'Recommended for Apple Home: separate thermostat and fan.',ac:'Recommended for Alexa: a single device, fan included. In Apple Home, Auto becomes Cool.'},
  mTypeC:'Change the type? The Atom restarts. Then remove the accessory from every app and pair it again.',
  mCode:'Change the pairing code',mUnpair:'Remove all Matter pairings',mConfirm:'Remove all Matter pairings? The accessory must be added again in every app. WiFi, schedule and settings are kept.',
  dry:'Dry',dryD:'Adds an outlet in the apps. Restarts the Atom. Apple Home shows it only if you turn it on before pairing, and the name is to be changed there.',err:'It did not work, try again',
  desc:{swing:'Continuous louver swing',louver:'Moves the louvers one step, like the button on the wired remote'}},
 es:{rst:"Reiniciar el Atom",rstD:"El aire acondicionado sigue como está. La web y las apps vuelven en unos 15 segundos.",rstC:"¿Reiniciar el Atom?",n_gen:"General",n_wifi:"WiFi",n_matter:"Casa y asistentes de voz",n_pass:"Contraseña",n_upd:"Actualizar firmware",n_stat:"Estado y registro de eventos",n_adv:"Ajustes avanzados",n_bus:"Conexión con el aire acondicionado",n_feat:"Funciones opcionales",n_mopt:"Opciones de Matter",n_diag:"Diagnóstico",d_gen:"Idioma, hora y página principal",d_pass:"De estas páginas y del punto de acceso",d_upd:"Versión instalada: ",d_stat:"Para comprobar que todo funciona",d_adv:"Opciones delicadas, protegidas con contraseña",d_bus:"Función Master/Slave",d_feat:"Lamas y detección automática",d_mopt:"Tipo de dispositivo, enchufes, enlaces",d_diag:"Fallos del firmware y bits desconocidos",lckD:"Aquí hay opciones que pueden interrumpir el funcionamiento o exigir un nuevo enlace.",lckGo:"Abrir",lckN:"Es la misma contraseña de estas páginas. Quedan abiertos 10 minutos en este dispositivo.",lckBad:"Contraseña incorrecta",mHint:"Antes de enlazar, elige el tipo de dispositivo en Ajustes avanzados › Opciones de Matter: cambiarlo después exige un nuevo enlace.",lckP:"Contraseña",
  busOk:"Conectado",busNo:"No conectado",rem:{master:"Mando con cable detectado: Master",slave:"Mando con cable detectado: Slave",none:"Ningún mando con cable detectado"},busTip:{slave:"Hace falta un mando con cable Master (DIP-Switch 1-2 en OFF). Si no tienes ninguno, elige Master.",master:"Revisa los cables. Si acabas de cambiar la función, corta y vuelve a dar corriente al aire acondicionado."},role:"Función del Atom",roles:["Slave: con el mando con cable","Master: sin mando con cable"],roleD:{slave:"Recomendado si tienes un mando con cable: sigue siendo el Master (DIP-Switch 1-2 en OFF).",master:"Si solo tienes el mando a distancia. Si hay un mando con cable, debe estar como Slave (DIP-Switch 1-2 en ON). Aún no probado en una unidad real."},two:"Hay dos Master: vuelve a poner el Atom como Slave.",roleC:{slave:"¿Cambiar a Slave? Hace falta un mando con cable Master: sin él, el Atom no puede controlar el aire acondicionado. El Atom se reinicia.",master:"¿Cambiar a Master? Hazlo solo si no tienes un mando con cable, o si está como Slave. El Atom se reinicia.",two:"Tu mando con cable ya es Master: dos Master se interfieren y el aire acondicionado puede no responder. ¿Cambiar a Master de todos modos? El Atom se reinicia."},
  main:"Página principal",day:"Gráfico de hoy",dayD:"Si lo ocultas, queda el botón Historial y los datos se siguen registrando. Vale solo para este dispositivo.",cr:"Último fallo del firmware",crNo:"Ninguno registrado.",crYes:"Registrado",crGo:"Descargar el diagnóstico",crNote:"El archivo ayuda a encontrar la causa. Puede contener datos privados, como la contraseña del WiFi: no lo publiques.",crErr:"No disponible: inténtalo de nuevo",title:'Ajustes',region:'Idioma y hora',lang:'Idioma',
  wifi:'Redes guardadas y punto de acceso',
  pass:'Contraseña',passDef:'Estás usando la contraseña inicial, que es pública: cámbiala.',passCur:'Contraseña actual',passNew:'Nueva contraseña',passRep:'Repite la nueva contraseña',passGo:'Cambiar contraseña',
  passNote:'Sirve para estas páginas y para el punto de acceso. Los demás dispositivos tendrán que entrar de nuevo.',
  passOk:'Contraseña cambiada',passWrong:'La contraseña actual no es correcta',passDiff:'Las dos contraseñas nuevas son distintas',passBad:'Usa de 8 a 63 caracteres, sin letras acentuadas',passErr:'Contraseña no cambiada: inténtalo de nuevo',tz:'Zona horaria',tzNow:'Hora del Atom: ',tzNone:'Hora aún no disponible: necesita internet.',tzOther:'Otra',
  featNote:'Activa solo las funciones que tu unidad admite. Activar o desactivar una función reinicia el Atom (unos 10 s).',
  auto:'Detección automática',autoD:'Observa el bus sin enviar nada: si el mando con cable usa una función no activa, te propone activarla.',
  reset:'Borrar las detecciones',diag:'Registrar bits desconocidos',diagD:'Escribe en la página de estado las tramas del bus cuando cambian bits aún sin descifrar. Útil para descubrir nuevas funciones.',
  logout:'Cerrar sesión',
  detected:'detectada',notdet:'no detectada',restarting:'Reiniciando…',saved:'Guardado',resetok:'Detecciones borradas',
  notPaired:'No enlazado',
  mWait:'Esperando el WiFi',mFail:'Matter no se ha iniciado: mira la página de estado',mSafe:'Matter desactivado tras errores repetidos. Puedes reintentar o instalar otro firmware.',
  mPaired:'Enlazado',mOpenNow:'Enlace abierto durante ',min:' min más',mOpen:'Añadir otro sistema',mClose:'Cerrar el enlace',mRetry:'Volver a iniciar Matter',
  mScan:'En la app (Casa, Google Home, Alexa, SmartThings, Home Assistant) elige añadir un dispositivo Matter y escanea el código QR o escribe el código. La app dirá que el accesorio no está certificado: es normal.',
  mType:'Tipo de dispositivo',mTypes:['Termostato','Aire acondicionado'],mTypeD:{thermostat:'Recomendado para Casa de Apple: termostato y ventilador separados.',ac:'Recomendado para Alexa: un solo dispositivo, ventilador incluido. En Casa de Apple, Auto pasa a Frío.'},
  mTypeC:'¿Cambiar el tipo? El Atom se reinicia. Después elimina el accesorio de cada app y enlázalo de nuevo.',
  mCode:'Cambiar el código de enlace',mUnpair:'Eliminar todos los enlaces Matter',mConfirm:'¿Eliminar todos los enlaces Matter? Habrá que añadir de nuevo el accesorio en cada app. WiFi, programa y ajustes se conservan.',
  dry:'Deshumidificación',dryD:'Añade un enchufe en las apps. Reinicia el Atom. En Casa solo aparece si lo activas antes de enlazar, y el nombre se cambia allí.',err:'No ha funcionado, inténtalo de nuevo',
  desc:{swing:'Oscilación continua de las lamas',louver:'Mueve las lamas un paso, como el botón del mando con cable'}},
 de:{rst:"Atom neu starten",rstD:"Die Klimaanlage bleibt, wie sie ist. Web-App und Apps sind nach etwa 15 Sekunden wieder da.",rstC:"Atom neu starten?",n_gen:"Allgemein",n_wifi:"WLAN",n_matter:"Smart Home und Sprachassistenten",n_pass:"Passwort",n_upd:"Firmware aktualisieren",n_stat:"Status und Ereignisprotokoll",n_adv:"Erweiterte Einstellungen",n_bus:"Verbindung zur Klimaanlage",n_feat:"Optionale Funktionen",n_mopt:"Matter-Optionen",n_diag:"Diagnose",d_gen:"Sprache, Uhrzeit und Hauptseite",d_pass:"Für diese Seiten und den Hotspot",d_upd:"Installierte Version: ",d_stat:"Zum Prüfen, ob alles funktioniert",d_adv:"Heikle Optionen, mit Passwort geschützt",d_bus:"Master/Slave-Rolle",d_feat:"Lamellen und automatische Erkennung",d_mopt:"Gerätetyp, Steckdosen, Kopplungen",d_diag:"Firmware-Abstürze und unbekannte Bits",lckD:"Diese Optionen können den Betrieb unterbrechen oder eine neue Kopplung erfordern.",lckGo:"Öffnen",lckN:"Es ist dasselbe Passwort wie für diese Seiten. Sie bleiben auf diesem Gerät 10 Minuten offen.",lckBad:"Falsches Passwort",mHint:"Wähle vor dem Koppeln den Gerätetyp unter Erweiterte Einstellungen › Matter-Optionen: Eine spätere Änderung erfordert eine neue Kopplung.",lckP:"Passwort",
  busOk:"Verbunden",busNo:"Nicht verbunden",rem:{master:"Kabelfernbedienung erkannt: Master",slave:"Kabelfernbedienung erkannt: Slave",none:"Keine Kabelfernbedienung erkannt"},busTip:{slave:"Dafür ist eine Kabelfernbedienung als Master nötig (DIP-Switch 1-2 auf OFF). Wenn du keine hast, wähle Master.",master:"Prüfe die Kabel. Wenn du die Rolle gerade geändert hast, schalte den Strom der Klimaanlage aus und wieder ein."},role:"Rolle des Atom",roles:["Slave: mit Kabelfernbedienung","Master: ohne Kabelfernbedienung"],roleD:{slave:"Empfohlen mit Kabelfernbedienung: Sie bleibt der Master (DIP-Switch 1-2 auf OFF).",master:"Wenn du nur die Infrarot-Fernbedienung hast. Eine Kabelfernbedienung muss als Slave eingestellt sein (DIP-Switch 1-2 auf ON). Noch nicht an einem echten Gerät getestet."},two:"Es gibt zwei Master: Stelle den Atom wieder auf Slave.",roleC:{slave:"Zu Slave wechseln? Dafür ist eine Kabelfernbedienung als Master nötig: Ohne sie kann der Atom die Klimaanlage nicht steuern. Der Atom startet neu.",master:"Zu Master wechseln? Nur ohne Kabelfernbedienung, oder wenn sie als Slave eingestellt ist. Der Atom startet neu.",two:"Deine Kabelfernbedienung ist schon der Master: Zwei Master stören sich und die Klimaanlage reagiert vielleicht nicht. Trotzdem zu Master wechseln? Der Atom startet neu."},
  main:"Hauptseite",day:"Diagramm von heute",dayD:"Wenn du es ausblendest, bleibt die Taste Verlauf und die Daten werden weiter aufgezeichnet. Gilt nur für dieses Gerät.",cr:"Letzter Firmware-Absturz",crNo:"Keiner aufgezeichnet.",crYes:"Aufgezeichnet",crGo:"Diagnose herunterladen",crNote:"Die Datei hilft, die Ursache zu finden. Sie kann private Daten wie das WLAN-Passwort enthalten: Veröffentliche sie nicht.",crErr:"Nicht verfügbar: versuche es erneut",title:'Einstellungen',region:'Sprache und Uhrzeit',lang:'Sprache',
  wifi:'Gespeicherte Netzwerke und Hotspot',
  pass:'Passwort',passDef:'Du verwendest das öffentlich bekannte Startpasswort: Ändere es.',passCur:'Aktuelles Passwort',passNew:'Neues Passwort',passRep:'Neues Passwort wiederholen',passGo:'Passwort ändern',
  passNote:'Gilt für diese Seiten und für den Hotspot. Andere Geräte müssen sich neu anmelden.',
  passOk:'Passwort geändert',passWrong:'Das aktuelle Passwort ist nicht richtig',passDiff:'Die beiden neuen Passwörter sind verschieden',passBad:'Verwende 8 bis 63 Zeichen, ohne Umlaute oder Akzente',passErr:'Passwort nicht geändert: versuche es erneut',tz:'Zeitzone',tzNow:'Uhrzeit des Atom: ',tzNone:'Uhrzeit noch nicht verfügbar: Internet nötig.',tzOther:'Andere',
  featNote:'Aktiviere nur Funktionen, die dein Gerät unterstützt. Beim Ein- oder Ausschalten einer Funktion startet der Atom neu (etwa 10 s).',
  auto:'Automatische Erkennung',autoD:'Beobachtet den Bus, ohne etwas zu senden: Nutzt die Kabelfernbedienung eine nicht aktivierte Funktion, wird sie dir vorgeschlagen.',
  reset:'Erkennungen zurücksetzen',diag:'Unbekannte Bits protokollieren',diagD:'Schreibt Bus-Frames auf die Statusseite, wenn sich noch nicht entschlüsselte Bits ändern. Hilft, neue Funktionen zu finden.',
  logout:'Abmelden',
  detected:'erkannt',notdet:'nicht erkannt',restarting:'Neustart läuft…',saved:'Gesichert',resetok:'Erkennungen zurückgesetzt',
  notPaired:'Nicht gekoppelt',
  mWait:'Wartet auf WLAN',mFail:'Matter konnte nicht starten: siehe Statusseite',mSafe:'Matter nach wiederholten Fehlern deaktiviert. Du kannst es erneut versuchen oder eine andere Firmware installieren.',
  mPaired:'Gekoppelt',mOpenNow:'Kopplung noch offen für ',min:' min',mOpen:'Weiteres System hinzufügen',mClose:'Kopplung schließen',mRetry:'Matter erneut starten',
  mScan:'Wähle in der App (Home, Google Home, Alexa, SmartThings, Home Assistant) ein Matter-Gerät hinzuzufügen und scanne den QR-Code oder gib den Code ein. Die App meldet, dass das Gerät nicht zertifiziert ist: Das ist normal.',
  mType:'Gerätetyp',mTypes:['Thermostat','Klimaanlage'],mTypeD:{thermostat:'Empfohlen für Apple Home: Thermostat und Lüfter getrennt.',ac:'Empfohlen für Alexa: ein einziges Gerät, mit Lüfter. In Apple Home wird aus Auto Kühlen.'},
  mTypeC:'Typ ändern? Der Atom startet neu. Entferne danach das Gerät aus jeder App und kopple es erneut.',
  mCode:'Kopplungscode ändern',mUnpair:'Alle Matter-Kopplungen entfernen',mConfirm:'Alle Matter-Kopplungen entfernen? Das Gerät muss in jeder App neu hinzugefügt werden. WLAN, Zeitplan und Einstellungen bleiben erhalten.',
  dry:'Entfeuchten',dryD:'Fügt in den Apps eine Steckdose hinzu. Startet den Atom neu. In Home erscheint sie nur, wenn du sie vor dem Koppeln aktivierst, und der Name wird dort geändert.',err:'Fehlgeschlagen, versuche es erneut',
  desc:{swing:'Lamellen schwenken dauerhaft',louver:'Bewegt die Lamellen einen Schritt, wie die Taste der Kabelfernbedienung'}},
 fr:{rst:"Redémarrer l'Atom",rstD:"Le climatiseur reste tel quel. La page web et les apps reviennent après environ 15 secondes.",rstC:"Redémarrer l'Atom ?",n_gen:"Général",n_wifi:"Wi-Fi",n_matter:"Maison et assistants vocaux",n_pass:"Mot de passe",n_upd:"Mise à jour du firmware",n_stat:"État et journal",n_adv:"Réglages avancés",n_bus:"Connexion au climatiseur",n_feat:"Fonctions optionnelles",n_mopt:"Options Matter",n_diag:"Diagnostic",d_gen:"Langue, heure et page principale",d_pass:"De ces pages et du point d'accès",d_upd:"Version installée : ",d_stat:"Pour vérifier que tout fonctionne",d_adv:"Options délicates, protégées par mot de passe",d_bus:"Rôle Master/Slave",d_feat:"Volets et détection automatique",d_mopt:"Type d'appareil, prises, jumelages",d_diag:"Plantages du firmware et bits inconnus",lckD:"Ces options peuvent interrompre le fonctionnement ou exiger un nouveau jumelage.",lckGo:"Ouvrir",lckN:"C'est le même mot de passe que pour ces pages. Ils restent ouverts 10 minutes sur cet appareil.",lckBad:"Mot de passe incorrect",mHint:"Avant le jumelage, choisissez le type d'appareil dans Réglages avancés › Options Matter : le changer ensuite exige un nouveau jumelage.",lckP:"Mot de passe",
  busOk:"Connecté",busNo:"Non connecté",rem:{master:"Télécommande filaire détectée : Master",slave:"Télécommande filaire détectée : Slave",none:"Aucune télécommande filaire détectée"},busTip:{slave:"Il faut une télécommande filaire Master (DIP-Switch 1-2 sur OFF). Si vous n'en avez pas, choisissez Master.",master:"Vérifiez les fils. Si vous venez de changer le rôle, coupez puis rétablissez le courant du climatiseur."},role:"Rôle de l'Atom",roles:["Slave : avec commande filaire","Master : sans commande filaire"],roleD:{slave:"Conseillé si vous avez une télécommande filaire : elle reste le Master (DIP-Switch 1-2 sur OFF).",master:"Si vous n'avez que la télécommande infrarouge. Une télécommande filaire doit être réglée comme Slave (DIP-Switch 1-2 sur ON). Pas encore testé sur une unité réelle."},two:"Il y a deux Masters : remettez l'Atom en Slave.",roleC:{slave:"Passer en Slave ? Il faut une télécommande filaire Master : sans elle, l'Atom ne peut pas commander le climatiseur. L'Atom redémarre.",master:"Passer en Master ? Seulement si vous n'avez pas de télécommande filaire, ou si elle est réglée comme Slave. L'Atom redémarre.",two:"Votre télécommande filaire est déjà Master : deux Masters se perturbent et le climatiseur peut ne pas répondre. Passer quand même en Master ? L'Atom redémarre."},
  main:"Page principale",day:"Graphique du jour",dayD:"Si vous le masquez, le bouton Historique reste et les données sont toujours enregistrées. Valable pour cet appareil seulement.",cr:"Dernier plantage du firmware",crNo:"Aucun enregistré.",crYes:"Enregistré",crGo:"Télécharger le diagnostic",crNote:"Le fichier aide à trouver la cause. Il peut contenir des données privées, comme le mot de passe Wi-Fi : ne le publiez pas.",crErr:"Indisponible : réessayez",title:"Réglages",region:"Langue et heure",lang:"Langue",
  wifi:"Réseaux enregistrés et point d'accès",
  pass:"Mot de passe",passDef:"Vous utilisez le mot de passe initial, qui est public : changez-le.",passCur:"Mot de passe actuel",passNew:"Nouveau mot de passe",passRep:"Répétez le nouveau mot de passe",passGo:"Changer le mot de passe",
  passNote:"Il sert pour ces pages et pour le point d'accès. Les autres appareils devront se reconnecter.",
  passOk:"Mot de passe changé",passWrong:"Le mot de passe actuel est incorrect",passDiff:"Les deux nouveaux mots de passe sont différents",passBad:"Utilisez de 8 à 63 caractères, sans lettres accentuées",passErr:"Mot de passe non changé : réessayez",tz:"Fuseau horaire",tzNow:"Heure de l'Atom : ",tzNone:"Heure pas encore disponible : internet est nécessaire.",tzOther:"Autre",
  featNote:"Activez seulement les fonctions prises en charge par votre unité. Activer ou désactiver une fonction redémarre l'Atom (environ 10 s).",
  auto:"Détection automatique",autoD:"Observe le bus sans rien envoyer : si la télécommande filaire utilise une fonction inactive, il vous est proposé de l'activer.",
  reset:"Effacer les détections",diag:"Enregistrer les bits inconnus",diagD:"Écrit dans la page d'état les trames du bus quand des bits pas encore décodés changent. Utile pour découvrir de nouvelles fonctions.",
  logout:"Se déconnecter",
  detected:"détectée",notdet:"non détectée",restarting:"Redémarrage…",saved:"Enregistré",resetok:"Détections effacées",
  notPaired:"Non jumelé",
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
function say(t){$('msg').textContent=t;setTimeout(()=>{if($('msg').textContent==t)$('msg').textContent=''},3000)}
async function post(u,p){const r=await fetch(u,{method:'POST',body:new URLSearchParams(p)});
 if(r.status==401){location='/login?r=/settings';return{}}if(r.status==403){location.reload();return{}}return r.json()}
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
let st=null,pm=null;
// ---- menu and views ----
const ADV=['adv','bus','feat','mopt','diag'];
['gen','stat','adv','bus','feat','mopt','diag'].forEach(k=>$('d_'+k).textContent=TX['d_'+k]);
$('d_wifi').textContent=TX.wifi;$('ap').placeholder=$('ap').ariaLabel=TX.lckP;
function show(){const h=location.hash.slice(1),a=ADV.includes(h),v=a&&!(st&&st.adv)?st?'lock':'-':TX['n_'+h]?h:'';
 document.querySelectorAll('[data-p]').forEach(e=>e.classList.toggle('hide',e.dataset.p!=v));
 document.querySelector('h1').textContent=!a&&!v?TX.title:TX['n_'+(v=='lock'?'adv':h)];
 $('back').href=!a&&!v?'/':a&&h!='adv'&&v!='lock'?'#adv':'#'}
addEventListener('hashchange',()=>{show();scrollTo(0,0)});show();
function render(){
 show();$('d_pass').textContent=st.defpass?TX.passDef:TX.d_pass;$('d_pass').classList.toggle('warn',st.defpass);
 if(![...$('tz').options].some(o=>o.value==st.tz))$('tz').add(new Option(TX.tzOther+' ('+st.tz+')',st.tz));
 $('tz').value=st.tz;
 const ck=st.clock;$('tzNow').textContent=ck.ok?TX.tzNow+String(Math.floor(ck.min/60)).padStart(2,'0')+':'+String(ck.min%60).padStart(2,'0'):TX.tzNone;
 $('defpass').classList.toggle('hide',!st.defpass);
 $('today').classList.toggle('on',st.today);$('autodet').classList.toggle('on',st.autodet);$('diag').classList.toggle('on',st.diag);
 const cr=st.crash;$('crB').classList.toggle('hide',!cr);
 $('crD').textContent=cr?TX.crYes+(cr.time?' '+new Date(cr.time*1000).toLocaleString(LANG,{dateStyle:'medium',timeStyle:'short'}):'')+' · '+Math.ceil(cr.size/1024)+' KB':TX.crNo;
 const bs=st.bus,two=bs.role=='master'&&bs.remote=='master';
 $('bdot').className='dot '+(st.bound&&!two?'ok':'no');$('bstat').textContent=st.bound?TX.busOk:TX.busNo;
 $('bsub').textContent=TX.rem[bs.remote||'none']+'. '+(two?TX.two:st.bound?'':TX.busTip[bs.role]);
 [...$('bRole').options].forEach((o,i)=>o.textContent=TX.roles[i]);
 if(document.activeElement!=$('bRole'))$('bRole').value=bs.role;
 $('bRoleD').textContent=TX.roleD[bs.role];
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
$('bRole').onchange=()=>{const r=$('bRole').value;$('bRole').blur();
 if(!confirm(TX.roleC[r=='master'&&st.bus.remote=='master'?'two':r])){$('bRole').value=st.bus.role;return}
 $('msg').textContent=TX.restarting;$('bRole').disabled=true;post('/api/settings',{role:r});setTimeout(()=>location.reload(),12000)};
$('today').onclick=async()=>{st.today=!st.today;render();await post('/api/settings',{today:st.today?1:0});say(TX.saved)};
$('autodet').onclick=async()=>{st.autodet=!st.autodet;render();await post('/api/settings',{autodet:st.autodet?1:0});say(TX.saved)};
$('diag').onclick=async()=>{st.diag=!st.diag;render();await post('/api/settings',{diag:st.diag?1:0});say(TX.saved)};
function saveFile(name,blob){const a=document.createElement('a');a.href=URL.createObjectURL(blob);a.download=name;a.click();setTimeout(()=>URL.revokeObjectURL(a.href),60000)}
$('crG').onclick=async()=>{$('crG').disabled=true;
 try{const r=await fetch('/api/crash',{cache:'no-store'});if(r.status==401){location='/login?r=/settings';return}if(!r.ok)throw 0;
  saveFile('fuji-atom-crash'+(st.crash.time?'-'+new Date(st.crash.time*1000).toISOString().slice(0,10):'')+'.bin',await r.blob())}
 catch(e){say(TX.crErr)}
 $('crG').disabled=false};
$('rst').onclick=async()=>{if(!confirm(TX.rstC))return;
 $('rst').disabled=true;$('msg').textContent=TX.restarting;post('/api/restart',{});setTimeout(()=>{location='/settings'},15000)};
$('reset').onclick=async()=>{await post('/api/settings',{reset:1});say(TX.resetok);load()};

const fmt=c=>c?c.slice(0,3)+'-'+c.slice(3,5)+'-'+c.slice(5):'';
async function loadPair(){
 const r=await fetch('/api/pairing',{cache:'no-store'});if(r.status==401){location='/login?r=/settings';return}
 const p=await r.json();
 loadMatter(p)}
function loadMatter(p){
 const on=p.state=='on';pm=p;
 $('hdot').className='dot '+(p.paired?'ok':'no');
 $('hstat').textContent=on?(p.paired?TX.mPaired:TX.notPaired):{wait:TX.mWait,fail:TX.mFail,safe:TX.mSafe}[p.state];
 $('hsub').textContent=p.systems.join(' · ');$('d_matter').textContent=[$('hstat').textContent,...p.systems].join(' · ');
 const open=on&&p.window>0;
 $('pairBox').classList.toggle('hide',!open);$('qr').classList.toggle('hide',!open);
 if(open&&$('qr').dataset.p!=p.payload){$('qr').dataset.p=p.payload;$('qr').src='/api/qr.svg?'+Date.now()}
 $('code').textContent=p.code.slice(0,4)+'-'+p.code.slice(4,7)+'-'+p.code.slice(7);
 $('pairNote').textContent=TX.mScan+' '+TX.mOpenNow+Math.ceil(p.window/60)+TX.min+'.';
 $('mOpen').classList.toggle('hide',p.state=='wait'||(on&&!p.paired));
 $('mOpen').textContent=!on?TX.mRetry:open?TX.mClose:TX.mOpen;
 $('mCode').classList.toggle('hide',!open);
 $('mHint').classList.toggle('hide',p.paired);
 $('unpair').classList.toggle('hide',!on||!p.paired);
 if(document.activeElement!=$('mType'))$('mType').value=p.type;
 $('mTypeD').textContent=TX.mTypeD[p.type];
 [...$('mType').options].forEach((o,i)=>o.textContent=TX.mTypes[i]);
 $('mDry').classList.toggle('on',p.dry);$('mEco').classList.toggle('on',p.eco);
}
async function mPost(a,restart){
 const r=await fetch('/api/pairing',{method:'POST',body:new URLSearchParams(a)});
 if(r.status==403){location.reload();return}if(!r.ok){say(TX.err);return}
 if(restart){$('msg').textContent=TX.restarting;setTimeout(()=>location.reload(),15000)}else{say(TX.saved);loadPair()}}
$('mOpen').onclick=()=>pm.state!='on'?mPost({retry:1},1):mPost({open:pm.window>0?0:1});
$('mCode').onclick=()=>mPost({newcode:1});
$('mType').onchange=()=>{const t=$('mType').value;$('mType').blur();
 if(pm.paired&&!confirm(TX.mTypeC)){$('mType').value=pm.type;return}
 mPost({type:t},1)};
$('mDry').onclick=()=>mPost({dry:pm.dry?0:1},1);
$('mEco').onclick=()=>mPost({eco:pm.eco?0:1},1);
$('unpair').onclick=()=>{if(pm&&confirm(TX.mConfirm))mPost({unpair:1},1)};
$('af').onsubmit=async e=>{e.preventDefault();$('amsg').textContent='';$('ago').disabled=true;
 try{const r=await fetch('/api/advanced',{method:'POST',body:new URLSearchParams({p:$('ap').value})});
  if(r.status==401){location='/login?r=/settings';return}
  if(r.ok){$('af').reset();$('ap').blur();await load();scrollTo(0,0)}else $('amsg').textContent=r.status==403?TX.lckBad:TX.err}
 catch(x){$('amsg').textContent=TX.err}
 $('ago').disabled=false};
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
