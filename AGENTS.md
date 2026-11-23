# AGENTS.md

## Branch target

This is the `1.5` branch of the ClamAV Windows port. It supports modern x64 MSVC builds for Windows 7 and later, as well as MinGW builds. `ENABLE_LEGACY` defaults to `OFF`. For legacy MinGW builds, enable it explicitly. The supported legacy paths are x86 down to NT4 and x64 for Windows XP and later. The matching upstream line is `upstream/rel/1.5` in the `clamav` submodule.

Reuse a CMake build directory when its cache matches the branch, compiler, architecture, and legacy setting. Use separate directories for different profiles. For legacy MinGW x86, run from the repository root. For x64, use `cmake/toolchain-mingw-x64.cmake` and a separate build directory.

```sh
cmake -S . -B build-legacy-x86 -DCMAKE_TOOLCHAIN_FILE=cmake/toolchain-mingw-x86.cmake -DCMAKE_BUILD_TYPE=Release -DENABLE_LEGACY=ON
cmake --build build-legacy-x86 --parallel
```

For modern MSVC x64, use a Visual Studio generator.

```powershell
cmake -S . -B build-msvc -A x64 -DENABLE_LEGACY=OFF
cmake --build build-msvc --config RelWithDebInfo --parallel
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

## Toolchain and legacy integration

- Keep legacy shims and dependency workarounds under the applicable legacy conditions. Check the corresponding modern build when a change touches shared CMake or sources. For changes that differ between x86 and x64 or between MinGW and MSVC, verify the affected profiles and report which ones were built.
- For OpenSSL updates, check the compiler- and architecture-specific library paths in `cmake/openssl.cmake`. For dependency changes that introduce system APIs, verify the legacy fallback and the modern link separately.
- For curl updates, preserve HTTP/HTTPS and check the conditional legacy resolver, Windows API, and CA bundle settings in `cmake/curl.cmake`.
