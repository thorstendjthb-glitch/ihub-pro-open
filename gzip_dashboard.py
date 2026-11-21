#!/usr/bin/env python3
# Pre-Build: baut die WebUI-Seiten zusammen und komprimiert sie mit gzip.
#   main/webui_html.h     (Dashboard)      → DASHBOARD_GZ
#   main/settings_html.h  (Einstellungen)  → SETTINGS_GZ
#   main/i18n_js.h        (Übersetzungen)  → I18N_GZ
# In die beiden HTML-Seiten wird vorher die gemeinsame Design-Basis eingesetzt:
#   /*%COMMON_CSS%*/ ← main/ui_common.css      /*%COMMON_JS%*/ ← main/ui_common.js
# Ergebnis: main/webui_html_gz.h (Byte-Arrays + Längen). Die Seiten laden dadurch auch
# über schwache WLAN-Strecken zuverlässig (≈ ein Viertel der Größe).
import gzip, re, os, sys

try:
    Import("env")                 # PlatformIO/SCons-Kontext
    here = env["PROJECT_DIR"]     # noqa: F821
except Exception:
    here = os.path.dirname(os.path.abspath(__file__))
main = os.path.join(here, "main")
dst  = os.path.join(main, "webui_html_gz.h")


def read(name):
    with open(os.path.join(main, name), encoding="utf-8") as f:
        return f.read()


def raw_block(name, tag):
    """Inhalt des C++-Raw-Strings R"TAG( ... )TAG" aus einer Header-Datei."""
    m = re.search(r'R"%s\((.*)\)%s"' % (tag, tag), read(name), re.S)
    if not m:
        sys.exit("gzip_dashboard: Block R\"%s(...)%s\" in %s nicht gefunden" % (tag, tag, name))
    return m.group(1)


def strip_css(css):
    css = re.sub(r"/\*.*?\*/", "", css, flags=re.S)
    return "\n".join(l.strip() for l in css.splitlines() if l.strip())


def strip_js(js):
    # nur reine Kommentarzeilen + Leerzeilen entfernen (kein echtes Minify → risikofrei)
    return "\n".join(l for l in js.splitlines() if l.strip() and not l.lstrip().startswith("//"))


def page(name):
    html = raw_block(name, "HTML")
    for mark, repl in (("/*%COMMON_CSS%*/", strip_css(read("ui_common.css"))),
                       ("/*%COMMON_JS%*/", strip_js(read("ui_common.js")))):
        if mark not in html:
            sys.exit("gzip_dashboard: Marke %s fehlt in %s" % (mark, name))
        html = html.replace(mark, repl)
    return html


def build():
    return (("DASHBOARD_GZ", page("webui_html.h")),
            ("SETTINGS_GZ",  page("settings_html.h")),
            ("I18N_GZ",      raw_block("i18n_js.h", "JS")))


def emit():
    out = ["// AUTO-GENERIERT von gzip_dashboard.py — nicht von Hand editieren.\n",
           "#pragma once\n#include <stdint.h>\n"]
    for var, text in build():
        rawb = text.encode("utf-8")
        gz = gzip.compress(rawb, 9, mtime=0)   # mtime=0 → reproduzierbar (kein Diff ohne Änderung)
        out.append("static const uint8_t %s[] = {\n" % var)
        out.append("".join("%d,%s" % (b, "\n" if (i & 31) == 31 else "") for i, b in enumerate(gz)))
        out.append("\n};\nstatic const unsigned %s_LEN = %d;\n" % (var, len(gz)))
        print("gzip_dashboard: %-12s %6d -> %6d Bytes (%.0f%%)" % (var, len(rawb), len(gz), 100.0 * len(gz) / len(rawb)))
    new = "".join(out)
    old = None
    if os.path.exists(dst):
        with open(dst, encoding="utf-8") as f:
            old = f.read()
    if new != old:                 # nur bei Änderung schreiben → kein unnötiger Rebuild von webui.c
        with open(dst, "w", encoding="utf-8", newline="\n") as f:
            f.write(new)


if __name__ in ("__main__", "SCons.Script"):
    emit()
else:
    # Als PlatformIO-Pre-Script wird die Datei per exec geladen (anderer __name__) → trotzdem bauen.
    if "env" in globals():
        emit()
