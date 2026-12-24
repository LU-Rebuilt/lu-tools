#!/usr/bin/env python3
"""Puts the newest release of every LU-Rebuilt tool into one archive per system.

    bundle.py --out dist [--start DIR] [--stable]

--start  folder with the start program: windows/, linux/, macos/ as the build made them
--stable leaves betas out where a tool has a finished release

On Windows all programs share one set of Qt libraries, so the archive is a third of the size. If two
tools bring different versions of a library, this stops: they have to be built with the same Qt.
GitHub's command line program (gh) does the downloads.
"""
import argparse
import json
import pathlib
import shutil
import subprocess
import sys
import tarfile
import zipfile

ORG = "LU-Rebuilt"
HERE = pathlib.Path(__file__).resolve().parent
OWN = {"LICENSE", "SOURCE.txt", "THIRD_PARTY_NOTICES"}  # one for each tool


def run(*command, **more):
    return subprocess.run(command, check=True, **more)


def newest(repo, stable):
    releases = json.loads(run("gh", "release", "list", "-R", f"{ORG}/{repo}", "-L", "30", "--json", "tagName,isPrerelease,isDraft", capture_output=True, text=True).stdout)
    releases = [r for r in releases if not r["isDraft"]]
    finished = [r for r in releases if not r["isPrerelease"]]
    chosen = finished if stable and finished else releases
    if not chosen:
        sys.exit(f"{repo} has no release")
    return chosen[0]["tagName"]


def put(target, name, data, mode=None):
    path = target / name
    if not path.resolve().is_relative_to(target.resolve()):
        sys.exit(f"{name} leads out of the folder")
    if path.exists():
        if path.read_bytes() != data:
            sys.exit(f"Two tools bring a different {name}")
        return
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(data)
    if mode:
        path.chmod(mode)


def place(repo, name):
    return f"licenses/{repo}/{name}" if name in OWN else name


def add_windows(repo, archive, target):
    with zipfile.ZipFile(archive) as z:
        for entry in z.infolist():
            if not entry.is_dir():
                put(target, place(repo, entry.filename.replace("\\", "/")), z.read(entry))


def add_linux(repo, archive, target):
    with tarfile.open(archive) as t:
        for entry in t:
            if entry.isfile():
                put(target, place(repo, entry.name.removeprefix("./")), t.extractfile(entry).read(), 0o755 if entry.mode & 0o100 else 0o644)


def add_macos(repo, archive, target):
    # The programs' folders have links in them, which only the system's own tools keep
    work = target.parent / ("mac-" + repo)
    work.mkdir(parents=True)
    run(*(["unzip", "-q", str(archive), "-d", str(work)] if archive.suffix == ".zip" else ["tar", "-xzf", str(archive), "-C", str(work)]))
    for item in sorted(work.iterdir()):
        to = target / place(repo, item.name)
        if to.exists():
            sys.exit(f"Two tools bring a {item.name}")
        to.parent.mkdir(parents=True, exist_ok=True)
        shutil.move(str(item), str(to))
    work.rmdir()


SYSTEMS = {"windows": ("windows-x86_64", ("zip",), add_windows), "linux": ("linux-x86_64", ("tar.gz",), add_linux), "macos": ("macos-arm64", ("zip", "tar.gz"), add_macos)}


def read_me(tools, versions):
    lines = ["LU TOOLS", "", "Programs for making mods for LEGO Universe. Start lu_tools: it lists the others and looks for new versions.", ""]
    for t in tools:
        lines += [f"{t['title']}  ({t['window']}, {versions[t['repo']]})", f"    {t['about']}"]
    commands = [f"{c} ({t['repo']})" for t in tools for c in t.get("commands", [])]
    lines += ["", "For the command line: " + ", ".join(commands), "", "Each program is a project of its own at https://github.com/LU-Rebuilt, with its license and source in the folder licenses.",
              "The LU-Rebuilt contributors. Not affiliated with or endorsed by the LEGO Group. LEGO and LEGO Universe are trademarks of the LEGO Group.", ""]
    return "\n".join(lines)


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("--out", required=True, type=pathlib.Path)
    p.add_argument("--start", type=pathlib.Path)
    p.add_argument("--stable", action="store_true")
    p.add_argument("--downloads", type=pathlib.Path, help="keeps the downloads there and uses what is there already")
    p.add_argument("--systems", nargs="+", default=list(SYSTEMS), choices=list(SYSTEMS))
    a = p.parse_args()
    tools = json.loads((HERE / "tools.json").read_text(encoding="utf-8"))
    repos = list(dict.fromkeys(t["repo"] for t in tools))
    versions = {r: newest(r, a.stable) for r in repos}
    downloads = a.downloads or a.out / "downloads"
    for system in a.systems:
        suffix, kinds, add = SYSTEMS[system]
        target = a.out / system / "lu-tools"
        if target.exists():
            sys.exit(f"{target} is there already")
        target.mkdir(parents=True)
        for repo in repos:
            folder = downloads / f"{repo}-{versions[repo]}"
            found = [f for k in kinds for f in folder.glob(f"{repo}-{suffix}.{k}")]
            if not found:
                folder.mkdir(parents=True, exist_ok=True)
                run("gh", "release", "download", versions[repo], "-R", f"{ORG}/{repo}", "-D", str(folder), *[x for k in kinds for x in ("-p", f"{repo}-{suffix}.{k}")])
                found = [f for k in kinds for f in folder.glob(f"{repo}-{suffix}.{k}")]
            if len(found) != 1:
                sys.exit(f"{repo} {versions[repo]} has no download for {system}")
            add(repo, found[0], target)
        if a.start:
            own = a.start / system
            for item in sorted(own.iterdir()):
                if item.name.endswith(".app"):
                    shutil.copytree(item, target / item.name, symlinks=True)
                elif item.is_dir():
                    for f in sorted(x for x in item.rglob("*") if x.is_file()):
                        put(target, f.relative_to(own).as_posix(), f.read_bytes())
                else:
                    put(target, place("lu-tools", item.name), item.read_bytes(), item.stat().st_mode & 0o777)
        # What the list promises has to be there
        for t in tools:
            for name in [t["app"] if system == "macos" else t.get("linux", t["window"]) if system == "linux" else t["window"] + ".exe"] + [c + (".exe" if system == "windows" else "") for c in t.get("commands", [])]:
                if not (target / name).exists():
                    sys.exit(f"{t['repo']} {versions[t['repo']]} has no {name} for {system}")
        (target / "versions.json").write_text(json.dumps(versions, indent=1) + "\n", encoding="utf-8")
        (target / "READ ME.txt").write_text(read_me(tools, versions), encoding="utf-8", newline="\r\n" if system == "windows" else "\n")
        archive = (a.out / f"lu-tools-{'macos' if system == 'macos' else suffix}").resolve()
        if system == "linux":
            run("tar", "-czf", f"{archive}.tar.gz", "lu-tools", cwd=target.parent)
        elif system == "macos":
            run("zip", "-qry", f"{archive}.zip", "lu-tools", cwd=target.parent)
        else:
            shutil.make_archive(str(archive), "zip", target.parent, "lu-tools")
    (a.out / "versions.json").write_text(json.dumps(versions, indent=1) + "\n", encoding="utf-8")
    print("\n".join(f"- {r} {v}" for r, v in versions.items()))


if __name__ == "__main__":
    main()
