# SWIG ABI3 wheels: rollout and issue drafts

The implementation branch is `swig-abi3-wheels`. Split the work into the two
PRs below and merge both before the next wheel publication. PR 1 changes the
artifact contract; the existing publishing pipeline still expects the old
contract. The publishing workflow and manylinux script are deliberately
unchanged in PR 1.

## Compatibility decisions and release notes

- The standalone Python package now requires CPython 3.10 or newer, replacing
  the declared 3.6 minimum. Older interpreters must use a previous TREXIO
  release. No legacy per-minor wheels are added by this change.
- `Py_LIMITED_API=0x030A0000`, the `.abi3.so` extension suffix and the
  `cp310-abi3` wheel tag must agree. The floor follows the Stable ABI version
  of `PyUnicode_AsUTF8AndSize` used by the string-list typemap.
- As of 14 November 2026, both 3.10 and 3.9 are upstream EOL:
  [3.10 ended on 1 October 2026](https://peps.python.org/pep-0619/), and
  [3.9 ended on 31 October 2025](https://peps.python.org/pep-0596/).
  The 3.10 ABI floor preserves compatibility with existing environments; it
  does not recommend running an unsupported interpreter. Choosing 3.11 instead
  would exclude 3.10 users and require changing the macro, tag, metadata and
  tests together. [3.11 receives security fixes until October 2027][python-versions].
- SWIG 4.2 introduced [Stable ABI support][swig-abi]. Regenerate wrappers with
  4.2 or newer when preparing wheels or Python sdists. Installing an sdist
  requires no SWIG. A compile-time guard rejects older generated wrappers
  when building with the Limited API. Native Autotools/CMake builds retain
  their existing generator requirements and interpreter-specific modules.
- Build with NumPy >=2.0, including builds without PEP 517 isolation. NumPy
  has its own C ABI; CPython ABI3 alone does not cover it. The runtime minimum
  is NumPy 1.23.5, with tests against that version and NumPy 2.x, following
  [NumPy's guidance for downstream packages][numpy-abi].
- ABI3 still needs a wheel for each OS, CPU architecture and libc/deployment
  baseline. HDF5 and its transitive dependencies still need bundling/repair in
  published wheels. The existing Linux CI jobs use the system HDF5 runtime
  for the compatibility check; manylinux and macOS repair remain in PR 2.
- Ordinary GIL-enabled CPython is covered. These wheels do not support
  free-threaded CPython or establish PyPy compatibility.
- No TREXIO schema, public API, data-order convention or org template changes
  are needed. Edit the tracked SWIG interface, not generated wrappers; build
  regeneration produces the changed C code locally.

[python-versions]: https://devguide.python.org/versions/
[swig-abi]: https://www.swig.org/Doc4.2/Python.html#Python_stable_abi
[numpy-abi]: https://numpy.org/doc/stable/dev/depending_on_numpy.html

## Local validation

The results below are from the original 14 November 2026 implementation.
The CI simplification proposed on 31 December 2026 has not been run locally.

Validation used a disposable source tree, GCC 11.4, HDF5 1.10.7 and SWIG 4.2.1.
No generated files were added to the working branch.

The default `python -m build` path successfully built an sdist and then
`trexio-2.6.2-cp310-abi3-linux_x86_64.whl` from it. The wheel's SHA256 was
`c1ed9ec0d91a2fe3cbadeaf71b26603cf40c141559c64b878460f3ef902388d0`.
The workflow's archive/metadata assertions passed, and `abi3audit --strict`
reported one extension, zero version mismatches and zero ABI violations.

The exact same HDF5 wheel was installed without rebuilding in these environments:

| CPython | NumPy | Python API suite, including HDF5, text and memory |
| --- | --- | --- |
| 3.10.12 | 1.23.5 | 59 passed |
| 3.10.12 | 2.2.6 | 59 passed |
| 3.12.14 | 2.5.4 | 59 passed |
| 3.14.7 | 2.5.4 | 59 passed |

Each interpreter loaded `_pytrexio.abi3.so` from its installed package. A
separate non-HDF5 wheel built from the same sdist also passed strict ABI
auditing and all 32 text/memory tests on CPython 3.10.12 with NumPy 2.2.6.
The suites emitted the existing SWIG proxy-type deprecation warnings.

The debug Autotools build passed all 33 compiled C/Fortran tests on each of
two `make -j2 check` runs. An old wrapper generated with the system SWIG 4.0.2
was rejected by the new Limited API guard with the expected diagnostic.
`tools/check-coding-conventions.sh` reported no changed C/H files, as the
binding changes are in the SWIG input. `git diff --check`, the workflow YAML
and embedded Python syntax checks, and pre-commit on all changed files passed.

`pre-commit run --all-files` failed on existing trailing whitespace and final
newlines; running it against unchanged HEAD reproduced both failures. Those
whole-tree checks were run in a disposable clone so their automatic fixes did
not affect this branch. Linux wheels here are unrepaired local test artifacts;
manylinux/macOS repair, GitHub Actions execution and publication remain to be
validated by CI and PR 2.

## Ticket 1 / PR 1: Build and prove Stable ABI wheels with the existing SWIG bindings

### Problem

The standalone setuptools extension compiles against the full CPython API and
produces interpreter-specific wheels. For example, a `cp310-cp310` wheel cannot
be installed on Python 3.12, even though the TREXIO API is unchanged. Merely
changing the tag would misrepresent compatibility: the custom string-list
typemap uses `PyUnicode_AsUTF8`, which is outside the Stable ABI, and wrappers
generated by SWIG before 4.2 do not support the Limited API.

### Proposed scope

Enable the CPython 3.10 Limited API and `py_limited_api=True` in both setuptools
extension branches, and set `bdist_wheel.py_limited_api=cp310`. Raise both
standalone Python metadata declarations to 3.10. Require NumPy >=2.0 for builds
and NumPy >=1.23.5 at runtime. Read version metadata from the staged `trexio`
package, which is included in the sdist; the old `pytrexio/_version.py` path is
absent from that archive and prevents building a wheel from it.

Replace the custom typemap call with `PyUnicode_AsUTF8AndSize`, propagate
conversion errors, and reject pre-4.2 wrappers in Limited API builds. Add
nearby documentation explaining the borrowed buffer's lifetime. Regenerate
with the selected SWIG in ordinary test CI, which previously installed SWIG
after generating the wrappers. Commit no generated C sources.

Extend the existing Ubuntu CI jobs. Keep their CPython 3.10
`make python-install` and `make python-test` steps, then strictly audit the
final SWIG 4.3 wheel using its `cp310-abi3` filename. Run those existing SWIG
4.3 tests with NumPy 1.23.5 to retain the runtime-floor check; the SWIG 4.2.1
tests retain NumPy 2.x. Set up Python 3.12 in the same job, create a fresh
virtual environment, install that exact wheel with binary-only installation,
verify the installed extension suffix, and run `make python-test` again.
No second build, artifact transfer, extra matrix or separate workflow is needed.

### Acceptance criteria

- The existing Python 3.10 build produces a `cp310-abi3` wheel containing
  `trexio/_pytrexio.abi3.so` and declaring Python >=3.10.
- `abi3audit --strict` reports no ABI violations or version mismatches.
- Binary-only installation of that same artifact succeeds on Python 3.12
  without rebuilding; imports resolve the installed ABI3 extension.
- The existing Python API tests pass with HDF5 and text, and the memory
  backend test passes. Both NumPy 1.23.5 and NumPy 2.x are exercised.
- Both HDF5 and non-HDF5 setuptools branches use the same ABI settings.
- The documentation states the support change and portability limits.
- `.github/workflows/build-wheels.yml` and
  `python/build_manylinux_wheels.sh` are unchanged.

### PR description draft

The standalone SWIG bindings now build `cp310-abi3` wheels, allowing one binary
per platform to run on CPython 3.10 and newer. Replace the string typemap's
non-Stable-ABI call, reject older SWIG wrappers in Limited API builds, and
align the compiler settings, extension suffix, wheel tag and package metadata.
Build with NumPy 2.x and retain NumPy 1.23.5 runtime compatibility.

Extend the existing CI jobs to audit the wheel built by `make python-install`
on Python 3.10 and install that same artifact on Python 3.12. Reuse
`make python-test` on both interpreters and exercise both NumPy ABI families.
CI explicitly regenerates wrappers with its selected SWIG. Generated wrappers
are not committed; no org-mode source changes are needed.

The publishing pipeline migration is tracked separately in ticket 2 and must
land before publishing wheels with this configuration. Attach local validation
results when opening the PR.

## Ticket 2 / PR 2: Publish one audited ABI3 wheel per platform target

### Problem

After PR 1, the release pipeline's assumptions no longer match the produced
artifacts:

- The manylinux script loops over 3.8, 3.9 and 3.10–3.14. Builds on 3.8/3.9
  conflict with the new Python minimum, and repeated builds on newer minors
  duplicate a single platform artifact.
- Repair, install and move globs interpolate `${CPYTHON}` twice, looking for
  names such as `cp310-cp310`. They cannot match a `cp310-abi3` wheel.
- The macOS matrix includes `cp39` and independently rebuilds the same ABI3
  wheel under multiple Python minors. Downloading those artifacts for
  publication risks filename collisions rather than providing extra coverage.
- A correct filename does not prove that repaired, dependency-bundled wheels
  satisfy the advertised ABI or install on another Python minor.

### Proposed scope

Depend on PR 1. Update only the wheel release orchestration and its helpers;
reuse the compatibility contract already established there.

Build once using CPython 3.10 for each existing target: Linux x86_64/aarch64
with manylinux2014 and manylinux_2_28, plus macOS x86_64 and arm64. Preserve
the platform coverage and deployment baselines. Ensure a 3.10 build interpreter
is available on macOS arm64; the old matrix excluded that pairing. If a newer
build interpreter is necessary, verify it produces the same 3.10 ABI floor
instead of silently raising that floor.

Replace per-minor filename globs and artifact names with explicit ABI3 names.
Keep repair/bundling, then inspect and strictly audit every repaired wheel.
Install each exact repaired artifact on the ABI floor and newer supported
CPython versions, running tests with HDF5, text and memory. Where feasible,
exercise every supported minor; include a NumPy 1.x floor test and NumPy 2.x.
Do not rebuild during installation tests.

Keep artifacts tied to the triggering source commit/run: the downloaded Python
sdist must belong to the same commit, rather than whichever successful CI run
is found most recently. Confirm its wrappers were generated with SWIG >=4.2.
Retain the existing trusted-publishing model and require all repair, audit and
runtime checks to succeed before publication. Test artifact collection without
uploading a release first.

### Acceptance criteria

- One wheel per platform target is built, repaired, audited and collected;
  there are no obsolete 3.8/3.9 lanes or duplicate filename collisions.
- Every final artifact retains `cp310-abi3` and its intended platform tags;
  repair bundles the required native libraries without raising platform floors.
- Every repaired wheel passes strict ABI auditing and is installed unchanged
  on multiple Python minors on its target architecture.
- Backend and NumPy compatibility tests pass for those installed artifacts.
- Source-artifact provenance is checked against the triggering commit/run.
- A publication rehearsal collects the expected unique artifacts and the
  sdist; failed audits or runtime tests prevent publishing.

### PR description draft

Migrate wheel publication to the `cp310-abi3` artifact contract introduced by
PR 1. Build once per existing platform target, replace per-interpreter globs,
preserve native dependency repair, and audit/test every final wheel before
publication. Reuse each repaired wheel across Python versions and collect
unique artifacts from the triggering source revision.
