#pragma once
// ------------------------------------------------------------------
// Status page (/status), in English only. It looks like the pages of web_pages.h, but
// the firmware writes the rows itself: they can be read also when scripts do not run.
// The script is only for "Copy log". The page is served over HTTP, where browsers do
// not offer navigator.clipboard: execCommand works.
// ------------------------------------------------------------------

static const char STATUS_HEAD[] = R"HTML(<!DOCTYPE html><html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<meta name="format-detection" content="telephone=no"><title>Status</title><style>
:root{color-scheme:light dark;--bg:#e6edf1;--card:#f8fafb;--tx:#33393c;--tx2:#667479;--line:#dce4e8;--fill:#e9eff2;--ac:#4f7568;--red:#b8382b;--sh:0 1px 2px rgba(40,60,70,.06),0 4px 14px rgba(40,60,70,.06)}
@media(prefers-color-scheme:dark){:root{--bg:#101517;--card:#1b2225;--tx:#e6ecee;--tx2:#98a6ab;--line:#2d373b;--fill:#283135;--ac:#8dbcad;--red:#ff8476;--sh:none}}
*{box-sizing:border-box;touch-action:manipulation}
body{font:15px/1.35 ui-rounded,"SF Pro Rounded",Montserrat,Nunito,system-ui,-apple-system,"Segoe UI",Roboto,sans-serif;background:var(--bg);color:var(--tx);margin:0;padding:0 14px calc(16px + env(safe-area-inset-bottom))}
header{position:sticky;top:0;max-width:460px;margin:auto;display:flex;align-items:center;gap:12px;background:var(--bg);padding:calc(8px + env(safe-area-inset-top)) 4px 8px}
h1{flex:1;font-size:20px;margin:0}
header a,.card{background:var(--card);box-shadow:var(--sh)}
header a{width:46px;height:46px;border-radius:16px;color:var(--tx);display:grid;place-items:center}
svg{width:24px;fill:none;stroke:currentColor;stroke-width:1.8;stroke-linecap:round;stroke-linejoin:round}
.card{max-width:460px;margin:0 auto 12px;border-radius:22px;padding:18px 18px 8px}
h2{font-size:14px;font-weight:600;color:var(--tx2);margin:0 0 6px}
table{width:100%;border-collapse:collapse}
td{padding:9px 0;border-top:1px solid var(--line);vertical-align:top;overflow-wrap:anywhere}
tr:first-child td{border:0}
td+td{padding-left:14px;text-align:right}
td b{color:var(--red)}
.log td{font-size:14px;padding:7px 0}
.log td:first-child{white-space:nowrap;color:var(--tx2);font-variant-numeric:tabular-nums}
.log td+td{text-align:left;width:99%;padding-left:12px}
button{width:100%;border:0;border-radius:14px;min-height:46px;font:inherit;background:var(--fill);color:var(--ac);margin:4px 0 6px}
:focus-visible{outline:2px solid var(--ac);outline-offset:2px}
</style></head><body><header><a href="/settings" aria-label="Back"><svg viewBox="0 0 24 24"><path d="M19 12H5M11 6l-6 6 6 6"/></svg></a><h1>Status</h1><a href="/status" aria-label="Refresh"><svg viewBox="0 0 24 24"><path d="M4.6 10.5A7.6 7.6 0 0 1 18.5 8M19.4 13.5A7.6 7.6 0 0 1 5.5 16M18.9 4v4.2h-4.2M5.1 20v-4.2h4.2"/></svg></a></header>
<div class="card"><h2>Fuji-Atom )HTML" FW_VERSION R"HTML(</h2><table>)HTML";

// Between the rows of the Atom and those of the air conditioner
static const char STATUS_AC[] = R"HTML(</table></div>
<div class="card"><h2>Air conditioner</h2><table>)HTML";

static const char STATUS_LOG[] = R"HTML(</table></div>
<div class="card log"><h2>Event log</h2><button id="c">Copy log</button><table id="l">)HTML";

static const char STATUS_END[] = R"HTML(</table></div>
<script>c.onclick=()=>{const t=document.createElement('textarea');t.value=[...l.rows].map(r=>r.cells[0].textContent+'  '+r.cells[1].textContent).join('\n');t.readOnly=true;t.style.cssText='position:fixed;top:0;opacity:0;font-size:16px';document.body.append(t);t.select();t.setSelectionRange(0,1e5);let k;try{k=document.execCommand('copy')}catch(e){}t.remove();c.textContent=k?'Copied':'Copy failed: select the lines by hand';setTimeout(()=>c.textContent='Copy log',2500)}</script></body></html>)HTML";
