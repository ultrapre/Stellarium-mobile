#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
Build Stellarium Mobile translation files (.qm) from C++/QML sources.

Pipeline
  1. lupdate     : src/core, src/gui, src/scripting, src/main.cpp, data/qml
                   -> build/stellarium.ts (clean template)
  2. lconvert    : template.ts -> template.po, contexts flattened
  3. merge       : translations/stellarium/<lang>.po (mobile overlay, kept in git)
                   + desktop po/<lang>.po
                   + legacy mobile ts/qm (only with --bootstrap)
  4. lconvert    : merged.po -> <lang>.ts
  5. lrelease    : <lang>.ts -> mobileData/translations/stellarium/<lang>.qm

The runtime loads assets:/translations/stellarium/<locale>.qm with an exact
lookup, so the produced files must use canonical names such as zh_CN.qm.

See README.md in this directory for usage and for adding a language.
"""

import argparse
import os
import re
import shutil
import subprocess
import sys
from pathlib import Path

DEFAULT_LANGUAGES = "zh_CN,zh_TW,zh_HK"

# Legacy files that were shipped under wrong names. They are used once with
# --bootstrap (and moved away by --prune afterwards).
LEGACY_EXTRA = {
    "zh_CN": ["zh.qm", "zh_CN-.ts", "zh_CN-.qm", "zh-CN.ts", "zh-CN.qm"],
}
DEAD_NAMES = [
    "zh_CN-.qm", "zh_CN-.ts", "zh-CN.qm", "zh-CN.ts",
    "zh.qm", "stellarium.ts", "stellarium.po", "_zh_from_qm.po",
]

PO_HEADER = [
    "Project-Id-Version: Stellarium Mobile",
    "MIME-Version: 1.0",
    "Content-Type: text/plain; charset=UTF-8",
    "Content-Transfer-Encoding: 8bit",
]


def log(msg=""):
    print(msg, flush=True)


def run(cmd):
    cmd = [str(c) for c in cmd]
    log("  $ " + " ".join(cmd))
    p = subprocess.run(cmd, capture_output=True, text=True,
                       encoding="utf-8", errors="replace")
    out = (p.stdout or "") + (p.stderr or "")
    if p.returncode != 0:
        log(out)
        raise SystemExit("command failed (%d): %s" % (p.returncode, cmd[0]))
    return out


def find_qt_bin(explicit):
    cands = []
    if explicit:
        cands.append(Path(explicit))
    for env in ("QTDIR", "QT_DIR", "QT_ROOT"):
        v = os.environ.get(env)
        if v:
            cands += [Path(v) / "bin", Path(v)]
    cands += [
        Path(r"D:/Qt/Qt5.14.2/5.14.2/mingw73_32/bin"),
        Path(r"C:/Qt/Qt5.14.2/5.14.2/mingw73_32/bin"),
    ]
    for d in cands:
        if all((d / name).exists() for name in ("lupdate.exe", "lconvert.exe", "lrelease.exe")):
            return d
    raise SystemExit("Cannot find lupdate/lconvert/lrelease. Pass --qt-bin.")


# --------------------------------------------------------------------------
# Minimal PO reader/writer (contexts are intentionally flattened)
# --------------------------------------------------------------------------

_ESCAPES = {"n": "\n", "t": "\t", "r": "\r", '"': '"', "\\": "\\",
            "a": "\a", "b": "\b", "f": "\f", "v": "\v"}


def po_unescape(raw):
    out = []
    i = 0
    while i < len(raw):
        c = raw[i]
        if c == "\\" and i + 1 < len(raw):
            n = raw[i + 1]
            out.append(_ESCAPES.get(n, n))
            i += 2
        else:
            out.append(c)
            i += 1
    return "".join(out)


def po_escape(s):
    return (s.replace("\\", "\\\\").replace('"', '\\"')
             .replace("\n", "\\n").replace("\t", "\\t").replace("\r", "\\r"))


def parse_po(path):
    text = Path(path).read_text(encoding="utf-8", errors="replace")
    entries = []
    cur = {}
    field = None
    parts = []

    def flush_field():
        nonlocal field, parts
        if field is None:
            return
        value = po_unescape("".join(parts))
        if field.startswith("msgstr["):
            idx = int(field[7:-1])
            cur.setdefault("plural", {})[idx] = value
        else:
            cur[field] = value
        field = None
        parts = []

    def flush_entry():
        nonlocal cur
        flush_field()
        if cur.get("msgid"):
            entries.append(cur)
        cur = {}

    for raw in text.splitlines():
        line = raw.strip()
        if not line:
            flush_entry()
            continue
        if line.startswith("#"):
            continue
        m = re.match(r'^(msgctxt|msgid_plural|msgid|msgstr(?:\[\d+\])?)\s+"(.*)"$', line)
        if m:
            flush_field()
            field = m.group(1)
            parts = [m.group(2)]
        elif line.startswith('"'):
            parts.append(line[1:-1])
        # other directives are ignored
    flush_entry()
    return entries


def po_split(path):
    """Return (strong, weak) maps.

    strong: entries without msgctxt. The mobile runtime always looks up with an
            empty context, so these are the authoritative translations.
    weak:   context-specific entries, used only when no context-free entry
            exists (e.g. desktop "Sun" under msgctxt "short day name").
    """
    strong = {}
    weak = {}
    for e in parse_po(path):
        msgid = e.get("msgid", "")
        if not msgid:
            continue
        if "plural" in e:
            tr = e["plural"].get(0, "")
        else:
            tr = e.get("msgstr", "")
        if not tr:
            continue
        if e.get("msgctxt", "") == "":
            strong.setdefault(msgid, tr)
        else:
            weak.setdefault(msgid, tr)
    return strong, weak


def po_to_map(path):
    strong, weak = po_split(path)
    merged = dict(weak)
    merged.update(strong)
    return merged


def write_po(path, lang, keys, merged):
    with open(path, "w", encoding="utf-8", newline="\n") as f:
        f.write('msgid ""\nmsgstr ""\n')
        for line in PO_HEADER + ["Language: " + lang]:
            f.write('"%s\\n"\n' % line)
        f.write("\n")
        for k in keys:
            f.write('msgid "%s"\nmsgstr "%s"\n\n' % (po_escape(k), po_escape(merged.get(k, ""))))


def build_skycultures(mobile, build, overlay_dir, desktop_dir, qt, prune):
    """Rebuild the stellarium-skycultures domain with the same pinned context.

    The domain has no C++/QML sources of its own, so the sources are the
    desktop skyculture catalogs plus the legacy mobile .qm (whose extra star
    names are kept in small per-locale delta overlays).
    """
    lconvert = qt / "lconvert.exe"
    lrelease = qt / "lrelease.exe"
    out_dir = mobile / "mobileData" / "translations" / "stellarium-skycultures"
    for d in (out_dir, overlay_dir):
        d.mkdir(parents=True, exist_ok=True)

    canonical = re.compile(r"^[a-z]{2,3}(_[A-Z]{2})?$")
    # en.qm is only a fallback; its source language needs no regeneration.
    locales = sorted(p.stem for p in out_dir.glob("*.qm")
                     if canonical.match(p.stem) and p.stem not in ("en", "zh"))

    for lang in locales:
        qm = out_dir / (lang + ".qm")
        overlay = overlay_dir / (lang + ".po")
        desktop_po = desktop_dir / (lang + ".po")
        desktop_strong, desktop_weak = ({}, {})
        if desktop_po.exists():
            desktop_strong, desktop_weak = po_split(desktop_po)
        else:
            log("  warning: desktop skyculture po not found: %s" % desktop_po)

        sources = []
        if overlay.exists():
            sources.append(("<sky overlay>", po_split(overlay)))
        if desktop_po.exists():
            sources.append((desktop_po.name, (desktop_strong, desktop_weak)))
        if not overlay.exists() and qm.exists():
            legacy_po = build / ("_sky_legacy_%s.po" % re.sub(r"[^A-Za-z0-9_.-]", "_", lang))
            run([lconvert, "-i", qm, "-o", legacy_po])
            sources.append((qm.name, po_split(legacy_po)))

        keys = []
        seen = set()
        for name, (strong, weak) in sources:
            for k in list(strong) + list(weak):
                if k and k not in seen:
                    seen.add(k)
                    keys.append(k)

        strong_all = {}
        weak_all = {}
        for name, (strong, weak) in sources:
            for k, v in strong.items():
                if k not in strong_all:
                    strong_all[k] = v
        for name, (strong, weak) in sources:
            for k, v in weak.items():
                if k not in strong_all and k not in weak_all:
                    weak_all[k] = v
        merged = dict(weak_all)
        merged.update(strong_all)

        merged_po = build / ("sky_%s.po" % lang)
        merged_ts = build / ("sky_%s.ts" % lang)
        write_po(merged_po, lang, keys, merged)
        run([lconvert, "-i", merged_po, "-o", merged_ts, "-target-language", lang])
        ts_text = merged_ts.read_text(encoding="utf-8")
        ts_text = ts_text.replace("<name></name>", "<name>Stellarium</name>")
        merged_ts.write_text(ts_text, encoding="utf-8")
        run([lrelease, merged_ts, "-qm", qm, "-removeidentical", "-compress"])

        # Keep only the entries the desktop catalog does not already supply
        # (or supplies differently): mobile-specific legacy additions.
        desktop_merged = dict(desktop_weak)
        desktop_merged.update(desktop_strong)
        delta = {k: v for k, v in merged.items() if desktop_merged.get(k) != v}
        write_po(overlay, lang, [k for k in keys if k in delta], delta)

        translated = sum(1 for k in keys if merged.get(k))
        log("  -> %s: %d/%d translated, overlay %d, %d bytes" %
            (qm.name, translated, len(keys), len(delta), qm.stat().st_size))

    if prune:
        attic = build / "_attic"
        attic.mkdir(parents=True, exist_ok=True)
        p = out_dir / "zh.qm"
        if p.exists():
            shutil.move(str(p), str(attic / "sky_zh.qm"))
            log("  moved %s" % p)


def main():
    here = Path(__file__).resolve().parent
    default_mobile = here.parents[1]

    ap = argparse.ArgumentParser(description="Build Stellarium Mobile .qm translations.")
    ap.add_argument("--qt-bin", help="directory containing lupdate/lconvert/lrelease")
    ap.add_argument("--mobile-root", default=str(default_mobile))
    ap.add_argument("--desktop-po", help="desktop po/stellarium directory")
    ap.add_argument("--languages", default=DEFAULT_LANGUAGES,
                    help="comma separated locales (default: %s)" % DEFAULT_LANGUAGES)
    ap.add_argument("--skip-lupdate", action="store_true",
                    help="reuse the existing build/stellarium.ts template")
    ap.add_argument("--bootstrap", action="store_true",
                    help="import legacy mobile ts/qm files into the overlay")
    ap.add_argument("--prune", action="store_true",
                    help="move misnamed/dead translation files to build/_attic")
    ap.add_argument("--skycultures", action="store_true",
                    help="also rebuild mobileData/translations/stellarium-skycultures")
    args = ap.parse_args()

    mobile = Path(args.mobile_root).resolve()
    build = here / "build"
    overlay_dir = here / "po"
    out_dir = mobile / "mobileData" / "translations" / "stellarium"
    for d in (build, overlay_dir, out_dir):
        d.mkdir(parents=True, exist_ok=True)

    qt = find_qt_bin(args.qt_bin)
    lupdate = qt / "lupdate.exe"
    lconvert = qt / "lconvert.exe"
    lrelease = qt / "lrelease.exe"

    desktop = Path(args.desktop_po) if args.desktop_po else (mobile.parent / "stellarium" / "po" / "stellarium")

    # ---- 1. lupdate template ------------------------------------------------
    template_ts = build / "stellarium.ts"
    template_po = build / "stellarium.po"
    if not args.skip_lupdate:
        log("[1/5] lupdate: C++/QML -> %s" % template_ts)
        out = run([lupdate, "-extensions", "cpp,hpp,h,hh,hxx,qml",
                   "-tr-function-alias", "tr+=q_,QT_TR_NOOP+=N_",
                   "-locations", "none", "-source-language", "en", "-no-obsolete",
                   mobile / "src" / "core",
                   mobile / "src" / "gui",
                   mobile / "src" / "scripting",
                   mobile / "src" / "main.cpp",
                   mobile / "data" / "qml",
                   "-ts", template_ts])
        for line in out.splitlines():
            if "source text" in line or "Found" in line:
                log("  " + line.strip())
    elif not template_ts.exists():
        raise SystemExit("build/stellarium.ts not found; run without --skip-lupdate first")

    run([lconvert, "-i", template_ts, "-o", template_po])

    template_keys = []
    template_set = set()
    for e in parse_po(template_po):
        k = e.get("msgid", "")
        if k and k not in template_set:
            template_set.add(k)
            template_keys.append(k)
    log("[2/5] template strings: %d" % len(template_keys))

    languages = [x.strip() for x in args.languages.split(",") if x.strip()]
    for lang in languages:
        log("")
        log("[lang %s]" % lang)
        overlay = overlay_dir / (lang + ".po")
        previous = po_to_map(overlay) if overlay.exists() else {}
        output_keys = list(template_keys)
        seen = set(template_keys)
        for k in previous:
            if k not in seen:
                seen.add(k)
                output_keys.append(k)

        sources = []

        # a) mobile overlay keeps mobile-specific / manually fixed translations
        prev_strong, _prev_weak = (po_split(overlay) if overlay.exists() else ({}, {}))
        if prev_strong:
            sources.append(("<overlay>", (prev_strong, {})))

        # b) desktop po is the main translation source
        desktop_po = desktop / (lang + ".po")
        if desktop_po.exists():
            sources.append((desktop_po.name, po_split(desktop_po)))
        else:
            log("  warning: desktop po not found: %s" % desktop_po)

        # c) one-shot import of legacy mobile files
        if args.bootstrap:
            legacy = []
            for stem in dict.fromkeys([lang, lang.replace("_", "-")]):
                for ext in (".ts", ".qm", ".po"):
                    legacy.append(stem + ext)
            legacy += LEGACY_EXTRA.get(lang, [])
            for name in dict.fromkeys(legacy):
                p = out_dir / name
                if not p.exists():
                    continue
                # With an existing overlay the canonical .qm is our own previous
                # output, not a legacy source.
                if overlay.exists() and p.resolve() == (out_dir / (lang + ".qm")).resolve():
                    continue
                if p.suffix.lower() == ".po":
                    po_path = p
                else:
                    po_path = build / ("_legacy_%s.po" % re.sub(r"[^A-Za-z0-9_.-]", "_", p.name))
                    run([lconvert, "-i", p, "-o", po_path])
                legacy_strong, legacy_weak = po_split(po_path)
                sources.append((p.name, (legacy_strong, legacy_weak)))
                for k in list(legacy_strong) + list(legacy_weak):
                    if k not in seen:
                        seen.add(k)
                        output_keys.append(k)

        # Context-free translations always win over context-specific ones,
        # regardless of which source they came from.
        strong_all = {}
        weak_all = {}
        for name, (strong, weak) in sources:
            added = 0
            for k, v in strong.items():
                if k in seen and k not in strong_all:
                    strong_all[k] = v
                    added += 1
            for k, v in weak.items():
                if k in seen and k not in strong_all and k not in weak_all:
                    weak_all[k] = v
                    added += 1
            log("  %-28s +%d" % (name, added))
        merged = dict(weak_all)
        merged.update(strong_all)

        merged_po = build / (lang + ".po")
        merged_ts = build / (lang + ".ts")
        write_po(merged_po, lang, output_keys, merged)
        run([lconvert, "-i", merged_po, "-o", merged_ts, "-target-language", lang])
        # lconvert turns every msgctxt into a disambiguation comment, leaving the
        # TS context empty. QTranslator cannot resolve messages in an empty
        # context, so pin them to a stable context queried by qtranslate().
        ts_text = merged_ts.read_text(encoding="utf-8")
        ts_text = ts_text.replace("<name></name>", "<name>Stellarium</name>")
        merged_ts.write_text(ts_text, encoding="utf-8")
        qm = out_dir / (lang + ".qm")
        run([lrelease, merged_ts, "-qm", qm, "-removeidentical", "-compress"])

        # Persist the merged overlay in the repository (mobile source of truth).
        write_po(overlay, lang, output_keys, merged)

        translated = sum(1 for k in output_keys if merged.get(k))
        log("  -> %s: %d/%d translated, %d bytes" %
            (qm.name, translated, len(output_keys), qm.stat().st_size))

    if args.skycultures:
        log("")
        log("[skycultures] rebuilding star/constellation translations")
        build_skycultures(mobile, build, here / "po-skycultures",
                          desktop.parent / "stellarium-skycultures", qt, args.prune)

    if args.prune:
        attic = build / "_attic"
        attic.mkdir(parents=True, exist_ok=True)
        log("")
        log("[prune] moving dead translation files to %s" % attic)
        for name in DEAD_NAMES:
            p = out_dir / name
            if p.exists():
                shutil.move(str(p), str(attic / name))
                log("  moved %s" % p)
        root_qm = mobile / "stellarium.qm"
        if root_qm.exists():
            shutil.move(str(root_qm), str(attic / root_qm.name))
            log("  moved %s" % root_qm)

    log("")
    log("Done. .qm files are in %s" % out_dir)


if __name__ == "__main__":
    main()
