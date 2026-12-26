"""PlatformIO pre-build script.

Writes web_pages_gz.h: the pages of include/web_pages.h, compressed. The browser
unpacks and keeps them, so the firmware cannot replace the placeholders: version and
names are written here, the language comes from a cookie.
"""
import gzip
import hashlib
import json
import os
import re

Import("env")  # noqa: F821  (given by PlatformIO)

src = os.path.join(env.subst("$PROJECT_DIR"), "include", "web_pages.h")  # noqa: F821
out_dir = os.path.join(env.subst("$BUILD_DIR"), "generated")  # noqa: F821
out = os.path.join(out_dir, "web_pages_gz.h")

text = open(src, encoding="utf-8").read()
RAW = r'R"(?P<tag>\w*)\((?P<text>.*?)\)(?P=tag)"'
parts = {m["name"]: m["text"] for m in re.finditer(r"#define (?P<name>WEB_\w+) " + RAW, text, re.S)}
define = {k: v for k, v in re.findall(r"#define (TEMP_M\w+)\s+(\d+)", open(
    os.path.join(os.path.dirname(src), "config.h"), encoding="utf-8").read())}

main = open(os.path.join(env.subst("$PROJECT_DIR"), "src", "main.cpp"), encoding="utf-8").read()  # noqa: F821
# main.cpp has the version of the Matter build first, then the one of the HomeKit build
matter = "USE_MATTER" in str(env.GetProjectOption("build_flags", ""))  # noqa: F821
version = re.findall(r'#define FW_VERSION "([^"]+)"', main)[0 if matter else 1]
langs = re.findall(r'"(\w+)"', re.search(r"LANG_CODES\[L_COUNT\] = \{(.*?)\}", main)[1])


def names(table):
    values = re.findall(r'"([^"]+)"', re.search(r"Names %s = \{(.*?)\}" % table, main)[1])
    if len(values) != len(langs):
        raise SystemExit("gen_pages.py: %s: one name for each language is needed" % table)
    return json.dumps(dict(zip(langs, values)), ensure_ascii=False)


# PL language, PN and PA names, PV version. The browser keeps the pages, so the language comes
# from the cookie fa_c=<language>.<build>, which the firmware also renews with the API answers:
# if it no longer matches this page (new firmware or language), the page is loaded again.
# Without cookies (WiFi page in the hotspot window of a phone) it comes from ?l=<language>.
PAGE_JS = (
    "const PB='%BUILD%',PK=()=>(document.cookie.match(/(?:^|; )fa_c=(\\w+\\.\\w+)/)||[])[1],"
    "PNS=" + names("ACC_NAME") + ",PAS=" + names("APP_NAME") + ","
    "PQ=(PK()||new URLSearchParams(location.search).get('l')||'').split('.')[0],PL=PNS[PQ]?PQ:'en',PN=PNS[PL],PA=PAS[PL],PV='" + version + "';"
    "document.documentElement.lang=PL;document.title=PA;"
    "document.querySelector('meta[name=apple-mobile-web-app-title]').content=PA;"
    "document.addEventListener('DOMContentLoaded',()=>document.querySelectorAll('[data-v]')"
    ".forEach(e=>e.textContent=e.dataset.v=='name'?PN:PV));"
    "{const f=window.fetch;window.fetch=async(...a)=>{const r=await f(...a),k=PK();"
    "if(k==PL+'.'+PB)sessionStorage.removeItem('fa_r');"
    "else if(k&&sessionStorage.getItem('fa_r')!=k){sessionStorage.setItem('fa_r',k);location.reload()}"
    "return r}}"
)

pages = {}
total = 0
for name, body in re.findall(r"static const char (\w+)\[\] = (.*?\)HTML\");", text, re.S):
    html = ""
    for tok in re.finditer(RAW + r"|(?P<macro>WEB_\w+)", body, re.S):
        html += parts[tok["macro"]] if tok["macro"] else tok["text"]
    html = html.replace("<title>%APP%</title>", '<title>Fuji-Atom</title><script>' + PAGE_JS + '</script>')
    html = html.replace('content="%APP%"', 'content=""').replace("'%LANG%'", "PL")
    html = html.replace("%TMIN%", define["TEMP_MIN"]).replace("%TMAX%", define["TEMP_MAX"])
    html = html.replace("%NAME%", '<span data-v="name"></span>').replace("%VER%", '<span data-v="ver"></span>')
    left = re.findall(r"%(?!BUILD%)[A-Z]+%", html)
    if left or not html.rstrip().endswith("</html>"):
        raise SystemExit("gen_pages.py: %s: unexpected content %s" % (name, left))
    pages[name] = html

build = hashlib.sha256("".join(pages.values()).encode("utf-8")).hexdigest()[:8]
lines = [
    "#pragma once",
    "// Written by tools/gen_pages.py from include/web_pages.h: do not edit",
    "#include <stddef.h>",
    "#include <stdint.h>",
    '#define PAGES_BUILD "%s"' % build,
    "struct GzPage { const uint8_t *data; size_t len; };",
]
for name, html in pages.items():
    data = gzip.compress(html.replace("%BUILD%", build).encode("utf-8"), 9, mtime=0)
    total += len(data)
    lines.append("static const uint8_t %s_GZ[] = {%s};" % (name, ",".join(map(str, data))))
    lines.append("static const GzPage %s = {%s_GZ, sizeof(%s_GZ)};" % (name, name, name))

os.makedirs(out_dir, exist_ok=True)
new = "\n".join(lines) + "\n"
if not os.path.exists(out) or open(out, encoding="utf-8").read() != new:
    open(out, "w", encoding="utf-8").write(new)
print("Web pages: %d bytes compressed" % total)
env.Append(CPPPATH=[out_dir])  # noqa: F821
