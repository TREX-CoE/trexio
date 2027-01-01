# PR 2: ABI3 wheel release implementation and remaining actions

Updated 1 January 2027. Branch: `abi3-wheel-release`, rebased onto
`origin/swig-abi3-wheels` at `4d75cb2`.

## Executive summary

The proposed implementation uses the existing cibuildwheel 3.2.1 action for
Linux and macOS, builds one `cp310-abi3` wheel for each of the six existing
platform targets, and tests each repaired artifact on CPython 3.10, 3.12 and
stable 3.14. Fresh environments exercise NumPy 1.23.5 on 3.10 and NumPy 2.x on
all three Python versions, with HDF5, text and memory coverage.

All six build lanes must pass before collection. Collection checks filenames,
platforms, versions and metadata, and creates a single release artifact with
six wheels and the original sdist. **Publication is disabled for the first CI
run.** After successful tests, enable Test PyPI for a publication rehearsal;
production promotion comes afterwards.

No local tests or wheel builds were run. CI execution, macOS deployment/repair
compatibility and ARM image contents remain unverified. No image repository
files were modified. The rollout document removed from PR 1 is not restored.

## Image evidence supplied by the maintainer

Source: `/home/q-posev/hdf5-on-manylinux/manilinux-images-analysis-summary.out`.
The report covers the two x86_64 images only:

| Image suffix | Digest | Relevant contents |
| --- | --- | --- |
| `2014_x86_64` | `sha256:bfe3302544af2a73d21173057c35e03a7feaa8b88acf172b65878015c923a806` | CPython 3.10.18, 3.12.11, 3.13.5, 3.14.0b3; HDF5 1.12.3; auditwheel 6.4.0 |
| `2_28_x86_64` | `sha256:154daaad418bff8a23ad07937b6e3a52a0a4da1a25ec04fd6dcd4a653ea4e1d0` | Same interpreter/HDF5/auditwheel versions |

Both were built on 6 July 2025. HDF5's reported shared dependencies resolved,
including libsz, libaec and zlib. These images contain the required 3.10 build
interpreter, so rebuilding is not necessary just to build ABI3 wheels.
Their 3.14 installations are beta versions and must not stand in for stable
3.14 runtime validation. Host-side tests use actions/setup-python to obtain
stable interpreters, independently of the image inventory.

The workflow pins the supplied x86_64 digests. ARM image references retain their
existing `latest` tags until matching inspection results/digests are supplied.
A preflight checks Python 3.10, HDF5 headers/configuration and auditwheel before
each Linux build. CI logs the pulled image's digest. Pin the ARM digests once
verified; do not infer them from the x86_64 report.

## Implemented changes

- `.github/workflows/build-wheels.yml`: one six-platform cibuildwheel matrix,
  native runners, one 3.10 build per lane, explicit Linux repair policy, macOS
  HDF5 cache/deployment settings, final-artifact audits and repeated runtime
  installation tests. No obsolete 3.8/3.9 build lanes remain.
- `.github/scripts/check_wheels.py`: checks artifact counts, ABI and platform
  tags, installed-extension archive name, bundled-library presence, common
  versions, matching sdist version and SHA256 values.
- `.github/scripts/test_wheel.py`: installs one exact repaired wheel with
  binary-only dependency installation into fresh environments, verifies the
  installed ABI3 extension and backend availability, runs both test modules
  from the matching repository checkout with `--all`, and verifies the wheel
  checksum remains unchanged. Tests and fixtures need not come from the sdist.
- `python/build_manylinux_wheels.sh`: removed. Both OS families now share the
  cibuildwheel build/repair mechanism rather than retaining a second Bash
  implementation of the same process.
- `docker/README.md`: replaces the old script instructions with a host-side
  cibuildwheel invocation and final-artifact validation commands.

The Python-only sdist is the common wheel input; no TREXIO regeneration,
SWIG installation or preliminary `make python-install` is needed in the wheel
jobs. PR 1's compile-time guard rejects an sdist containing an old SWIG wrapper.
The repository checkout supplies `python/test` at the triggering source commit;
no changes to `python/MANIFEST.in` are required for these checks.

## Scope of the deferred work

