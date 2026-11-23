# AGENTS.md

## Branch target

This is the `1.4` branch of the ClamAV Windows port. It always builds the 32-bit MinGW legacy configuration for Windows 98. The parent sets `CLAMWIN_WINDOWS_VERSION=0x0400` and includes the compatibility layer unconditionally. The matching upstream line is `upstream/rel/1.4` in the `clamav` submodule.

Use the existing `build/` directory when its CMake cache matches this branch. For a fresh x86 build, run from the repository root.

```sh
cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE=cmake/toolchain-mingw-x86.cmake -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
```

## ClamAV releases

1. Treat the `clamav` directory as a separate Git repository. Use the parent branch's recorded gitlink as the previous port tip (`git rev-parse HEAD:clamav`). Fetch `upstream` in the submodule and identify the commit for the new release, including any upstream follow-up fixes requested for that release.
2. Find where the previous port series diverged from upstream. Review the commits after that base in oldest-first order, including the first port commit and any later port fixes. A merge base with the new upstream tip is a starting point. Confirm the range against the previous release history or any user-supplied endpoints.
3. Set `new_release` to the new version, `release_base` to the chosen upstream commit, and `old_base` to the commit immediately before the first selected port commit. Use the last selected port commit as `old_tip`. Create the release branch and apply the port series from the repository root.

   ```sh
   git -C clamav switch -c "$new_release" "$release_base" &&
     git -C clamav format-patch --stdout --full-index "$old_base..$old_tip" |
     git -C clamav am --3way --keep-cr
   ```

   When resolving conflicts, keep upstream fixes and carry forward the port behavior. Check for changes already implemented by upstream and preserve each file's line endings. Stage the resolution and run `git -C clamav am --continue`. Compare the completed series with `git -C clamav range-diff "$old_base..$old_tip" "$release_base..HEAD"`.

4. Verify the build with the configuration for this branch. Keep the release version in sync in `CMakeLists.txt`, `include/clamav-config.h`, `resources/clamav.rc`, and `README.md`. Check the soname or ABI definitions if the upstream release changes them. Commit the updated `clamav` gitlink and release metadata together in the parent.

## Dependency updates

1. Check the pinned commit and the working tree of the affected `3rdparty/` submodule. Select the requested release or fork commit and account for the port's existing patches. Commit any necessary changes to dependency sources in that submodule before staging its gitlink in the parent.
2. Build with the new checkout. If compilation or linking fails, compare the old and new API, source layout, and build options. Adjust the relevant `cmake/` module or compatibility sources when needed, then rebuild the affected targets. Compare DLL imports when an update adds Windows API calls.
3. Update the dependency version in the `README.md` list and preserve its line endings. Include the gitlink, the README entry, and any required integration changes in the parent commit. When backporting a dependency update between branches, adapt the integration changes to the destination branch's build. When publishing, make the referenced submodule commit available on its remote before publishing the parent gitlink.

## Windows 98 integration

- Preserve the Win9x behavior in `src/legacy/opencow/`, `src/legacy/4.0/`, and `cmake/legacy.cmake`. An x86 cross-build checks compilation and linking. Changes to file handling, DLL imports, or the updater also benefit from a smoke test on Windows 98 SE. Report Wine checks as Wine checks.
- `cmake/curl.cmake` applies `patches/curl-win9x.diff` during configuration. A curl submodule with that patch applied can be locally dirty. Before updating curl, distinguish that patch from other local edits, verify it applies to the new release, and retain the legacy HTTP/HTTPS configuration, resolver settings, and CA bundle generation.
- When checking FreshClam updates, use an isolated copy of the database directory. Exercise incremental CDIFFs when they are relevant to the change because downloading a full CVD can succeed after a CDIFF failure.
