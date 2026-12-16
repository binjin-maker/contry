#!/usr/bin/env python3
# Generates res/atlas.png + build/assets_gen.h. KS_SHEET=dir writes preview sheets.
import os, sys, importlib
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import art
MODS = ["ga_tiles", "ga_props", "ga_people", "ga_mounts", "ga_build", "ga_ui", "ga_train"]
for m in MODS:
    if os.path.exists(os.path.join(os.path.dirname(os.path.abspath(__file__)), m + ".py")):
        importlib.import_module(m)
atlas = art.finish()
d = os.environ.get("KS_SHEET")
if d:
    os.makedirs(d, exist_ok=True)
    want = os.environ.get("KS_GROUPS", "").split(",")
    for spec in want:
        if not spec: continue
        name, _, rest = spec.partition(":")
        pre = name.rstrip("*")
        names = [g for g in art.groups if (g.startswith(pre) if name.endswith("*") else g == name)]
        sc, cols = 4, 12
        if rest:
            a = rest.split("x"); sc = int(a[0]); cols = int(a[1]) if len(a) > 1 else 12
        art.sheet(names, os.path.join(d, pre.lower() + ".png"), sc, cols)
