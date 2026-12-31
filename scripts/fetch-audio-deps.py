#!/usr/bin/env python3
"""Fetch and SHA-256 verify the pinned UBports arm64 audio dev packages.

Downloads the five packages listed in pulseaudio/audio-dependencies.tsv into
tmp/fm-audio-deps/ and extracts them into tmp/fm-audio-deps/sysroot/ so
pulseaudio/build-module.sh can cross-compile module-letouch-fm.so.
"""
import hashlib
from pathlib import Path
import subprocess
import urllib.request

REPO_ROOT = Path(__file__).resolve().parents[1]
TSV_PATH = REPO_ROOT / "pulseaudio" / "audio-dependencies.tsv"
DEST = REPO_ROOT / "tmp" / "fm-audio-deps"
SYSROOT = DEST / "sysroot"


def main() -> None:
    DEST.mkdir(parents=True, exist_ok=True)
    SYSROOT.mkdir(parents=True, exist_ok=True)

    for raw_line in TSV_PATH.read_text(encoding="utf-8").splitlines():
        line = raw_line.strip()
        if not line:
            continue
        name, expected_sha256, rel_path = line.split("\t")
        deb_path = DEST / f"{name}.deb"
        if not deb_path.exists():
            url = f"https://repo.ubports.com/{rel_path}"
            print(f"Downloading {name} from {url} ...")
            deb_path.write_bytes(urllib.request.urlopen(url, timeout=60).read())
        actual_sha256 = hashlib.sha256(deb_path.read_bytes()).hexdigest()
        if actual_sha256 != expected_sha256:
            raise SystemExit(
                f"SHA-256 mismatch for {deb_path}: expected {expected_sha256}, got {actual_sha256}"
            )
        subprocess.run(["dpkg-deb", "-x", str(deb_path), str(SYSROOT)], check=True)
        print(f"Verified and extracted {name}")


if __name__ == "__main__":
    main()
