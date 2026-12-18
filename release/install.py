#!/usr/bin/env python3
"""SDR++ Modules v1.1. Select explicit module IDs or install the complete set."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import platform
import shutil
import subprocess
import tempfile
from datetime import datetime

MODULES = {
    "signal_decoder": "Signal Decoder",
    "dsd_legacy": "VHF Digital Modes",
    "spectrum_tools": "Spectrum Tools",
    "cw_reader": "CW Reader",
    "sstv_rx": "SSTV",
    "pocsag_rx": "POCSAG",
    "ais_rx": "AIS",
    "adsb_rx": "ADS-B",
    "acars_rx": "ACARS",
    "wefax_rx": "WEFAX",
    "wwv_rx": "WWV",
}
TARGET = "brown"  # Set when packaging
STANDARD = TARGET == "standard"
if STANDARD:
    del MODULES["dsd_legacy"], MODULES["spectrum_tools"]
APP = "SDR++.app" if STANDARD else "SDR++Brown.app"
PROFILE = "sdrpp" if STANDARD else "sdrpp-brown"
CORE_HASH = ("e27fe4b159fd0b4fdb732ebd63bad68f30026a93c62356c4618cc9bef9e3a044" if STANDARD
             else "ef766689f7a3ed2af3f5c77f00239ebef51d082a09a8a9e4a8a8be097839035c")
ROOT = Path.home() / "Library/Application Support" / PROFILE
PACKAGE = Path(__file__).resolve().parent
VERSION = TARGET.title() + "-Modules-v1.1"


def check_host():
    core = Path("/Applications") / APP / "Contents/Frameworks/libsdrpp_core.dylib"
    if not core.is_file() or hashlib.sha256(core.read_bytes()).hexdigest() != CORE_HASH:
        raise SystemExit(f"Unsupported {APP} build. Check the build date and path in INSTALL.md.")


def check_closed():
    if subprocess.run(["/usr/bin/pgrep", "-x", "sdrpp"], stdout=subprocess.DEVNULL).returncode != 1:
        raise SystemExit("Quit all SDR++ instances before continuing.")


def replace_config(path, original, data):
    check_closed()
    if path.read_bytes() != original:
        raise SystemExit("Settings changed. Quit SDR++ and retry.")
    stamp = datetime.now().strftime("%Y%m%d-%H%M%S-%f")
    backup = path.with_name("config-before-" + VERSION + "-" + stamp + ".json")
    with backup.open("xb") as f:
        f.write(original)
    print("Settings backup:", backup)
    with tempfile.TemporaryDirectory(dir=path.parent) as tmp:
        staged = Path(tmp) / path.name
        staged.write_bytes(data)
        staged.chmod(0o600)
        os.replace(staged, path)


def install(root, package, selected, dry):
    path = root / "config.json"
    original = path.read_bytes()
    cfg = json.loads(original)
    paths = cfg["modules"]
    instances = cfg["moduleInstances"]
    hashes = json.loads((package / "hashes.json").read_text())
    target = root / VERSION
    if target.is_symlink():
        raise SystemExit("Unexpected symlink in install directory.")
    plan = []
    for key in selected:
        title = MODULES[key]
        name = key + ".dylib"
        src, dest = package / "modules" / name, target / name
        if hashlib.sha256(src.read_bytes()).hexdigest() != hashes[name]:
            raise SystemExit("Checksum failed for " + name)
        if dest.is_symlink() or (dest.exists() and dest.read_bytes() != src.read_bytes()):
            raise SystemExit("Different file already exists at " + str(dest))
        known = {key}
        if key == "dsd_legacy":
            known.update(["peoria_vhf", "ch_extravhf_decoder"])
        if key == "signal_decoder":
            known.add("peoria_decoder")
        found = [n for n, v in instances.items() if v.get("module") in known]
        if len(found) > 1 or (title in instances and title not in found):
            raise SystemExit("Resolve duplicate or conflicting instances for " + title)
        title = found[0] if found else title
        entry = instances.setdefault(title, {"enabled": True})
        entry["module"] = key
        paths[:] = [x for x in paths if Path(x).stem not in known]
        paths.append(str(dest))
        plan.append((src, dest))
        print(title, "->", dest)
    if any("Brown-Modules-v1.0" in Path(x).parts for x in paths):
        raise SystemExit("Upgrade all active v1.0 modules together to avoid mixing incompatible builds.")
    if dry:
        print("Preview only. No files changed.")
        return
    check_closed()
    target.mkdir(exist_ok=True)
    for src, dest in plan:
        if not dest.exists():
            with tempfile.TemporaryDirectory(dir=target) as temp:
                temp_file = Path(temp) / dest.name
                shutil.copy2(src, temp_file)
                temp_file.chmod(0o755)
                os.replace(temp_file, dest)
    if cfg != json.loads(original):
        replace_config(path, original, json.dumps(cfg, indent=4).encode())
    print("Ready. Launch " + APP + ".")


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--dry-run", action="store_true")
    p.add_argument("--only", nargs="+", choices=MODULES)
    p.add_argument("--restore", type=Path)
    args = p.parse_args()
    if platform.system() != "Darwin" or platform.machine() != "arm64":
        p.error("Use a native Apple Silicon Python on macOS.")
    path = ROOT / "config.json"
    if not path.is_file():
        p.error("Start " + APP + " once, then quit it.")
    if args.restore:
        file = args.restore.expanduser().resolve()
        if file.parent != ROOT.resolve() or not file.name.startswith("config-before-" + VERSION):
            p.error("Choose a backup printed by this installer.")
        before = file.read_bytes()
        if "moduleInstances" not in json.loads(before):
            p.error("Invalid backup.")
        if not args.dry_run:
            replace_config(path, path.read_bytes(), before)
        print("Restore source:", file)
        return
    if int(platform.mac_ver()[0].split(".")[0]) < 15:
        p.error("These builds require macOS 15 or newer.")
    check_host()
    install(ROOT, PACKAGE, list(dict.fromkeys(args.only or MODULES)), args.dry_run)


if __name__ == "__main__":
    main()
