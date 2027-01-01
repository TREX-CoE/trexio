"""Check release artifact counts, ABI tags and intended platform policies."""

import argparse
from email.parser import Parser
import hashlib
from pathlib import Path
import zipfile

from packaging.specifiers import SpecifierSet
from packaging.utils import parse_sdist_filename, parse_wheel_filename

PLATFORMS = {
    "manylinux2014_x86_64",
    "manylinux_2_28_x86_64",
    "manylinux2014_aarch64",
    "manylinux_2_28_aarch64",
    "macosx_10_9_x86_64",
    "macosx_11_0_arm64",
}

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("directory", type=Path)
parser.add_argument("--platform", choices=sorted(PLATFORMS))
args = parser.parse_args()
expected = {args.platform} if args.platform else PLATFORMS
wheels = sorted(args.directory.glob("*.whl"))
if len(wheels) != len(expected):
    raise SystemExit(f"Expected {len(expected)} wheels, found {len(wheels)}")

seen = set()
versions = set()
for wheel in wheels:
    name, version, _, tags = parse_wheel_filename(wheel.name)
    assert name == "trexio", wheel.name
    assert all(t.interpreter == "cp310" and t.abi == "abi3" for t in tags), wheel.name
    platforms = {t.platform for t in tags}
    matches = platforms & expected
    assert len(matches) == 1, (wheel.name, expected)
    platform = matches.pop()
    assert platform not in seen, f"Duplicate target: {platform}"
    # Repair can add equivalent manylinux aliases, but cannot raise the requested
    # minimum or substitute a different architecture for the expected tag.
    seen.add(platform)
    versions.add(version)
    with zipfile.ZipFile(wheel) as archive:
        extensions = [
            n for n in archive.namelist()
            if n.endswith(".so") and "/_pytrexio" in n
        ]
        assert extensions == ["trexio/_pytrexio.abi3.so"], extensions
        assert any(".libs/" in n or "/.dylibs/" in n for n in archive.namelist()), (
            f"Missing bundled native dependencies: {wheel.name}"
        )
        metadata_files = [n for n in archive.namelist() if n.endswith(".dist-info/METADATA")]
        assert len(metadata_files) == 1, metadata_files
        metadata = Parser().parsestr(archive.read(metadata_files[0]).decode("utf-8"))
        requires_python = metadata["Requires-Python"]
        assert requires_python, f"Missing Python requirement: {wheel.name}"
        supported = SpecifierSet(requires_python)
        assert "3.10" in supported and "3.9" not in supported, requires_python
    print(hashlib.sha256(wheel.read_bytes()).hexdigest(), wheel.name)

assert seen == expected, (seen, expected)
assert len(versions) == 1, versions
if not args.platform:
    sdists = list(args.directory.glob("*.tar.gz"))
    assert len(sdists) == 1, sdists
    name, version = parse_sdist_filename(sdists[0].name)
    assert name == "trexio" and version in versions, sdists[0].name