A larger release-trigger/provenance redesign and a manual-run interface are
deferred, as requested. The existing successful `TREXIO CI` / master / commit
marker mechanism remains. The misleading tag condition on `workflow_run` was
removed; this flow requires `[wheel build]` in the triggering master commit.

Two small correctness fixes remain in this PR: checkouts use the triggering
SHA, and every source download names the triggering run ID. Without those,
macOS/Linux can build different sources and the publisher can collect a newer
archive than the one tested. This is a small binding of existing inputs, not a
new trigger or approval system. Official download-artifact supports cross-run
retrieval with `run-id` and a token with artifact read permission.
[Cross-run download documentation](https://github.com/actions/download-artifact#download-artifacts-from-other-workflow-runs-or-repositories)

The workflow keeps its existing SHA-pinned cibuildwheel 3.2.1 release, whose
documented build identifiers include CPython 3.10 on these OS/architectures.
Strict ABI auditing is explicit after native dependency repair; it does not
assume features from newer cibuildwheel documentation exist in this release.
[Versioned cibuildwheel documentation](https://cibuildwheel.pypa.io/en/v3.2.1/options/)

## Platform and dependency limits to verify in CI

- Preserve intended deployment floors: manylinux2014, manylinux_2_28, macOS
  10.9 Intel and 11.0 ARM. Archive checks reject a repaired wheel whose tags
  lose the required minimum. A toolchain/HDF5 dependency unable to meet the
  requested baseline must fail; changing the baseline needs an explicit decision.
- macOS uses the runner's clang, with the deployment target set before HDF5 and
  wheel compilation. Cache keys include architecture, runner, HDF5 version,
  deployment target and a toolchain revision field. If runner toolchain changes
  invalidate the cached build, increment that revision.
- Linux runtime tests run on the host without the image's HDF5 prefix. macOS
  tests temporarily hide the HDF5 installation prefix, restoring it afterwards.
  This checks that native dependency repair supplied the needed libraries.
- NumPy's ABI is separate from CPython ABI3. The lower runtime version is tested
  only on Python 3.10; modern Python versions use NumPy 2.x binary wheels.
- All runtime tests use isolated Python mode and a temporary working directory
  outside the sources. HDF5/text/memory availability is asserted before pytest;
  optional-backend skipping cannot make a release lane pass.
- The matrix deliberately builds only manylinux/macOS identifiers, avoiding
  accidental musllinux builds from a broad `cp310-*` selector.

## Actions for the maintainer and next implementation steps

1. Supply equivalent ARM image results and digests, or inspect the first ARM CI
   preflight. No x86_64 image rebuild is required for the selected build version.
2. Review this diff, then run the changed wheel workflow in CI with publication
   disabled. It currently has the existing master `workflow_run` trigger, so
   ordinary PR pushes do not exercise it. A temporary validation trigger or a
   dedicated manual-run follow-up is needed to exercise a non-default branch
   before merge. Do not mistake a passing ordinary TREXIO CI run for wheel CI.
3. Resolve build, audit or runtime failures in the six lanes. Require collection
   to produce six unique wheels plus one matching sdist, with every lane green.
4. After those checks pass, configure the Test PyPI trusted publisher for this
   repository/workflow (and environment if used). Test PyPI registration is
   separate from production PyPI. Choose an unused release version; artifact
   filenames already published there cannot be overwritten.
5. For the Test PyPI run, uncomment the existing Test PyPI step, comment the
   production step and remove `false &&` from the publisher job condition.
   Keep the repository restriction and all build/test/collection dependencies.
   This activation is intentionally not performed before the first CI results.
6. Verify installation of the Test PyPI wheel with `--only-binary=:all:` and
   `--no-deps`, installing NumPy separately from production PyPI beforehand.
   This avoids relying on the incomplete Test PyPI dependency index. Exercise
   the same backend tests and multiple runtimes against the downloaded wheel.
7. Promote to production only after the rehearsal succeeds: restore the
   production publication step and comment the Test PyPI step. Keep all gates.
   Follow up separately on broader release selection/manual-run/provenance
   hardening and image maintenance.

Trusted publishing remains the upload mechanism. OIDC permission exists only
on the publication job. No credentials were changed and no release was uploaded.
