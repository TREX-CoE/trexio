# Building Python wheels with Docker

Release CI uses cibuildwheel for both Linux and macOS. Linux builds use the
HDF5 images maintained in <https://github.com/q-posev/hdf5-on-manylinux>.
The old per-interpreter `python/build_manylinux_wheels.sh` has been removed:
ABI3 needs one build per platform, followed by installation tests on other
Python versions.

To reproduce a Linux wheel build, install Docker and cibuildwheel 3.2.1 on the
host. Obtain the prepared Python sdist from the corresponding TREXIO CI run
(or prepare it with `make python-sdist` in a configured development checkout).
Extract it into `wheel-source`, then run from the host:

```bash
python -m pip install cibuildwheel==3.2.1
export CIBW_BUILD='cp310-manylinux*'
export CIBW_ARCHS=x86_64
export CIBW_MANYLINUX_X86_64_IMAGE=ghcr.io/q-posev/hdf5_1_12_on_2014_x86_64:latest
export CIBW_ENVIRONMENT='H5_CFLAGS="-I/usr/local/include" H5_LDFLAGS="-L/usr/local/lib"'
export CIBW_REPAIR_WHEEL_COMMAND_LINUX='auditwheel repair --plat manylinux2014_x86_64 -w {dest_dir} {wheel}'
python -m cibuildwheel wheel-source --output-dir wheelhouse
```

Prefer an inspected image digest over `latest` for reproducibility. Use an ARM
host and the aarch64 image/architecture options for native ARM builds. Building
for another architecture requires Docker emulation; the release workflow uses
native runners.

This produces a repaired `cp310-abi3` wheel. Before distributing it, strictly
audit the repaired artifact and test that exact wheel with the release helpers:

```bash
python -m pip install abi3audit packaging
python .github/scripts/check_wheels.py wheelhouse --platform manylinux2014_x86_64
python -m abi3audit --strict wheelhouse/*.whl
python .github/scripts/test_wheel.py wheelhouse python /path/to/python3.10 /path/to/python3.12 /path/to/python3.14
```

Run the helpers from the TREXIO checkout matching the sdist's source commit.
Tests and fixtures come from `python/test` in that checkout. The helpers verify the ABI tag, extension
suffix and bundled libraries, then install the same wheel into fresh environments
and run HDF5, text and memory tests with NumPy 1.23.5 and NumPy 2.x. Test on a
host without the container's HDF5 installation so an unbundled dependency cannot
hide a repair failure.
