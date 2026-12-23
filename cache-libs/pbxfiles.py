#!/usr/bin/env python3
"""List the source files of one target of an Xcode project: what Apple compiles.

    pbxfiles.py project.xcodeproj            list the target names
    pbxfiles.py project.xcodeproj TARGET     list "path<TAB>per-file flags"
"""
import json
import os
import subprocess
import sys


def main():
    proj = os.path.abspath(sys.argv[1])
    data = json.loads(subprocess.check_output(
        ["plutil", "-convert", "json", "-o", "-", proj + "/project.pbxproj"]))
    objs = data["objects"]
    targets = {o["name"]: o for o in objs.values() if o["isa"].endswith("Target")}
    if len(sys.argv) < 3:
        print("\n".join(sorted(targets)))
        return
    parent = {c: k for k, o in objs.items() for c in o.get("children", [])}
    root = os.path.dirname(proj)

    def path_of(ref):
        o = objs[ref]
        tree, path = o.get("sourceTree", "<group>"), o.get("path", "")
        if tree == "SOURCE_ROOT" or ref not in parent:
            return os.path.join(root, path)
        if tree == "<absolute>":
            return path
        if tree != "<group>":
            return None  # built products, SDK
        base = path_of(parent[ref])
        return None if base is None else os.path.join(base, path)

    for phase in targets[sys.argv[2]]["buildPhases"]:
        if objs[phase]["isa"] != "PBXSourcesBuildPhase":
            continue
        for bf in objs[phase]["files"]:
            if bf not in objs:
                continue  # a dangling entry of the project
            ref = objs[bf].get("fileRef")
            p = path_of(ref) if ref else None
            # sources Xcode's script phases generate: taken from $GEN
            if ref and p is None and os.environ.get("GEN"):
                p = os.path.join(os.environ["GEN"], os.path.basename(objs[ref].get("path", "")))
            if p:
                flags = objs[bf].get("settings", {}).get("COMPILER_FLAGS", "")
                print(os.path.normpath(p) + "\t" + flags)


if __name__ == "__main__":
    main()
