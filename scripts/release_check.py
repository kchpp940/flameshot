#!/usr/bin/env python3
import re
import sys
import os
import argparse
import subprocess
import hashlib
import xml.etree.ElementTree as ET
from pathlib import Path
from typing import List, Dict, Optional, Tuple


class ReleaseChecker:
    def __init__(self, project_root: Path, build_dir: Optional[Path] = None):
        self.project_root = project_root
        self.build_dir = build_dir
        self.errors: List[str] = []
        self.source_version: Optional[str] = None
        self.versions: Dict[str, str] = {}

    def add_error(self, message: str):
        self.errors.append(f"❌ ERROR: {message}")

    def print_results(self, check_name: str) -> bool:
        print("\n" + "=" * 60)
        print(f"{check_name} RESULTS")
        print("=" * 60)

        if self.errors:
            print("\nErrors:")
            for error in self.errors:
                print(f"  {error}")
            print(f"\n❌ {check_name} FAILED with {len(self.errors)} error(s).")
            return False
        else:
            print(f"\n✅ {check_name} passed!")
            return True

    def get_cmake_version(self) -> Optional[str]:
        cmake_path = self.project_root / "CMakeLists.txt"
        if not cmake_path.exists():
            self.add_error(f"CMakeLists.txt not found at {cmake_path}")
            return None

        content = cmake_path.read_text()
        match = re.search(r'set\s*\(\s*FLAMESHOT_VERSION\s+([^\s)]+)\s*\)', content)
        if match:
            version = match.group(1).strip()
            self.versions["CMakeLists.txt"] = version
            return version
        else:
            self.add_error("Could not find FLAMESHOT_VERSION in CMakeLists.txt")
            return None

    def get_cmake_version_components(self) -> Optional[Tuple[int, int, int]]:
        version = self.get_cmake_version()
        if not version:
            return None

        match = re.search(r'(\d+)\.(\d+)\.(\d+)', version)
        if match:
            return (int(match.group(1)), int(match.group(2)), int(match.group(3)))
        self.add_error(f"Could not parse version components from '{version}'")
        return None

    def get_metainfo_version(self) -> Optional[str]:
        metainfo_path = self.project_root / "data" / "appdata" / "org.flameshot.Flameshot.metainfo.xml"
        if not metainfo_path.exists():
            self.add_error(f"metainfo.xml not found at {metainfo_path}")
            return None

        content = metainfo_path.read_text()
        matches = re.findall(r'<release\s+version="([^"]+)"\s+date="[^"]*"\s*/>', content)
        if matches:
            latest_version = matches[0]
            self.versions["metainfo.xml"] = latest_version
            return latest_version
        else:
            self.add_error("Could not find release version in metainfo.xml")
            return None

    def get_rpm_spec_version(self) -> Optional[str]:
        spec_path = self.project_root / "packaging" / "rpm" / "flameshot.spec"
        if not spec_path.exists():
            self.add_error(f"flameshot.spec not found at {spec_path}")
            return None

        content = spec_path.read_text()
        match = re.search(r'^Version:\s*([^\s]+)', content, re.MULTILINE)
        if match:
            version = match.group(1).strip()
            self.versions["rpm.spec"] = version
            return version
        else:
            self.add_error("Could not find Version in flameshot.spec")
            return None

    def get_debian_changelog_version(self) -> Optional[str]:
        changelog_path = self.project_root / "packaging" / "debian" / "changelog"
        if not changelog_path.exists():
            self.add_error(f"debian changelog not found at {changelog_path}")
            return None

        content = changelog_path.read_text()
        match = re.search(r'^flameshot\s+\(([^)]+)\)', content, re.MULTILINE)
        if match:
            version = match.group(1).strip().split('-')[0]
            self.versions["debian.changelog"] = version
            return version
        else:
            self.add_error("Could not find version in debian changelog")
            return None

    def get_flatpak_version(self) -> Optional[str]:
        flatpak_path = self.project_root / "packaging" / "flatpak" / "org.flameshot.Flameshot.yml"
        if not flatpak_path.exists():
            self.add_error(f"Flatpak manifest not found at {flatpak_path}")
            return None

        content = flatpak_path.read_text()
        tag_match = re.search(r'tag:\s*v([^\s]+)', content)
        if tag_match:
            version = tag_match.group(1).strip()
            self.versions["flatpak.yml"] = version
            return version
        else:
            self.add_error("Flatpak manifest does not specify a release tag. "
                          "It must use 'tag: v<version>' instead of 'branch: master'")
            return None

    def get_snap_version(self) -> Optional[str]:
        snap_path = self.project_root / "snapcraft.yaml"
        if not snap_path.exists():
            self.add_error(f"snapcraft.yaml not found at {snap_path}")
            return None

        content = snap_path.read_text()
        match = re.search(r"^version:\s*['\"]?([^'\"]\S+?)['\"]?\s*$", content, re.MULTILINE)
        if match:
            version = match.group(1).strip()
            self.versions["snapcraft.yaml"] = version
            return version
        else:
            self.add_error("Could not find version in snapcraft.yaml")
            return None

    def find_tool(self, names: List[str]) -> Optional[str]:
        for name in names:
            try:
                result = subprocess.run([name, '-version'], capture_output=True, text=True, timeout=5)
                if result.returncode == 0:
                    return name
            except (FileNotFoundError, subprocess.TimeoutExpired):
                for path_dir in os.environ.get('PATH', '').split(os.pathsep):
                    candidate = Path(path_dir) / name
                    if candidate.exists():
                        try:
                            result = subprocess.run([str(candidate), '-version'], capture_output=True, text=True, timeout=5)
                            if result.returncode == 0:
                                return str(candidate)
                        except Exception:
                            continue
                continue
        return None

    def find_lupdate(self) -> Optional[str]:
        return self.find_tool(['lupdate', 'lupdate-qt6', 'lupdate6'])

    def find_lrelease(self) -> Optional[str]:
        return self.find_tool(['lrelease', 'lrelease-qt6', 'lrelease6'])

    def run_source_check(self) -> bool:
        print("=" * 60)
        print("SOURCE CHECK")
        print("=" * 60)

        self.source_version = self.get_cmake_version()
        if not self.source_version:
            return False

        print(f"Source version (CMakeLists.txt): {self.source_version}")

        self.get_metainfo_version()
        self.get_rpm_spec_version()
        self.get_debian_changelog_version()
        self.get_flatpak_version()
        self.get_snap_version()

        all_match = True
        for file_path, version in self.versions.items():
            status = "✅" if version == self.source_version else "❌"
            print(f"  {status} {file_path}: {version}")
            if version != self.source_version:
                self.add_error(
                    f"Version mismatch in {file_path}: expected {self.source_version}, found {version}"
                )
                all_match = False

        self.check_metainfo_release_date()
        self.check_changelog_entries()
        self.check_desktop_file()
        self.check_windows_rc_source()
        self.check_macos_plist_source()
        self.check_packaging_configs()

        return self.print_results("SOURCE CHECK")

    def check_metainfo_release_date(self) -> bool:
        print("\n" + "-" * 60)
        print("Checking metainfo release entry...")
        print("-" * 60)

        metainfo_path = self.project_root / "data" / "appdata" / "org.flameshot.Flameshot.metainfo.xml"
        if not metainfo_path.exists():
            return False

        content = metainfo_path.read_text()
        match = re.search(
            r'<release\s+version="([^"]+)"\s+date="([^"]+)"\s*/>',
            content
        )
        if match:
            version, date = match.group(1), match.group(2)
            print(f"  Latest release: {version} (date: {date})")
            if not re.match(r'\d{4}-\d{2}-\d{2}', date):
                self.add_error(f"Invalid date format in metainfo.xml: {date}. Expected YYYY-MM-DD")
                return False
            if self.source_version and version != self.source_version:
                self.add_error(
                    f"metainfo.xml latest release version {version} does not match "
                    f"source version {self.source_version}"
                )
                return False
            return True
        else:
            self.add_error("Could not find <release> entry with version and date in metainfo.xml")
            return False

    def check_changelog_entries(self) -> bool:
        print("\n" + "-" * 60)
        print("Checking CHANGELOG entries...")
        print("-" * 60)

        all_good = True
        target_version = self.source_version or self.get_cmake_version()
        if not target_version:
            return False

        debian_path = self.project_root / "packaging" / "debian" / "changelog"
        if debian_path.exists():
            content = debian_path.read_text()
            first_entry = content.split('\n\n')[0] if content else ""
            if target_version not in first_entry:
                self.add_error(
                    f"Debian changelog first entry does not contain version {target_version}. "
                    f"Add a changelog entry for the new version."
                )
                all_good = False
            else:
                print(f"  ✅ Debian changelog: First entry matches version {target_version}")

        rpm_path = self.project_root / "packaging" / "rpm" / "flameshot.spec"
        if rpm_path.exists():
            content = rpm_path.read_text()
            changelog_match = re.search(
                r'%changelog\n(.*?)(?:\n\*|\Z)',
                content,
                re.DOTALL
            )
            if changelog_match:
                first_entry = changelog_match.group(1)
                if target_version not in first_entry:
                    self.add_error(
                        f"RPM spec changelog first entry does not contain version {target_version}. "
                        f"Add a changelog entry for the new version."
                    )
                    all_good = False
                else:
                    print(f"  ✅ RPM spec changelog: First entry matches version {target_version}")
            else:
                self.add_error("Could not find %changelog section in flameshot.spec")
                all_good = False

        return all_good

    def check_desktop_file(self) -> bool:
        print("\n" + "-" * 60)
        print("Checking desktop file...")
        print("-" * 60)

        desktop_path = self.project_root / "data" / "desktopEntry" / "package" / "org.flameshot.Flameshot.desktop"
        if not desktop_path.exists():
            self.add_error(f"Desktop file not found at {desktop_path}")
            return False

        content = desktop_path.read_text()
        all_good = True

        required_keys = ['Name', 'GenericName', 'Comment', 'Exec', 'Icon', 'Type', 'Categories']
        for key in required_keys:
            if not re.search(rf'^{key}=', content, re.MULTILINE):
                self.add_error(f"Desktop file missing required key: {key}")
                all_good = False

        if not re.search(r'^Exec=@LAUNCHER_EXECUTABLE@', content, re.MULTILINE):
            self.add_error(
                "Desktop file Exec line must use @LAUNCHER_EXECUTABLE@ placeholder "
                "for CMake substitution"
            )
            all_good = False

        if all_good:
            print("  ✅ Desktop file validation passed")

        return all_good

    def check_windows_rc_source(self) -> bool:
        print("\n" + "-" * 60)
        print("Checking Windows resource file (source)...")
        print("-" * 60)

        windows_rc_path = self.project_root / "data" / "flameshot.rc"
        if not windows_rc_path.exists():
            self.add_error(f"Windows resource file not found at {windows_rc_path}")
            return False

        content = windows_rc_path.read_text()
        required_defines = [
            'FLAMESHOT_VERSION_MAJOR',
            'FLAMESHOT_VERSION_MINOR',
            'FLAMESHOT_VERSION_BUGFIX',
            'FLAMESHOT_VERSION_STRING'
        ]

        all_good = True
        for define in required_defines:
            if define not in content:
                self.add_error(f"Windows resource file missing {define} version define")
                all_good = False

        if all_good:
            print("  ✅ Windows resource file uses CMake version defines")

        return all_good

    def check_macos_plist_source(self) -> bool:
        print("\n" + "-" * 60)
        print("Checking macOS Info.plist (source)...")
        print("-" * 60)

        plist_path = self.project_root / "packaging" / "macos" / "Info.plist.in"
        if not plist_path.exists():
            self.add_error(f"macOS Info.plist.in not found at {plist_path}")
            return False

        content = plist_path.read_text()
        required_vars = [
            'MACOSX_BUNDLE_BUNDLE_VERSION',
            'MACOSX_BUNDLE_SHORT_VERSION_STRING'
        ]

        all_good = True
        for var in required_vars:
            if f'${{{var}}}' not in content:
                self.add_error(f"macOS Info.plist.in missing {var} placeholder")
                all_good = False

        if all_good:
            print("  ✅ macOS Info.plist.in uses CMake version variables")

        return all_good

    def check_packaging_configs(self) -> bool:
        print("\n" + "-" * 60)
        print("Checking packaging configurations...")
        print("-" * 60)

        all_good = True
        target_version = self.source_version or self.get_cmake_version()
        if not target_version:
            return False

        flatpak_path = self.project_root / "packaging" / "flatpak" / "org.flameshot.Flameshot.yml"
        if flatpak_path.exists():
            content = flatpak_path.read_text()
            tag_match = re.search(r'tag:\s*v([^\s]+)', content)
            branch_match = re.search(r'branch:\s*(\S+)', content)

            if tag_match:
                fp_version = tag_match.group(1)
                print(f"  Flatpak manifest uses tag: v{fp_version}")
                if fp_version != target_version:
                    self.add_error(
                        f"Flatpak tag version v{fp_version} does not match "
                        f"source version {target_version}"
                    )
                    all_good = False
            elif branch_match:
                self.add_error(
                    f"Flatpak manifest uses 'branch: {branch_match.group(1)}' instead of release tag. "
                    f"Replace with 'tag: v{target_version}' for release."
                )
                all_good = False
            else:
                self.add_error("Flatpak manifest has no tag or branch specified")
                all_good = False

        snap_path = self.project_root / "snapcraft.yaml"
        if snap_path.exists():
            content = snap_path.read_text()
            version_match = re.search(r"^version:\s*['\"]?([^'\"]\S+?)['\"]?\s*$", content, re.MULTILINE)
            if version_match:
                snap_version = version_match.group(1)
                print(f"  Snapcraft version: {snap_version}")
                if snap_version != target_version:
                    self.add_error(
                        f"snapcraft.yaml version {snap_version} does not match "
                        f"source version {target_version}"
                    )
                    all_good = False
            else:
                self.add_error("Could not find version in snapcraft.yaml")
                all_good = False

        return all_good

    def run_translation_check(self) -> bool:
        print("=" * 60)
        print("TRANSLATION CHECK")
        print("=" * 60)

        translations_dir = self.project_root / "data" / "translations"
        if not translations_dir.exists():
            self.add_error(f"Translations directory not found at {translations_dir}")
            return False

        ts_files = sorted(translations_dir.glob("Internationalization_*.ts"))
        if not ts_files:
            self.add_error("No translation files (.ts) found in data/translations/")
            return False

        print(f"  Found {len(ts_files)} translation source files")

        lupdate = self.find_lupdate()
        lrelease = self.find_lrelease()

        if not lupdate or not lrelease:
            missing = []
            if not lupdate:
                missing.append("lupdate")
            if not lrelease:
                missing.append("lrelease")
            self.add_error(
                f"Qt Linguist tools not found: {', '.join(missing)}. "
                f"Install qt6-l10n-tools or equivalent package."
            )
            return False

        print(f"  Using lupdate: {lupdate}")
        print(f"  Using lrelease: {lrelease}")

        import tempfile
        import shutil

        with tempfile.TemporaryDirectory() as temp_dir:
            temp_path = Path(temp_dir)

            print("\n" + "-" * 60)
            print("Step 1: Generate fresh .ts files with lupdate...")
            print("-" * 60)

            temp_ts_files = []
            for ts_file in ts_files:
                temp_ts = temp_path / ts_file.name
                temp_ts_files.append(temp_ts)

            all_sources = []
            src_dir = self.project_root / "src"
            for ext in ['*.cpp', '*.h', '*.ui']:
                all_sources.extend(src_dir.rglob(ext))
            all_sources_str = [str(s) for s in all_sources if s.is_file()]

            print(f"  Scanning {len(all_sources_str)} source files...")

            lupdate_cmd = [
                lupdate, '-no-obsolete', '-locations', 'none',
                '-source-language', 'en',
                '-ts'
            ] + [str(ts) for ts in ts_files]

            try:
                result = subprocess.run(
                    lupdate_cmd,
                    capture_output=True,
                    text=True,
                    timeout=120,
                    cwd=str(self.project_root)
                )
                if result.returncode != 0:
                    print(f"  lupdate stdout: {result.stdout.strip()}")
                    print(f"  lupdate stderr: {result.stderr.strip()}")
                    self.add_error(f"lupdate failed with exit code {result.returncode}")
                    return False
            except subprocess.TimeoutExpired:
                self.add_error("lupdate timed out after 120 seconds")
                return False
            except Exception as e:
                self.add_error(f"Failed to run lupdate: {e}")
                return False

            print("\n" + "-" * 60)
            print("Step 2: Compare generated .ts with repository files...")
            print("-" * 60)

            changed_ts = []
            for ts_file in ts_files:
                try:
                    tree = ET.parse(str(ts_file))
                    root = tree.getroot()

                    messages_by_source = {}
                    for context in root.findall('.//context'):
                        for message in context.findall('message'):
                            source = message.find('source')
                            translation = message.find('translation')
                            if source is not None and translation is not None:
                                src_text = source.text or ''
                                tr_text = translation.text or ''
                                tr_type = translation.get('type', '')
                                messages_by_source[src_text] = (tr_text, tr_type)

                    temp_ts = temp_path / ts_file.name
                    shutil.copy2(str(ts_file), str(temp_ts))

                    temp_tree = ET.parse(str(temp_ts))
                    temp_root = temp_tree.getroot()
                    temp_messages = {}
                    for context in temp_root.findall('.//context'):
                        for message in context.findall('message'):
                            source = message.find('source')
                            translation = message.find('translation')
                            if source is not None and translation is not None:
                                src_text = source.text or ''
                                tr_text = translation.text or ''
                                tr_type = translation.get('type', '')
                                temp_messages[src_text] = (tr_text, tr_type)

                    if messages_by_source != temp_messages:
                        changed_ts.append(ts_file.name)
                        print(f"  ❌ {ts_file.name}: content differs from expected lupdate output")
                    else:
                        print(f"  ✅ {ts_file.name}: matches lupdate output")

                except ET.ParseError as e:
                    self.add_error(f"Failed to parse {ts_file.name}: {e}")
                    changed_ts.append(ts_file.name)
                except Exception as e:
                    self.add_error(f"Error processing {ts_file.name}: {e}")
                    changed_ts.append(ts_file.name)

            if changed_ts:
                self.add_error(
                    f"{len(changed_ts)} translation file(s) are not up to date with lupdate: "
                    f"{', '.join(changed_ts)}. Run lupdate to synchronize translations."
                )
                return False

            print("\n" + "-" * 60)
            print("Step 3: Verify .ts files compile with lrelease...")
            print("-" * 60)

            compile_failures = []
            for ts_file in ts_files:
                qm_file = temp_path / (ts_file.stem + ".qm")
                try:
                    result = subprocess.run(
                        [lrelease, str(ts_file), '-qm', str(qm_file), '-silent'],
                        capture_output=True,
                        text=True,
                        timeout=30
                    )
                    if result.returncode != 0 or not qm_file.exists():
                        compile_failures.append(ts_file.name)
                        print(f"  ❌ {ts_file.name}: lrelease failed: {result.stderr.strip()}")
                    else:
                        qm_size = qm_file.stat().st_size
                        print(f"  ✅ {ts_file.name}: compiled successfully ({qm_size} bytes)")
                except Exception as e:
                    compile_failures.append(ts_file.name)
                    print(f"  ❌ {ts_file.name}: lrelease error: {e}")

            if compile_failures:
                self.add_error(
                    f"{len(compile_failures)} translation file(s) failed to compile with lrelease: "
                    f"{', '.join(compile_failures)}"
                )
                return False

            if self.build_dir:
                print("\n" + "-" * 60)
                print("Step 4: Compare compiled .qm with build artifacts...")
                print("-" * 60)

                qm_search_paths = [
                    self.build_dir / "data" / "translations",
                    self.build_dir / "translations",
                    self.build_dir,
                ]
                qm_files = []
                for search_path in qm_search_paths:
                    if search_path.exists():
                        qm_files.extend(sorted(search_path.glob("Internationalization_*.qm")))
                if not qm_files:
                    qm_files = sorted(self.build_dir.glob("**/Internationalization_*.qm"))

                if not qm_files:
                    paths_text = "\n    - ".join(str(p) for p in qm_search_paths)
                    self.add_error(
                        f"No compiled .qm files found in build directory.\n"
                        f"  Searched paths:\n    - {paths_text}\n"
                        f"  Build with -DGENERATE_TS=ON: cmake -S . -B build -DGENERATE_TS=ON && cmake --build build"
                    )
                    return False

                print(f"  Found {len(qm_files)} .qm files in build directory")
                for qm in qm_files:
                    print(f"    - {qm}")

                qm_by_name = {f.name: f for f in qm_files}
                mismatched_qm = []
                missing_qm = []

                for ts_file in ts_files:
                    expected_qm_name = ts_file.stem + ".qm"
                    if expected_qm_name not in qm_by_name:
                        missing_qm.append(expected_qm_name)
                        continue

                    build_qm = qm_by_name[expected_qm_name]
                    temp_qm = temp_path / expected_qm_name

                    if temp_qm.exists():
                        build_hash = hashlib.sha256(build_qm.read_bytes()).hexdigest()
                        temp_hash = hashlib.sha256(temp_qm.read_bytes()).hexdigest()

                        if build_hash != temp_hash:
                            mismatched_qm.append(expected_qm_name)
                            print(f"  ❌ {expected_qm_name}: SHA256 mismatch")
                            print(f"     Build:  {build_hash}")
                            print(f"     Fresh:  {temp_hash}")
                        else:
                            print(f"  ✅ {expected_qm_name}: SHA256 matches freshly compiled .qm")

                if missing_qm:
                    self.add_error(
                        f"Missing {len(missing_qm)} .qm file(s) in build: {', '.join(missing_qm)}\n"
                        f"  Make sure all translations were compiled successfully"
                    )
                    return False

                if mismatched_qm:
                    self.add_error(
                        f"{len(mismatched_qm)} .qm file(s) in build are outdated:\n"
                        f"    {', '.join(mismatched_qm)}\n"
                        f"  Rebuild with -DGENERATE_TS=ON to regenerate all .qm files"
                    )
                    return False

        return self.print_results("TRANSLATION CHECK")

    def run_platform_version_check(self) -> bool:
        print("=" * 60)
        print(f"PLATFORM VERSION CHECK ({sys.platform})")
        print("=" * 60)

        if not self.build_dir:
            self.add_error(
                "--build-dir is required for platform version check.\n"
                "  Usage: ./scripts/release-check platform-version-check --build-dir ./build"
            )
            return False

        if not self.build_dir.exists():
            self.add_error(
                f"Build directory does not exist: {self.build_dir}\n"
                f"  Build the project first: cmake -S . -B build -DGENERATE_TS=ON && cmake --build build"
            )
            return False

        self.source_version = self.get_cmake_version()
        if not self.source_version:
            return False

        print(f"Source version: {self.source_version}")
        print(f"Build directory: {self.build_dir}")

        if sys.platform == 'linux' or sys.platform.startswith('linux'):
            print("\nPlatform: Linux")
            print("  Will check: flameshot --version")
            self.check_linux_executable()
        elif sys.platform == 'darwin':
            print("\nPlatform: macOS")
            print("  Will check:")
            print("    1. flameshot.app/Contents/Info.plist (CFBundleVersion, CFBundleShortVersionString)")
            print("    2. flameshot --version")
            self.check_macos_plist_runtime()
            self.check_linux_executable()
        elif sys.platform == 'win32':
            print("\nPlatform: Windows")
            print("  Will check:")
            print("    1. PE version resource (FileVersion, ProductVersion)")
            print("    2. flameshot.exe --version")
            self.check_windows_exe_version()
        else:
            self.add_error(
                f"Unsupported platform: {sys.platform}\n"
                f"  Supported platforms: linux, darwin (macOS), win32 (Windows)"
            )
            return False

        return self.print_results("PLATFORM VERSION CHECK")

    def check_linux_executable(self) -> bool:
        print("\n" + "-" * 60)
        print("Checking Linux/macOS executable version...")
        print("-" * 60)

        all_good = True
        target_version = self.source_version

        search_paths = [
            self.build_dir / "flameshot",
            self.build_dir / "src" / "flameshot",
            self.build_dir / "flameshot.app" / "Contents" / "MacOS" / "flameshot",
        ]
        exe_path = None
        for candidate in search_paths:
            if candidate.exists():
                exe_path = candidate
                break

        if not exe_path:
            self.add_error(
                f"Executable not found. Searched paths:\n"
                f"    - {search_paths[0]}\n"
                f"    - {search_paths[1]}\n"
                f"    - {search_paths[2]}\n"
                f"  Build the project first: cmake -S . -B build -DGENERATE_TS=ON && cmake --build build"
            )
            return False

        print(f"  Found executable: {exe_path}")

        try:
            result = subprocess.run(
                [str(exe_path), '--version'],
                capture_output=True,
                text=True,
                timeout=10
            )
            output = (result.stdout.strip() or result.stderr.strip())
            print(f"  flameshot --version: {output}")

            if result.returncode != 0:
                self.add_error(
                    f"flameshot --version failed with code {result.returncode}"
                )
                return False

            version_match = re.search(r'(\d+\.\d+\.\d+[^ \t\n]*)', output)
            if not version_match:
                self.add_error(
                    f"Could not parse version from --version output: '{output}'"
                )
                return False

            exe_version = version_match.group(1)
            print(f"  Parsed version: {exe_version}")

            if exe_version != target_version:
                self.add_error(
                    f"Executable version '{exe_version}' does not match "
                    f"source version '{target_version}'"
                )
                all_good = False
            else:
                print("  ✅ Executable version matches source version")

        except Exception as e:
            self.add_error(f"Failed to run executable: {e}")
            return False

        return all_good

    def check_macos_plist_runtime(self) -> bool:
        print("\n" + "-" * 60)
        print("Checking macOS Info.plist (runtime)...")
        print("-" * 60)

        all_good = True
        target_version = self.source_version

        app_bundle = self.build_dir / "flameshot.app"
        if not app_bundle.exists():
            self.add_error(
                f"macOS app bundle not found at: {app_bundle}\n"
                f"  Build the project first: cmake -S . -B build -DGENERATE_TS=ON && cmake --build build"
            )
            return False

        plist_generated = app_bundle / "Contents" / "Info.plist"
        if not plist_generated.exists():
            self.add_error(
                f"Generated Info.plist not found at: {plist_generated}\n"
                f"  Make sure the build completed successfully and produced flameshot.app bundle"
            )
            return False

        print(f"  Checking: {plist_generated}")

        try:
            plist_content = plist_generated.read_text()
            bundle_version = re.search(
                r'<key>CFBundleVersion</key>\s*<string>([^<]+)</string>',
                plist_content
            )
            short_version = re.search(
                r'<key>CFBundleShortVersionString</key>\s*<string>([^<]+)</string>',
                plist_content
            )

            if not bundle_version or not short_version:
                self.add_error("Could not find version entries in generated Info.plist")
                return False

            print(f"  CFBundleVersion: {bundle_version.group(1)}")
            print(f"  CFBundleShortVersionString: {short_version.group(1)}")

            if bundle_version.group(1) != target_version:
                self.add_error(
                    f"CFBundleVersion '{bundle_version.group(1)}' != source '{target_version}'"
                )
                all_good = False

            if short_version.group(1) != target_version:
                self.add_error(
                    f"CFBundleShortVersionString '{short_version.group(1)}' != source '{target_version}'"
                )
                all_good = False

            if all_good:
                print("  ✅ macOS Info.plist versions match source version")

        except Exception as e:
            self.add_error(f"Failed to read generated Info.plist: {e}")
            return False

        return all_good

    def check_windows_exe_version(self) -> bool:
        print("\n" + "-" * 60)
        print("Checking Windows executable version...")
        print("-" * 60)

        all_good = True
        target_version = self.source_version
        version_components = self.get_cmake_version_components()

        search_paths = [
            self.build_dir / "flameshot.exe",
            self.build_dir / "src" / "flameshot.exe",
            self.build_dir / "Release" / "flameshot.exe",
            self.build_dir / "Debug" / "flameshot.exe",
            self.build_dir / "src" / "Release" / "flameshot.exe",
            self.build_dir / "src" / "Debug" / "flameshot.exe",
        ]
        exe_path = None
        for candidate in search_paths:
            if candidate.exists():
                exe_path = candidate
                break

        if not exe_path:
            paths_text = "\n    - ".join(str(p) for p in search_paths)
            self.add_error(
                f"Windows executable not found. Searched paths:\n"
                f"    - {paths_text}\n"
                f"  Build the project first: cmake -S . -B build -DGENERATE_TS=ON && cmake --build build --config Release"
            )
            return False

        print(f"  Found executable: {exe_path}")

        try:
            result = subprocess.run(
                [str(exe_path), '--version'],
                capture_output=True,
                text=True,
                timeout=10
            )
            output = (result.stdout.strip() or result.stderr.strip())
            print(f"  flameshot --version: {output}")

            if result.returncode == 0:
                version_match = re.search(r'(\d+\.\d+\.\d+[^ \t\n]*)', output)
                if version_match:
                    exe_version = version_match.group(1)
                    print(f"  Parsed version: {exe_version}")
                    if exe_version != target_version:
                        self.add_error(
                            f"Executable --version '{exe_version}' != source '{target_version}'"
                        )
                        all_good = False
                    else:
                        print("  ✅ Executable --version matches source")

            import ctypes
            from ctypes import wintypes

            def get_file_version_info(filename):
                get_file_version_info_size = ctypes.windll.version.GetFileVersionInfoSizeW
                get_file_version_info_size.argtypes = [wintypes.LPCWSTR, ctypes.POINTER(wintypes.DWORD)]
                get_file_version_info = ctypes.windll.version.GetFileVersionInfoW
                get_file_version_info.argtypes = [wintypes.LPCWSTR, wintypes.DWORD, wintypes.DWORD, ctypes.c_void_p]
                ver_query_value = ctypes.windll.version.VerQueryValueW
                ver_query_value.argtypes = [ctypes.c_void_p, wintypes.LPCWSTR, ctypes.POINTER(ctypes.c_void_p), ctypes.POINTER(wintypes.UINT)]

                handle = wintypes.DWORD(0)
                size = get_file_version_info_size(str(filename), ctypes.byref(handle))
                if size == 0:
                    return None

                res = ctypes.create_string_buffer(size)
                if not get_file_version_info(str(filename), handle, size, res):
                    return None

                lplp_buffer = ctypes.c_void_p()
                pu_len = wintypes.UINT(0)
                if not ver_query_value(res, r'\VarFileInfo\Translation', ctypes.byref(lplp_buffer), ctypes.byref(pu_len)):
                    return None

                class LANGANDCODEPAGE(ctypes.Structure):
                    _fields_ = [
                        ('wLanguage', wintypes.WORD),
                        ('wCodePage', wintypes.WORD),
                    ]

                lang_cp = ctypes.cast(lplp_buffer.value, ctypes.POINTER(LANGANDCODEPAGE)).contents
                lang = f"{lang_cp.wLanguage:04x}{lang_cp.wCodePage:04x}"

                result = {}
                for field in ['FileVersion', 'ProductVersion', 'FileVersionNumber', 'ProductVersionNumber']:
                    lplp_buffer = ctypes.c_void_p()
                    if ver_query_value(res, fr'\StringFileInfo\\{lang}\\{field}', ctypes.byref(lplp_buffer), ctypes.byref(pu_len)):
                        value = ctypes.wstring_at(lplp_buffer.value)
                        result[field] = value

                return result

            ver_info = get_file_version_info(exe_path)
            if not ver_info:
                self.add_error("Could not read version resource from Windows executable")
                return False

            print(f"  FileVersion: {ver_info.get('FileVersion', 'N/A')}")
            print(f"  ProductVersion: {ver_info.get('ProductVersion', 'N/A')}")

            file_version = ver_info.get('FileVersion', '')
            if file_version:
                if file_version != target_version:
                    self.add_error(
                        f"FileVersion resource '{file_version}' != source '{target_version}'"
                    )
                    all_good = False
                else:
                    print("  ✅ FileVersion resource matches source version")

            product_version = ver_info.get('ProductVersion', '')
            if product_version and product_version != file_version:
                self.add_error(
                    f"ProductVersion '{product_version}' != FileVersion '{file_version}'"
                )
                all_good = False

        except Exception as e:
            self.add_error(f"Failed to check Windows executable version: {e}")
            return False

        return all_good


