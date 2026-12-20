"""Package nxbiketracker.nro and README.md into a release zip in dist/."""

from pathlib import Path
import sys
import zipfile

ROOT = Path(__file__).resolve().parents[1]


def create_release_zip(version, root=ROOT):
    nro = root / "nxbiketracker.nro"
    readme = root / "README.md"
    license_file = root / "LICENSE"
    if not nro.is_file():
        raise FileNotFoundError(f"{nro} not found; build before packaging")
    dist_dir = root / "dist"
    dist_dir.mkdir(parents=True, exist_ok=True)
    archive = dist_dir / f"nxbiketracker-{version}.zip"
    with zipfile.ZipFile(archive, "w", compression=zipfile.ZIP_DEFLATED) as zf:
        zf.write(nro, "switch/nxbiketracker/nxbiketracker.nro")
        if readme.is_file():
            zf.write(readme, "README.md")
        if license_file.is_file():
            zf.write(license_file, "LICENSE")
    return archive


def main(argv=None):
    args = sys.argv[1:] if argv is None else argv
    version = args[0] if args else "dev"
    archive = create_release_zip(version)
    print(f"Packaged {archive}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
