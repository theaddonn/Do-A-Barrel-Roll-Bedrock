"""Packs the Android build into a .levipack (a zip) that LeviLauncher can import.

Called by xmake after the build (xmake/android.lua). The manifest template is
resources/android/manifest.json; the version and the library name are filled in here,
so the version only lives in xmake.lua.
"""

import argparse
import json
import zipfile
from pathlib import Path


def main():
    root = Path(__file__).resolve().parent.parent
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--manifest", type=Path, default=root / "resources" / "android" / "manifest.json")
    parser.add_argument("--version", required=True)
    parser.add_argument("--library", type=Path, required=True)
    parser.add_argument("--icon", type=Path, default=root / "resources" / "pack_icon.png")
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()

    library = args.library.resolve()
    icon = args.icon.resolve()
    license_file = root / "LICENSE"
    for required in (args.manifest, library, icon, license_file):
        if not required.is_file():
            raise FileNotFoundError(required)

    manifest = json.loads(args.manifest.read_text(encoding="utf-8"))
    manifest["version"] = args.version
    manifest["entry"] = library.name
    manifest["icon"] = "icon.png"

    args.output.parent.mkdir(parents=True, exist_ok=True)
    with zipfile.ZipFile(args.output, "w", compression=zipfile.ZIP_DEFLATED) as package:
        package.writestr("manifest.json", json.dumps(manifest, indent=2) + "\n")
        package.write(library, library.name)
        package.write(icon, "icon.png")
        package.write(license_file, "LICENSE")
    print(args.output.resolve())


if __name__ == "__main__":
    main()