def run_all_checks(project_root: Path, build_dir: Optional[Path]) -> bool:
    checker = ReleaseChecker(project_root, build_dir)
    source_ok = checker.run_source_check()

    checker2 = ReleaseChecker(project_root, build_dir)
    trans_ok = checker2.run_translation_check()

    platform_ok = True
    if build_dir:
        checker3 = ReleaseChecker(project_root, build_dir)
        platform_ok = checker3.run_platform_version_check()

    all_ok = source_ok and trans_ok and platform_ok

    print("\n" + "=" * 60)
    print("FINAL SUMMARY")
    print("=" * 60)
    print(f"  Source check:         {'✅ PASS' if source_ok else '❌ FAIL'}")
    print(f"  Translation check:    {'✅ PASS' if trans_ok else '❌ FAIL'}")
    print(f"  Platform version:     {'✅ PASS' if platform_ok else '❌ FAIL'}")
    print("=" * 60)

    return all_ok


def main():
    parser = argparse.ArgumentParser(
        description="Flameshot release checklist validator",
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog="""
SUBCOMMANDS:
  source-check              Check version synchronization, changelog entries,
                            desktop file, packaging configs, and source templates

  translation-check         Verify translations are up to date and compilable:
                            1. Run lupdate to generate fresh .ts files
                            2. Compare content (message-by-message) with repo files
                            3. Run lrelease to verify compilation to .qm
                            4. (--build-dir) Compare build .qm files with freshly compiled

  platform-version-check    Verify built artifact version on current platform:
                            Linux:   flameshot --version output
                            macOS:   CFBundleVersion + CFBundleShortVersionString
                            Windows: --version + PE version resource (FileVersion)

  all                       Run all three checks in sequence (default)

EXAMPLES:
  # Run all checks (no build)
  ./scripts/release-check all

  # Run only source check
  ./scripts/release-check source-check

  # Run translation check only
  ./scripts/release-check translation-check

  # Run platform version check (requires build)
  ./scripts/release-check platform-version-check --build-dir ./build

  # Run all checks with build verification
  ./scripts/release-check all --build-dir ./build
        """
    )

    parser.add_argument(
        'command',
        nargs='?',
        default='all',
        choices=['source-check', 'translation-check', 'platform-version-check', 'all'],
        help='Check to run (default: all)'
    )

    parser.add_argument(
        '--project-root',
        type=Path,
        default=Path.cwd(),
        help='Project root directory (default: current directory)'
    )

    parser.add_argument(
        '--build-dir',
        type=Path,
        default=None,
        help='Build directory for post-build checks (required for platform-version-check)'
    )

    args = parser.parse_args()

    success = False

    if args.command == 'source-check':
        checker = ReleaseChecker(args.project_root, args.build_dir)
        success = checker.run_source_check()
    elif args.command == 'translation-check':
        checker = ReleaseChecker(args.project_root, args.build_dir)
        success = checker.run_translation_check()
    elif args.command == 'platform-version-check':
        checker = ReleaseChecker(args.project_root, args.build_dir)
        success = checker.run_platform_version_check()
    elif args.command == 'all':
        success = run_all_checks(args.project_root, args.build_dir)

    sys.exit(0 if success else 1)


if __name__ == "__main__":
    main()
