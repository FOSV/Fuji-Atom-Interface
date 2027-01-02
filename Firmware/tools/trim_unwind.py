"""PlatformIO script, run after the framework has set its own linker options.

The C++ exception tables (.eh_frame) of the precompiled libraries take about 300 KB, but
the only "catch" in the firmware is the one of new(std::nothrow) in libstdc++. This
writes a copy of the linker script that keeps the tables of libstdc++ and libgcc only.
An exception that nobody catches still ends in a restart, as before.
"""
import os

Import("env")  # noqa: F821

# the one that the linker would take: it is not in the same folder for every chip
paths = [os.path.join(env.subst(str(d)), "sections.ld") for d in env["LIBPATH"]]  # noqa: F821
text = open(next(p for p in paths if os.path.exists(p)), encoding="utf-8").read()


def replace(old, new):
    global text
    if text.count(old) != 1:
        raise SystemExit("trim_unwind.py: sections.ld has changed: %r" % old)
    text = text.replace(old, new)


replace("KEEP(*(.eh_frame))", "KEEP(*libstdc++.a:*(.eh_frame)) KEEP(*libgcc.a:*(.eh_frame))")
replace("*(.gcc_except_table .gcc_except_table.*)",
        "*libstdc++.a:*(.gcc_except_table .gcc_except_table.*)")
replace("*(.eh_frame_hdr)", "*(.eh_frame_hdr) *(.eh_frame) *(.gcc_except_table .gcc_except_table.*)")

out_dir = os.path.join(env.subst("$BUILD_DIR"), "ld")  # noqa: F821
os.makedirs(out_dir, exist_ok=True)
open(os.path.join(out_dir, "sections.ld"), "w", encoding="utf-8").write(text)
env.Prepend(LIBPATH=[out_dir])  # noqa: F821
