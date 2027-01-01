# SpectralForge Chimera | Installation

This source is **1.8.0-beta.1**, not yet published. It expires
**2027-12-31 23:59:00 KST** (2027-12-31T14:59:00Z). Warnings begin 14 days earlier. Check the build ID
in SETTINGS to identify your installation.

The [published 1.7.0-beta.1](https://github.com/raven-deadwire/SpectralForge-Chimera-Amp-Matrix/releases/tag/v1.7.0-beta.1)
retains its original **2027-08-31 23:59:00 KST** deadline. Install the new
build to use the extended deadline. Back up your sessions before updating.

Read the matching `BETA_LIFECYCLE.txt` before installation; SETTINGS shows the
installed build identity and expiry. The approved deadline applies to 1.8.0-beta.1 only.
At/after expiry new instances are muted; active instances keep processing until
closed. Projects, presets, automation and personal/embedded IR state remain
loadable/saveable. Close the DAW to update, then reopen the preserved project.
Preparation builds are test artifacts; public publication requires the separate release verdict.
Close the application and all DAWs before installing or updating. Save a copy of important sessions first.
Compare the downloaded installer against its adjacent `.sha256.txt` file or `SHA256SUMS.txt` from the same package set.
The beta packages currently have no verified publisher code signature. The macOS binaries use an ad-hoc build signature for local code integrity; they are not Developer ID signed or notarized. No Windows Store certification is claimed.

## System requirements and recommended configuration

The platform/architecture requirements below are release-supported values. CPU and RAM figures are practical recommendations, not certified hard minimums.

| Item | Requirement / recommendation |
|---|---|
| Operating systems | Windows 10/11 x64 · macOS 12+ on Apple Silicon or Intel · Debian/Ubuntu x86_64 with glibc 2.35 baseline |
| CPU architecture | 64-bit only. Windows/Linux target x86_64; macOS universal contains arm64 + x86_64. No separate AVX-only minimum is published for this beta. |
| Plugin formats | Windows: VST3 + Standalone · macOS: AU + VST3 + Standalone · Linux: VST3 + Standalone |
| DAW / host | A 64-bit host supporting the corresponding VST3 or AU format. Host-specific compatibility remains part of beta validation. |
| Display | Editor is 1180×780 at 100% and about 885×585 at 75%. 1280×800 is a practical minimum; 1920×1080 or larger is preferred. |
| Memory | No certified hard minimum. 8 GB system RAM is a practical baseline; 16 GB+ is recommended for normal DAW work, multiple Chimera instances, or large sample-based sessions. |
| CPU recommendation | Modern 64-bit CPU with strong single-core performance and 4+ cores as a practical baseline; 6–8+ cores provide more headroom for multi-instance sessions. |
| Storage | Check the download size of the selected package. Reserve additional space for its extracted files, installation, updates, user IRs and projects. |
| Audio I/O | For live input, use an interface or system audio device with a stable low-latency driver/API. Physical mic gain and +48 V are supplied by the interface, not Chimera. |

### Real-time performance starting points

- **Tracking / live monitoring:** 44.1 or 48 kHz, 128–256 samples, amp oversampling 2× or 4×. Try 64 samples only if the whole host session remains stable.
- **General mixing:** 44.1 or 48 kHz, 256–512 samples, 4× amp oversampling.
- **Heavy / final render:** 512 samples or more when latency is not important; compare 4× and 8× at matched output level.
- **Higher sample rates:** 88.2/96 kHz can increase CPU load substantially and are not required for Chimera to operate.
- **Highest-cost features:** Transpose, Spectral Octaver, high amp oversampling, multiple IR/convolution paths, Dual/Matrix multi-rig processing and multiple Chimera instances.

## Windows 10/11 · x64

For the test build run `SpectralForge-Chimera-update-<build-id>-win64-Setup.exe`.
For the public build run `SpectralForge-Chimera-1.7.0-beta.1-win64-Setup.exe`.
Select VST3, standalone and optional reference tools. Setup requires administrator privileges for the standard VST3 folder.

- VST3: `C:\Program Files\Common Files\VST3\SpectralForge Chimera.vst3`
- Standalone: the selected application directory. The default retains `C:\Program Files\SpectralForge\Chimera Amp Matrix` for upgrade compatibility with development builds.
- Offline manual: Start Menu → SpectralForge → SpectralForge Chimera → Manual.
- The MSVC runtime is linked statically; a separate Visual C++ runtime installer is not required.
- Setup uses the same application identity as earlier builds and retires only the exact legacy executable/VST3 binary. Personal presets and IR folders are preserved.
- Uninstall from Windows Installed Apps. Personal user files remain.

The ZIP is a portable layout for manual inspection/use. Its VST3 bundle must be copied to a host-scanned folder; running the standalone does not register the plugin. MSIX output is an internal review package only and is not a public beta installer.

Windows Setup에서 앱과 VST3 경로를 각각 선택할 수 있습니다. 사용자 지정 VST3 폴더는 DAW 검색 경로에도 추가하세요. 이전 수동 설치본이 다른 경로에 남아 있다면 새 버전을 확인한 뒤 중복된 구형 플러그인을 정리하세요.

## macOS 12 or later · Apple Silicon and Intel

Run `SpectralForge-Chimera-1.7.0-beta.1-macos-universal.pkg`.
The universal app, VST3 and AU contain both arm64 and x86_64 code. Package installation requires administrator authorization.

- App: `/Applications/SpectralForge Chimera.app`
- VST3: `/Library/Audio/Plug-Ins/VST3/SpectralForge Chimera.vst3`
- AU: `/Library/Audio/Plug-Ins/Components/SpectralForge Chimera.component`
- Manual: `/Library/Application Support/SpectralForge/Chimera/Documentation/MANUAL.html`
- Optional OBS Studio filter: choose **OBS Studio filter** in the installer's package list (preselected when `/Applications/OBS.app` exists or the filter is already installed). It is installed for the logged-in user into `~/Library/Application Support/obs-studio/plugins/chimera-obs.plugin`, because OBS on macOS loads plugins only from each user's folder. The installer refuses to run while OBS Studio is open. To add it for another user or remove it, run `/Library/Application Support/SpectralForge/Chimera/OBS/install.sh` (or `--uninstall`) as that user.

The unsigned, unnotarized beta can be blocked by Gatekeeper. Use only an intentionally downloaded, hash-verified official package and review macOS's security information. Do not disable system security globally. The beta is not represented as a frictionless signed public release.
The PKG requires macOS 12 or later and installs on the startup system volume. Both components check for running OBS again before unpacking; an unknown process state blocks installation. Keep OBS closed until the installer finishes.
Deselection leaves an existing OBS filter installed while updating the mandatory app, VST3, AU and manual. It is not an uninstall action. The GUI's initial selection uses the invoking user's home; for root/MDM/`sudo installer`, explicitly supply the OBS choice with `-applyChoiceChangesXML`. The postinstall targets the console login user, never root.
The native helper's rollback protects the user's OBS filter, not the entire multi-component PKG. If a later component fails, earlier components may already be updated. Resolve the reported error and rerun the same PKG; a complete product rollback after failure or power loss is not certified.
To remove only the macOS OBS filter, close OBS and run as its user:

```sh
"/Library/Application Support/SpectralForge/Chimera/OBS/install.sh" --uninstall
```

This preserves Chimera's app and audio plugins, OBS scenes, personal presets and other plugins. Each user removes their own filter. The shared package cache and Apple package receipt remain; there is no whole-product PKG uninstaller.
If macOS requests microphone access, permit it for the standalone app or host you use for recording. Refresh the DAW plugin scan after installation.

Before the renamed beta, macOS builds were distributed as loose bundles. If you manually copied `Chimera Amp Matrix.app`, `.vst3` or `.component`, remove those obsolete exact bundles after confirming the new version and backing up sessions; the pkg does not delete arbitrary manually installed folders.
Uninstall the three installed product bundles. Keep personal presets/IRs in your user data folder.
Do not remove the documentation directory as a whole if it contains your annotations or other personal files.

## Linux · x86_64 Debian/Ubuntu

The release builder targets Ubuntu 22.04 with glibc 2.35 baseline. Other distributions are not certified by the build.
Install the `.deb` with a dependency-resolving package manager:

```sh
sudo apt install ./SpectralForge-Chimera-1.7.0-beta.1-linux-x86_64.deb
```

- Standalone: `/usr/bin/chimera-amp-matrix`
- VST3: `/usr/lib/vst3/SpectralForge Chimera.vst3`
- Desktop launcher: SpectralForge Chimera
- Manual: `/usr/share/doc/chimera-amp-matrix/MANUAL.html`
- Uninstall: `sudo apt remove chimera-amp-matrix`; personal user data is not removed.
- Optional OBS Studio filter (OBS 30 or later, e.g. Ubuntu 24.04+; not the OBS 27 of Ubuntu 22.04): the package carries it in `/usr/share/chimera-amp-matrix/obs-filter`. A package installation cannot ask, so add it for your user with `sh /usr/share/chimera-amp-matrix/obs-filter/install.sh` (close OBS first; `--uninstall` removes it). It goes to `~/.config/obs-studio/plugins/chimera-obs`. Remove that per-user copy before `apt remove` if you no longer want it.

The tarball contains the same `usr` layout and a per-user `install.sh`. Extract it, read `RUNTIME-DEPENDENCIES.txt`, then run `sh install.sh` from the extracted directory. It installs only beneath your home directory: `~/.local/bin`, `~/.vst3`, and `~/.local/share`. Put `~/.local/bin` on PATH if starting it from a terminal. Run from a terminal, `install.sh` then asks whether to install the OBS Studio filter (OBS 30+) as well, preselected when OBS is found; answer in advance with `--with-obs-filter` or `--without-obs-filter`. Without a terminal it is not installed unless `--with-obs-filter` is given; add it later with `sh usr/share/chimera-amp-matrix/obs-filter/install.sh`. This archive does not bundle glibc or replace your system audio stack. It requires the listed runtime libraries; it is not an AppImage or a distribution-independent static binary.

For an old manually copied plugin, remove only the obsolete `Chimera Amp Matrix.vst3` bundle after confirming the renamed bundle works. Avoid simultaneous system and per-user copies of the same plugin.

## OBS streaming compatibility

OBS users: see the [OBS + atkAudio VST3 setup and qualification guide](OBS_COMPATIBILITY.md).
OBS's built-in VST2 filter does not load the Chimera VST3 bundle. The third-party
VST3-host route is under compatibility testing, not certified here. The dedicated
[Chimera OBS filter](OBS_ADDON_PLAN.md) is an optional choice in Windows Setup and the macOS PKG
and is carried in the Linux DEB/TAR (TAR `install.sh` asks; DEB users run its `install.sh`). Development prototype.

## Document preservation (introduced in 1.3.1-beta.2)

The installer retires an obsolete document only when its exact path, byte count and SHA-256 match a verified previous package. Edited or unrecognized documents are retained. Personal presets, IRs and project files are outside this document migration, and required license notices remain available.

When an existing manual or other current product document has been edited, a verified copy is saved before repair installs the current version. Saved copies are kept across repair and uninstall:

| Installation | Saved document copies |
|---|---|
| Windows Setup | `PreservedDocuments` inside the selected application directory |
| macOS PKG | `/Library/Application Support/SpectralForge/Chimera/Documentation.preserved` |
| Linux DEB | `/usr/share/doc/chimera-amp-matrix.preserved` |
| Linux TAR | `~/.local/share/doc/chimera-amp-matrix.preserved` |

Each saved copy retains its original relative filename under a folder named for its SHA-256. If a linked or unreadable managed document prevents safe preservation, the package operation stops or preserves that file; review the installer log before retrying.

Windows Installed Apps and Linux package-manager removal apply the document-preservation rules automatically. macOS and Linux TAR do not provide a complete application uninstaller. Their document-only maintenance tool can remove verified, unchanged product documents while retaining edited documents, notices and unknown files:

```sh
# macOS, after removing the exact product app/plugin bundles:
sudo "/Library/Application Support/SpectralForge/Chimera/Tools/document-maintenance" remove-documents "/Library/Application Support/SpectralForge/Chimera/Documentation"

# Linux TAR, after removing the exact installed application/plugin files:
"$HOME/.local/libexec/chimera-document-maintenance" remove-documents "$HOME/.local/share/doc/chimera-amp-matrix"
```

These commands do not remove application or plugin bundles. Saved document copies are never automatically purged.

## 한국어 빠른 안내

설치 전 DAW와 Chimera를 종료합니다. Windows는 Setup, macOS는 universal PKG, Debian/Ubuntu는 DEB를 사용합니다. Linux TAR는 필요한 시스템 라이브러리를 별도로 요구하며 `install.sh`로 사용자 홈에 설치할 수 있습니다.
Windows Setup과 macOS PKG는 OBS Studio용 Chimera 필터를 선택 항목으로 함께 설치할 수 있습니다(OBS가 있으면 미리 선택). macOS에서는 로그인한 사용자의 OBS 플러그인 폴더에 설치되며, OBS가 실행 중이면 설치를 시작하지 않습니다. 다른 사용자에게 추가하거나 제거하려면 그 사용자로 `/Library/Application Support/SpectralForge/Chimera/OBS/install.sh`(제거는 `--uninstall`)를 실행합니다.
Linux TAR의 `install.sh`는 터미널에서 실행하면 OBS 필터(OBS 30 이상)도 설치할지 묻습니다(`--with-obs-filter`/`--without-obs-filter`로 미리 답할 수 있음). DEB는 설치 중에 물을 수 없으므로 필터를 `/usr/share/chimera-amp-matrix/obs-filter`에 넣어 두며, 원하면 OBS를 종료하고 `sh /usr/share/chimera-amp-matrix/obs-filter/install.sh`를 실행합니다. Ubuntu 22.04 기본 OBS(27)에서는 동작하지 않습니다.
공개 베타는 아직 퍼블리셔 코드서명과 macOS 공증이 없습니다. 해시 일치는 파일 무결성 확인이며 서명과는 다릅니다. 기존 프로젝트를 복사해 보관한 뒤 새 버전의 모델 선택, IR과 자동화를 확인하세요. 개인 프리셋/IR은 제거 대상이 아닙니다.
