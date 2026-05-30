# Checklist for making a new release

## Automated Release Check

Before making a release, run the automated release check to verify all files are properly updated.

### Subcommands

| Command | Description |
|---------|-------------|
| `source-check` | Version sync, changelog entries, desktop file, packaging configs |
| `translation-check` | Translation up-to-date (lupdate) + compilable (lrelease) |
| `platform-version-check` | Built artifact version (requires `--build-dir`) |
| `all` | Run all three checks in sequence (default) |

### Usage

```bash
# Option 1: Direct script (all checks, no build)
./scripts/release-check all

# Option 2: Run individual checks
./scripts/release-check source-check
./scripts/release-check translation-check
./scripts/release-check platform-version-check --build-dir ./build

# Option 3: Using CMake (after configuring the build)
mkdir build && cd build
cmake .. -DGENERATE_TS=ON
cmake --build . -j$(nproc)
make release-check              # All checks
make release-source-check       # Source check only
make release-translation-check  # Translation check only
make release-platform-check     # Platform version check only
```

### CI/CD Integration

The release check runs automatically in CI on three platforms:

| Job | Runner | Checks |
|-----|--------|--------|
| `source-check` | `ubuntu-latest` | Source files consistency |
| `translation-check` | `ubuntu-24.04` | lupdate + lrelease validation |
| `platform-version-check-linux` | `ubuntu-24.04` | Build + `flameshot --version` |
| `platform-version-check-macos` | `macos-latest` | Build + Info.plist + `--version` |
| `platform-version-check-windows` | `windows-latest` | Build + PE FileVersion resource + `--version` |

### Checks Performed (ALL are hard failures)

1. **Source Check** (`source-check`):
   - Version synchronization across all files
   - Metainfo release entry with proper version and date format (YYYY-MM-DD)
   - Debian and RPM changelog first entry matches version
   - Desktop file has all required keys and proper placeholders
   - Windows resource file (`data/flameshot.rc`) uses CMake version defines
   - macOS Info.plist (`packaging/macos/Info.plist.in`) uses CMake version variables
   - Flatpak manifest uses release tag (not `branch: master`) with correct version
   - snapcraft.yaml version matches source version

2. **Translation Check** (`translation-check`):
   - Runs `lupdate` to scan source code for translatable strings
   - Compares message-by-message (XML parse, not timestamp) to verify `.ts` files are in sync
   - Runs `lrelease` to verify all `.ts` files can be compiled to `.qm`
   - If `--build-dir` provided: SHA256 hash comparison of build `.qm` files with freshly compiled ones

3. **Platform Version Check** (`platform-version-check`):

   **Linux** (`ubuntu-24.04`):
   - Builds project with `-DGENERATE_TS=ON`
   - Runs `flameshot --version` and verifies output matches CMake version

   **macOS** (`macos-latest`):
   - Builds project with `-DGENERATE_TS=ON`
   - Parses `flameshot.app/Contents/Info.plist` for `CFBundleVersion` and `CFBundleShortVersionString`
   - Runs `flameshot --version` and verifies output

   **Windows** (`windows-latest`):
   - Builds project with `-DGENERATE_TS=ON`
   - Reads PE version resource using Win32 API (`GetFileVersionInfoW` + `VerQueryValueW`)
   - Verifies `FileVersion` and `ProductVersion` match CMake version
   - Runs `flameshot.exe --version` and verifies output

## Manual Steps (after release check passes)

These are the code changes that need to take place:
- [ ] Update version in `CMakeLists.txt`
- [ ] Update version and changelog at `packaging/debian/changelog`
- [ ] Update version and changelog at `packaging/rpm/flameshot.spec`
- [ ] Update `data/appdata/flameshot.metainfo.xml`
- [ ] Run `./scripts/release-check` to verify all changes
- [ ] Commit and push to a PR
- [ ] Merge PR to main
- [ ] Create and push git tag on main
- [ ] Manually retrigger the Github actions so it uses the latest git tag 

These are the steps for actually making the release:
- [ ] Download all binaries from CI run started from PR related to code changes shown above
- [ ] Create sha256 for each binary and compare against sha256 shown in the CI to verify there was no corruption or inserted malware
- [ ] Create a new "New Release" in Github and explain changes in release notes
- [ ] Upload all binaries and sha's
- [ ] Update flatpak manifest for Flathub: https://github.com/flathub/org.flameshot.Flameshot
- [ ] Push snapcraft edge release to stable
- [ ] If this is a major release coordinate with sign path on signed windows binaries
- [ ] Update change log on [website](https://github.com/flameshot-org/flameshot-org.github.io/) `data/changelog.md`
- [ ] Update version on [website](https://github.com/flameshot-org/flameshot-org.github.io/blob/master/_coverpage.md)
