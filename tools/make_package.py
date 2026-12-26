"""Builds the SD card package from the compiled app, the overlay and the two modules.

Usage: python tools/make_package.py <package or folder with the compiled modules>
The modules come from an earlier package, or from a folder with the output of both "make dist" merged together.
"""
import sys
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
MODULE_FOLDERS = ("atmosphere/", "config/")
OURS = {
    "switch/controller-manager.nro": ROOT / "app/controller-manager.nro",
    "switch/.overlays/controller-manager.ovl": ROOT / "overlay/controller-manager.ovl",
}
REQUIRED = ("atmosphere/contents/010000000000bd00/exefs.nsp", "atmosphere/contents/690000000000000D/exefs.nsp", "config/sys-con/config.ini")


def read_modules(source):
    if source.is_dir():
        return {path.relative_to(source).as_posix(): path.read_bytes() for path in sorted(source.rglob("*")) if path.is_file()}
    with zipfile.ZipFile(source) as package:
        return {info.filename: package.read(info) for info in package.infolist() if not info.is_dir()}


def main():
    version = (ROOT / "VERSION").read_text().strip()
    files = {name: data for name, data in read_modules(Path(sys.argv[1])).items() if name.startswith(MODULE_FOLDERS)}
    missing = [name for name in REQUIRED if name not in files]
    if missing:
        sys.exit(f"Missing from the modules: {', '.join(missing)}")
    files.update({name: path.read_bytes() for name, path in OURS.items()})
    output = ROOT / f"MissionControl-USB-v{version}.zip"
    with zipfile.ZipFile(output, "w", zipfile.ZIP_DEFLATED) as package:
        for name in sorted(files):
            package.writestr(name, files[name])
    print(f"{output.name}: {len(files)} files, {output.stat().st_size} bytes")


if __name__ == "__main__":
    main()
