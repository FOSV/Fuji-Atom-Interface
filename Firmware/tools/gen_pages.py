"""PlatformIO pre-build script of the Matter build.

Writes web_pages_gz.h: the pages of include/web_pages.h, compressed. The browser
unpacks them, so the firmware cannot replace the placeholders: the values come
from /page.js, which the firmware writes at every request.
"""
import gzip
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

page_js = (
    "document.documentElement.lang=PL;document.title=PA;"
    "document.querySelector('meta[name=apple-mobile-web-app-title]').content=PA;"
    "document.addEventListener('DOMContentLoaded',()=>document.querySelectorAll('[data-v]')"
    ".forEach(e=>e.textContent=e.dataset.v=='name'?PN:PV));"
)

lines = [
    "#pragma once",
    "// Written by tools/gen_pages.py from include/web_pages.h: do not edit",
    "#include <stddef.h>",
    "#include <stdint.h>",
    "struct GzPage { const uint8_t *data; size_t len; };",
    'static const char PAGE_JS[] = R"JS(' + page_js + ')JS";',
]
total = 0
for name, body in re.findall(r"static const char (\w+)\[\] = (.*?\)HTML\");", text, re.S):
    html = ""
    for tok in re.finditer(RAW + r"|(?P<macro>WEB_\w+)", body, re.S):
        html += parts[tok["macro"]] if tok["macro"] else tok["text"]
    html = html.replace("<title>%APP%</title>", '<title>Fuji-Atom</title><script src="/page.js"></script>')
    html = html.replace('content="%APP%"', 'content=""').replace("'%LANG%'", "PL")
    html = html.replace("%TMIN%", define["TEMP_MIN"]).replace("%TMAX%", define["TEMP_MAX"])
    html = html.replace("%NAME%", '<span data-v="name"></span>').replace("%VER%", '<span data-v="ver"></span>')
    left = re.findall(r"%[A-Z]+%", html)
    if left or not html.rstrip().endswith("</html>"):
        raise SystemExit("gen_pages.py: %s: unexpected content %s" % (name, left))
    data = gzip.compress(html.encode("utf-8"), 9, mtime=0)
    total += len(data)
    lines.append("static const uint8_t %s_GZ[] = {%s};" % (name, ",".join(map(str, data))))
    lines.append("static const GzPage %s = {%s_GZ, sizeof(%s_GZ)};" % (name, name, name))

os.makedirs(out_dir, exist_ok=True)
new = "\n".join(lines) + "\n"
if not os.path.exists(out) or open(out, encoding="utf-8").read() != new:
    open(out, "w", encoding="utf-8").write(new)
print("Web pages: %d bytes compressed" % total)
env.Append(CPPPATH=[out_dir])  # noqa: F821
