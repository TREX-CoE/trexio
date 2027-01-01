
# TREXIO Python API

[![PyPI version](https://badge.fury.io/py/trexio.svg)](https://badge.fury.io/py/trexio)
[![Binder](https://mybinder.org/badge_logo.svg)](https://mybinder.org/v2/gh/TREX-CoE/trexio-tutorials/HEAD)

TREXIO provides a Python API, which enables interactive calls to the library.
It facilitates the development of interfaces between different codes and
can be used to convert data from one input/output file format into another.


## Requirements

- CPython (>= 3.10)
- numpy (>= 1.23.5)

The standalone package builds a `cp310-abi3` wheel containing
`_pytrexio.abi3.so`. One wheel can be installed on CPython 3.10 and newer for
the same operating system, architecture and libc target. Free-threaded Python
builds are not covered by this ABI. NumPy has its own ABI: build with NumPy
2.0 or newer to support both NumPy 1.23.5 and NumPy 2.x at runtime.

When preparing a Python source distribution from a Git checkout, configure
with SWIG 4.2 or newer on `PATH` and regenerate the wrappers before staging with
`make python/trexio/pytrexio.py`. Published source distributions already contain
the wrapper, so installing them does not require SWIG. After building a wheel,
run `abi3audit --strict dist/trexio-*.whl`; the filename alone does not prove
Stable ABI compatibility. Autotools and CMake installations still build a
module for their selected interpreter; the ABI3 settings apply to the
standalone setuptools build.

## Installation from PyPI

In short, you can run the following command:

`pip install trexio`

However, it is good practice to first check for updates of the build-system packages. This can be achieved by running

`python -m pip install --upgrade pip setuptools build wheel`

**Note: we highly recommend to use virtual environments to avoid compatibility issues and to improve reproducibility.**
For more details, see the corresponding part of the [Python documentation](https://docs.python.org/3/library/venv.html#creating-virtual-environments).


## Additional requirements (for installation from source)

- C compiler 	  (gcc/icc/clang)
- HDF5 library	(>= 1.8) [required by default, see below]
- pkgconfig     (Python package)
- build         (Python package)
- pytest        (Python package)

Source builds require HDF5 by default. The build first checks `H5_CFLAGS` and
`H5_LDFLAGS`, then tries `pkg-config`. If neither discovers HDF5, installation
fails with instructions instead of silently building without the HDF5 back end.

If HDF5 is installed but not found, pass the flags explicitly:

```
H5_CFLAGS="-I/usr/include" H5_LDFLAGS="-L/usr/lib64 -lhdf5" pip install trexio
```

To explicitly exclude HDF5 and build with the text and in-memory back ends, use:

```sh
TREXIO_PYTHON_EXCLUDE_HDF5=1 python -m pip install .
```

For an installation from PyPI, force a source build and bypass cached wheels
so the requested build option takes effect:

```sh
TREXIO_PYTHON_EXCLUDE_HDF5=1 python -m pip install trexio --no-binary=trexio --no-cache-dir
```

This setting skips HDF5 discovery even when HDF5 is installed or `H5_*` flags
are set. It retains the in-memory back end. Opening an HDF5 file then fails
with `TREXIO_BACK_END_MISSING`; programs can check availability with
`trexio.pytrexio.trexio_has_back_end(trexio.TREXIO_HDF5)`.

`setup.py` reads `TREXIO_PYTHON_EXCLUDE_HDF5` at build time. Only the value `1`
disables HDF5; leave it unset or set it to `0` to require HDF5. This variable
affects source builds and cannot change an already built wheel. Creating a
source distribution or preparing package metadata does not require HDF5.

## Building the Python API from the build systems

The instructions below build the module with `pip`, which compiles its own copy
of the C library. If you are already building TREXIO from source, the Autotools
and CMake builds can produce the same module linked against the library they
just built — see "Python API" in the top-level
[README](https://github.com/TREX-CoE/trexio#python).

## Installation from source

1. Download the `trexio-<version>.tar.gz` file with the latest Python API
2. `gzip -cd trexio-<version>.tar.gz | tar xvf -`
3. `cd trexio-<version>`
4. `pip install -r requirements.txt` (this installs all required python dependencies)
5. Export custom environment variables needed for the installation following the procedure below and replacing `/path/to/hdf5/` with your paths.
The following two steps can be skipped if HDF5 is properly configured for `pkg-config` (i.e. if executing `pkg-config --libs hdf5` returns a list of options).
   - `export H5_CFLAGS=-I/path/to/hdf5/include`
   - `export H5_LDFLAGS=-L/path/to/hdf5/lib`
On MacOS where HDF5 is installed with homebrew (i.e. `brew install hdf5`), one can use the following:
   - `export H5_CFLAGS="-I$(brew --prefix hdf5)/include"`
   - `export H5_LDFLAGS="-L$(brew --prefix hdf5)/lib"`
6. `pip install .` (this installs `trexio` in your environment)
7. `cd test && python -m pytest -v test_api.py` (this executes several tests that verify the installation)

You are ready to go!

**Note:**
installation based on `pip` compiles its own C extension (shared library) called `pytrexio`.
This extension is built from the TREXIO source files coupled to the wrapper code generated by [SWIG](http://www.swig.org/).
The compiler options during this installation may differ from the ones used to compile the primary TREXIO API in C.
Furthermore, custom compiler flags provided to `./configure` or `make` are not applied to the Python API.


## Examples

An interactive Jupyter notebook called `tutorial_benzene.ipynb` is provided in the `examples` directory.
The notebook can be lauched either locally (see [next section](#Running-the-notebook) for details) or using [pre-built environment on Binder](https://mybinder.org/v2/gh/TREX-CoE/trexio-tutorials/HEAD?filepath=notebooks%2Ftutorial_benzene.ipynb).

Jupyter can be installed using `pip install jupyter`. If you are not familiar with it, feel free to consult the [Jupyter documentation](https://jupyter-notebook.readthedocs.io/en/stable/notebook.html).


### Running the notebook

The example notebook can be launched using the following command:

`jupyter notebook tutorial_benzene.ipynb`


### Additional steps needed to run a custom virtual environment in Jupyter notebooks

In some cases, it may happen that the Jupyter kernels in the activated virtual environment (e.g. `myvenv`) still point to the system-wide python binaries and not to the environment ones.
This will result in `ImportError` when importing `trexio` in the notebook cell. In order to avoid this, the `myvenv` has to be installed as an additional kernel.
This requires `ipykernel` python package, which usually comes together with the Jupyter installation. If this is not the case, run `pip install ipykernel`.
You can install `myvenv` as a kernel by executing the following command:

`python3 -m ipykernel install --user --name=myvenv`

Now you can launch a Jupyter notebook. Once it is open, make sure that your virtual environment is selected as the current kernel.
If this is not the case, try this:

1. Press the `Kernel` button in the navigation panel
2. In the output list of options select `Change kernel`
3. Find the name of your virtual environment (e.g. `myvenv`) in the list and select it

That's it, you have activated the custom virtual environment called `myvenv` in your notebook.

To uninstall the kernel named `myvenv`, execute the following command:

`jupyter kernelspec uninstall myvenv`
