"""Install one repaired wheel unchanged into fresh runtime/NumPy environments."""

import hashlib
from pathlib import Path
import subprocess
import sys
import tempfile

wheel_dir, source_dir, *interpreters = sys.argv[1:]
assert len(interpreters) >= 2, "Supply the Python 3.10 executable followed by newer runtimes"
wheels = list(Path(wheel_dir).resolve().glob("*.whl"))
assert len(wheels) == 1, wheels
wheel = wheels[0]
digest = hashlib.sha256(wheel.read_bytes()).hexdigest()
tests = Path(source_dir).resolve() / "test"
assert (tests / "test_api.py").is_file()
assert (tests / "test_memory.py").is_file()

for interpreter in interpreters:
    numpy_versions = (
        ("numpy==1.23.5", "numpy>=2")
        if interpreter == interpreters[0] else ("numpy>=2",)
    )
    for numpy in numpy_versions:
        with tempfile.TemporaryDirectory(prefix="trexio-wheel-test-") as temporary:
            work = Path(temporary)
            subprocess.run([interpreter, "-m", "venv", str(work / "venv")], check=True)
            python = str(work / "venv/bin/python")
            subprocess.run([
                python, "-m", "pip", "install", "--only-binary=:all:",
                str(wheel), numpy, "pytest",
            ], check=True, cwd=work)
            # Isolated mode and an external working directory prevent source-tree
            # imports. Backend assertions prevent an optional HDF5 fallback or a
            # skipped memory test from passing the release checks.
            subprocess.run([python, "-I", "-c", """
import sys, numpy, trexio
from pathlib import Path
from trexio import _pytrexio
assert Path(_pytrexio.__file__).is_relative_to(Path(sys.prefix))
assert _pytrexio.__file__.endswith('.abi3.so'), _pytrexio.__file__
for backend in (trexio.TREXIO_HDF5, trexio.TREXIO_TEXT, trexio.TREXIO_MEMORY):
    assert _pytrexio.trexio_has_back_end(backend), backend
print(sys.version, numpy.__version__, _pytrexio.__file__)
"""], check=True, cwd=work)
            subprocess.run([
                python, "-I", "-m", "pytest", "-v", "--all",
                str(tests / "test_api.py"), str(tests / "test_memory.py"),
            ], check=True, cwd=work)
        assert hashlib.sha256(wheel.read_bytes()).hexdigest() == digest
        print(f"Validated {wheel.name} ({digest}) with {interpreter}, {numpy}", flush=True)
