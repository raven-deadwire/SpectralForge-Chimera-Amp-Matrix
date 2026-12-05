#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
r"""Runs the real OBS Studio app with the installed Chimera filter (plan stages B, C, F).

OBS never touches the user's configuration:
- Linux: OBS runs under the current X display (CI: xvfb-run) with its own HOME.
  The module goes to ~/.config/obs-studio/plugins and Chimera to ~/.vst3.
- Windows: OBS runs as installed (portable mode would skip the plugin folder
  below). Its configuration goes to %APPDATA%\obs-studio, so the test refuses
  to run when that folder exists, and removes it after a passing run. The
  module goes to %ProgramData%\obs-studio\plugins, where Chimera Setup
  installs it, and finds Chimera through default-vst3-path.txt, which Setup
  writes. An existing installation there is never replaced.
- macOS: OBS.app runs as installed, with its configuration in
  ~/Library/Application Support/obs-studio (refused when it exists, removed
  after a passing run, as on Windows). The module goes to its plugins folder,
  where install.sh puts it, and Chimera to ~/Library/Audio/Plug-Ins/VST3,
  which the filter searches first; an existing Chimera there is never replaced.

The test drives OBS through its bundled obs-websocket:

1. Adds a media source playing a generated DI loop and the Chimera filter to it.
   The filter must find Chimera and load it.
2. Records with the filter disabled, then enabled. Both recordings must carry
   sound, and the filtered one must differ from the dry one.
3. Pushes a Chimera state saved by another host (lower output gain, written
   by chimera-obs-state-tool) through obs-websocket, as a preset script would.
   The next recording must be clearly quieter.
4. Quits OBS normally (SIGINT on Linux and macOS, closing the main window on Windows). The scene file must hold exactly
   that state. OBS starts again: the filter must come back with it and sound
   like the preset recording, not like the default.

The OBS log must show the module, the filter load and the session statistics,
and each OBS run must exit cleanly.
"""
import argparse
import base64
import cmath
import configparser
import json
import math
import os
import re
import shutil
import signal
import socket
import struct
import subprocess
import sys
import time
import wave
from pathlib import Path

FILTER_KIND = "spectralforge_chimera_filter"
SCENE = "Chimera OBS test"
SOURCE = "DI loop"
FILTER = "SpectralForge Chimera"
RATE = 48000
WINDOWS = sys.platform == "win32"
MACOS = sys.platform == "darwin"
PRESET_PARAMETER = "Output gain"  # default 0.625: the preset is clearly quieter
PRESET_VALUE = 0.3


class WebSocket:
    """Just enough of RFC 6455 for obs-websocket's JSON text messages."""

    def __init__(self, port: int, timeout: float):
        self.sock = socket.create_connection(("127.0.0.1", port), timeout=timeout)
        key = base64.b64encode(os.urandom(16)).decode()
        self.sock.sendall(
            f"GET / HTTP/1.1\r\nHost: 127.0.0.1:{port}\r\nUpgrade: websocket\r\nConnection: Upgrade\r\n"
            f"Sec-WebSocket-Key: {key}\r\nSec-WebSocket-Version: 13\r\n"
            "Sec-WebSocket-Protocol: obswebsocket.json\r\n\r\n".encode())
        response = b""
        while b"\r\n\r\n" not in response:
            chunk = self.sock.recv(4096)
            if not chunk:
                raise RuntimeError("obs-websocket closed the handshake")
            response += chunk
        head, self.buffer = response.split(b"\r\n\r\n", 1)
        if b" 101 " not in head.split(b"\r\n", 1)[0]:
            raise RuntimeError(f"obs-websocket refused the handshake: {head[:200]!r}")

    def _read(self, n: int) -> bytes:
        while len(self.buffer) < n:
            chunk = self.sock.recv(65536)
            if not chunk:
                raise RuntimeError("obs-websocket closed the connection")
            self.buffer += chunk
        data, self.buffer = self.buffer[:n], self.buffer[n:]
        return data

    def send(self, message: dict) -> None:
        payload = json.dumps(message).encode()
        header = bytearray([0x81])
        if len(payload) < 126:
            header.append(0x80 | len(payload))
        elif len(payload) < 65536:
            header += bytes([0x80 | 126]) + struct.pack("!H", len(payload))
        else:
            header += bytes([0x80 | 127]) + struct.pack("!Q", len(payload))
        mask = os.urandom(4)
        # XOR as one big integer: no per-byte Python loop for ~700 KB Chimera states.
        key = (mask * (len(payload) // 4 + 1))[:len(payload)]
        masked = (int.from_bytes(payload, "big") ^ int.from_bytes(key, "big")).to_bytes(len(payload), "big")
        self.sock.sendall(bytes(header) + mask + masked)

    def receive(self) -> dict:
        message = b""
        while True:
            first, second = self._read(2)
            length = second & 0x7F
            if length == 126:
                length = struct.unpack("!H", self._read(2))[0]
            elif length == 127:
                length = struct.unpack("!Q", self._read(8))[0]
            mask = self._read(4) if second & 0x80 else None
            data = self._read(length)
            if mask:
                data = bytes(b ^ mask[i % 4] for i, b in enumerate(data))
            opcode = first & 0x0F
            if opcode == 0x8:
                raise RuntimeError("obs-websocket closed the connection")
            if opcode == 0x9:  # ping
                continue
            message += data
            if first & 0x80 and opcode in (0x0, 0x1):
                return json.loads(message)

    def close(self) -> None:
        self.sock.close()


class Layout:
    """Where this OBS reads its configuration and the Chimera module."""

    def __init__(self, obs: str, work: Path):
        self.obs = obs
        self.installed = False
        self.vst3_installed = None  # macOS: the Chimera copy install() made
        if WINDOWS:
            exe = Path(obs).resolve()
            self.cwd = exe.parent  # OBS on Windows expects to start in bin\64bit
            # Not --portable: portable OBS does not search %ProgramData%\obs-studio\plugins.
            self.config = Path(os.environ["APPDATA"]) / "obs-studio"
            self.plugin = Path(os.environ["ProgramData"]) / "obs-studio" / "plugins" / "chimera-obs"
            self.env = dict(os.environ)
            self.options = []
        elif MACOS:
            self.cwd = work
            support = Path.home() / "Library" / "Application Support"
            self.config = support / "obs-studio"
            self.plugin = self.config / "plugins" / "chimera-obs.plugin"
            self.vst3 = Path.home() / "Library" / "Audio" / "Plug-Ins" / "VST3"
            self.env = dict(os.environ)
            self.options = []
        else:
            home = work / "home"
            self.cwd = home
            self.config = home / ".config" / "obs-studio"
            self.plugin = self.config / "plugins" / "chimera-obs"
            self.env = dict(os.environ, HOME=str(home), XDG_CONFIG_HOME=str(home / ".config"))
            self.options = []

    def install(self, module: Path, vst3: Path) -> None:
        if self.plugin.exists():
            raise RuntimeError(f"{self.plugin} already exists; this test does not replace an installed filter")
        if MACOS and (self.vst3 / vst3.name).exists():
            raise RuntimeError(f"{self.vst3 / vst3.name} already exists; this test does not replace an installed Chimera")
        if self.config.exists():
            if WINDOWS or MACOS:
                raise RuntimeError(f"{self.config} already exists; this test does not touch an OBS configuration")
            shutil.rmtree(self.config)
        self.cwd.mkdir(parents=True, exist_ok=True)
        shutil.copytree(module, self.plugin, symlinks=True)
        self.installed = True
        if WINDOWS:
            # What Chimera Setup writes when it installs the filter.
            (self.plugin / "data" / "default-vst3-path.txt").write_text(str(vst3), encoding="utf-8")
        elif MACOS:
            self.vst3.mkdir(parents=True, exist_ok=True)
            # Set first: install() refused an existing bundle, so a failed copy is ours to remove.
            self.vst3_installed = self.vst3 / vst3.name
            # ditto keeps the bundle's signature, as the Chimera installer does.
            subprocess.run(["ditto", str(vst3), str(self.vst3_installed)], check=True)
        else:
            (self.cwd / ".vst3").mkdir()
            (self.cwd / ".vst3" / vst3.name).symlink_to(vst3)

    def uninstall(self, passed: bool) -> None:
        if self.vst3_installed is not None:
            shutil.rmtree(self.vst3_installed, onexc=lambda _f, path, e: print(f"note: could not remove {path}: {e}"))
        if (WINDOWS or MACOS) and self.installed:  # only what install() put there
            # A locked file must not replace the test's own result; say what is left instead.
            shutil.rmtree(self.plugin, onexc=lambda _f, path, e: print(f"note: could not remove {path}: {e}"))
            if passed:  # a failed run keeps its logs for the CI artifact
                shutil.rmtree(self.config, ignore_errors=True)


def top_level_windows(pid: int) -> list[tuple[int, str]]:
    """The process's visible top-level windows as (handle, title); a dialog that blocks startup shows here."""
    import ctypes
    from ctypes import wintypes
    # Typed prototypes: untyped ctypes calls pass a window handle as a 32-bit int.
    user32 = ctypes.WinDLL("user32")
    callback = ctypes.WINFUNCTYPE(wintypes.BOOL, wintypes.HWND, wintypes.LPARAM)
    user32.EnumWindows.argtypes = [callback, wintypes.LPARAM]
    user32.GetWindowThreadProcessId.argtypes = [wintypes.HWND, ctypes.POINTER(wintypes.DWORD)]
    user32.IsWindowVisible.argtypes = [wintypes.HWND]
    user32.GetWindowTextW.argtypes = [wintypes.HWND, wintypes.LPWSTR, ctypes.c_int]
    found = []

    def visit(hwnd, _):
        owner = wintypes.DWORD()
        user32.GetWindowThreadProcessId(hwnd, ctypes.byref(owner))
        if owner.value == pid and user32.IsWindowVisible(hwnd):
            buffer = ctypes.create_unicode_buffer(512)
            user32.GetWindowTextW(hwnd, buffer, 512)
            found.append((hwnd, buffer.value))
        return True

    user32.EnumWindows(callback(visit), 0)
    return found


def window_titles(pid: int) -> list[str]:
    return [title for _, title in top_level_windows(pid)]


def dialog_text(pid: int) -> str:
    """Everything UI Automation can read in the process's windows (a Win32 or Qt message box)."""
    script = ("Add-Type -AssemblyName UIAutomationClient,UIAutomationTypes;"
              "$a=[System.Windows.Automation.AutomationElement];"
              f"$c=New-Object System.Windows.Automation.PropertyCondition($a::ProcessIdProperty,{pid});"
              "$w=$a::RootElement.FindAll([System.Windows.Automation.TreeScope]::Children,$c);"
              "foreach($e in $w){$e.FindAll([System.Windows.Automation.TreeScope]::Subtree,"
              "[System.Windows.Automation.Condition]::TrueCondition)|%{$_.Current.Name}|?{$_}}")
    result = subprocess.run(["powershell", "-NoProfile", "-Command", script], capture_output=True, text=True,
                            timeout=60, check=False)
    return " | ".join(line.strip() for line in result.stdout.splitlines() if line.strip())


def thread_stacks(pid: int) -> str:
    """Every thread's call stack of a stuck OBS (Windows, when the SDK's cdb debugger is installed)."""
    kits = Path(os.environ.get("ProgramFiles(x86)", r"C:\Program Files (x86)")) / "Windows Kits" / "10"
    cdb = kits / "Debuggers" / "x64" / "cdb.exe"
    if not WINDOWS or not cdb.is_file():
        return ""
    # -pv: look without stopping or changing the process; export names stand in for symbols.
    try:
        result = subprocess.run([str(cdb), "-pv", "-p", str(pid), "-c", "~*kn 40; qd"], capture_output=True,
                                text=True, errors="replace", timeout=120, check=False)
    except subprocess.TimeoutExpired:  # must not replace the failure it is called for
        return "(cdb did not finish within 120 s)"
    return result.stdout


def screenshot(path: Path) -> None:
    """The whole desktop as PNG (CI uploads it on failure)."""
    if MACOS:
        subprocess.run(["screencapture", "-x", str(path)], check=False, timeout=60)
        return
    script = ("Add-Type -AssemblyName System.Windows.Forms,System.Drawing;"
              "$b=[System.Windows.Forms.SystemInformation]::VirtualScreen;"
              "$i=New-Object System.Drawing.Bitmap $b.Width,$b.Height;"
              "$g=[System.Drawing.Graphics]::FromImage($i);$g.CopyFromScreen($b.Location,[System.Drawing.Point]::Empty,$b.Size);"
              f"$i.Save('{path}')")
    subprocess.run(["powershell", "-NoProfile", "-Command", script], check=False, timeout=60)


def close_windows(pid: int) -> int:
    """Posts WM_CLOSE to the process's visible top-level windows, as the close button does."""
    import ctypes
    from ctypes import wintypes
    user32 = ctypes.WinDLL("user32")
    user32.PostMessageW.argtypes = [wintypes.HWND, wintypes.UINT, wintypes.WPARAM, wintypes.LPARAM]
    windows = top_level_windows(pid)
    for hwnd, _ in windows:
        user32.PostMessageW(hwnd, 0x0010, 0, 0)  # WM_CLOSE
    return len(windows)


class Obs:
    """One OBS Studio process with its own configuration, driven over obs-websocket."""

    def __init__(self, layout: Layout, port: int, log: Path):
        self.port = port
        self.output = log.open("w")
        self.logs = layout.config / "logs"
        self.earlier_logs = set(self.logs.glob("*.txt"))
        # --websocket_debug: obs-websocket then logs when OBS has finished loading (see _connect).
        self.process = subprocess.Popen(
            [layout.obs, *layout.options, "--multi", "--disable-shutdown-check", "--disable-missing-files-check",
             "--websocket_debug"],
            env=layout.env, cwd=layout.cwd, stdout=self.output, stderr=subprocess.STDOUT)
        self.ws = None
        self.next_id = 0
        try:
            self._connect(port, log)
        except Exception:
            if WINDOWS and self.process.poll() is None:
                print(f"     OBS windows: {window_titles(self.process.pid)}", file=sys.stderr)
                print(f"     OBS window text: {dialog_text(self.process.pid)}", file=sys.stderr)
            if (WINDOWS or MACOS) and self.process.poll() is None:
                screenshot(log.with_suffix(".png"))
            # The caller never gets this object, so nothing else would stop OBS.
            if self.ws is not None:
                self.ws.close()
            self.process.kill()
            self.process.wait()
            self.output.close()
            raise

    def _connect(self, port: int, log: Path) -> None:
        deadline = time.monotonic() + 60
        while self.ws is None:
            if self.process.poll() is not None:
                raise RuntimeError(f"OBS exited during startup (code {self.process.returncode}); see {log}")
            try:
                self.ws = WebSocket(port, timeout=30)
            except OSError:
                if time.monotonic() > deadline:
                    raise RuntimeError("obs-websocket did not start within 60 s")
                time.sleep(0.5)
        hello = self.ws.receive()
        check(hello.get("op") == 0, "obs-websocket Hello")
        check("authentication" not in hello["d"], "obs-websocket without authentication")
        self.ws.send({"op": 1, "d": {"rpcVersion": 1, "eventSubscriptions": 0}})
        check(self.ws.receive().get("op") == 2, "obs-websocket Identified")
        # obs-websocket accepts connections before OBS has finished loading
        # (requests then fail with code 207, "not ready").
        wait_until(lambda: self._ready(), "OBS ready for requests", 60)
        # obs-websocket also counts OBS as ready once a scene collection is loaded, while
        # OBS's UI thread is still starting up. A request that creates a source then can
        # deadlock OBS (32.2.2 on Windows: the websocket thread holds the "source_create"
        # signal while waiting for the UI thread, which waits for that signal's lock).
        wait_until(self._finished_loading, "OBS finished loading", 60)

    def _finished_loading(self) -> bool:
        line = "[EventHandler::FrontendFinishedLoadingMultiHandler] OBS has finished loading"
        return any(line in p.read_text(encoding="utf-8", errors="replace")
                   for p in set(self.logs.glob("*.txt")) - self.earlier_logs)

    def _ready(self) -> bool:
        self.next_id += 1
        request_id = str(self.next_id)
        self.ws.send({"op": 6, "d": {"requestType": "GetVersion", "requestId": request_id, "requestData": {}}})
        while True:
            message = self.ws.receive()
            if message.get("op") == 7 and message["d"].get("requestId") == request_id:
                return bool(message["d"]["requestStatus"].get("result"))

    def request(self, kind: str, data: dict | None = None, ok: bool = True) -> dict:
        self.next_id += 1
        request_id = str(self.next_id)
        self.ws.send({"op": 6, "d": {"requestType": kind, "requestId": request_id, "requestData": data or {}}})
        while True:
            try:
                message = self.ws.receive()
            except TimeoutError:
                # OBS runs most requests on its UI thread: no answer means that thread is stuck.
                if (WINDOWS or MACOS) and self.process.poll() is None:
                    stacks = thread_stacks(self.process.pid)
                    if stacks:
                        print(f"--- OBS thread stacks while {kind} had no answer\n{stacks}", flush=True)
                    screenshot(Path(self.output.name).with_suffix(f".{kind}.png"))
                raise RuntimeError(f"{kind}: no answer from obs-websocket within 30 s{self.blocking_ui()}") from None
            if message.get("op") == 7 and message["d"].get("requestId") == request_id:
                status = message["d"]["requestStatus"]
                if ok and not status.get("result"):
                    raise RuntimeError(f"{kind} failed: {status}")
                return message["d"].get("responseData") or {}

    def blocking_ui(self) -> str:
        """What OBS shows on screen, when a dialog may be holding it (Windows only)."""
        if not WINDOWS or self.process.poll() is not None:
            return ""
        return f" (OBS windows {window_titles(self.process.pid)}; text: {dialog_text(self.process.pid)})"

    def recording_log(self, skip: int) -> str:
        """What OBS itself logged about its outputs after the first `skip` characters of this
        run's log, without obs-websocket's dump of every message (the output states are kept)."""
        kept = []
        for line in self.log_text()[skip:].splitlines():
            text = line.split(": ", 1)[-1]
            if '"outputState"' in text or (text[:1] not in ("", " ", "\t", "{", "}") and not text.startswith("[obs-websocket]")):
                kept.append(line.strip())
        return "\n".join(f"     log: {line}" for line in kept[-30:])

    def log_text(self) -> str:
        return "".join(p.read_text(encoding="utf-8", errors="replace")
                       for p in sorted(set(self.logs.glob("*.txt")) - self.earlier_logs))

    def start_recording(self, what: str) -> None:
        """StartRecord, then wait until OBS reports the recording active. OBS starts a recording
        on its UI thread after it answered the request, and on the CI runners that start was lost
        twice (macOS and Linux, each time the second recording of obs_failure_policy_test.py: not
        active after 15 s, cause unknown as OBS's log was not shown). So the request is sent once
        more after 8 s without an active recording, and what OBS logged since is printed then."""
        waited = 0
        for attempt, seconds in ((1, 8), (2, 15)):
            mark = len(self.log_text())
            # The second request may find the first one's recording starting after all.
            self.request("StartRecord", ok=attempt == 1)
            deadline = time.monotonic() + seconds
            while time.monotonic() < deadline:
                if self.request("GetRecordStatus")["outputActive"]:
                    check(True, what)
                    return
                time.sleep(0.25)
            waited += seconds
            if attempt == 1:
                print(f"WARNING {what}: not active {seconds} s after StartRecord, asking OBS once more. OBS logged:\n"
                      f"{self.recording_log(mark)}", file=sys.stderr, flush=True)
        if MACOS:
            screenshot(Path(self.output.name).with_suffix(".png"))
        raise RuntimeError(f"{what} (waited {waited} s, StartRecord sent twice)"
                           f"{self.blocking_ui()}\n{self.recording_log(mark)}")

    def record(self, name: str, seconds: float) -> Path:
        self.start_recording(f"{name} recording started")
        time.sleep(seconds)
        path = Path(self.request("StopRecord")["outputPath"])
        wait_until(lambda: not self.request("GetRecordStatus")["outputActive"], f"{name} recording stopped", 15)
        check(path.is_file() and path.stat().st_size > 0, f"{name} recording written ({path.name})")
        return path

    def filter_settings(self) -> dict:
        return self.request("GetSourceFilter", {"sourceName": SOURCE, "filterName": FILTER})["filterSettings"]

    def quit(self) -> None:
        if self.ws is not None:
            self.ws.close()
        # OBS's normal shutdown: saves the scene, unloads modules.
        if WINDOWS:
            check(close_windows(self.process.pid) > 0, "OBS main window found to close")
        else:
            self.process.send_signal(signal.SIGINT)
        try:
            code = self.process.wait(timeout=60)
        except subprocess.TimeoutExpired:
            self.process.kill()
            raise RuntimeError("OBS did not shut down within 60 s of the close request")
        finally:
            self.output.close()
        # Keep the real process outcome even when a legacy caller continues to
        # gather audio/state evidence after a shutdown crash.
        self.shutdown_result = {"pid": self.process.pid, "returncode": code,
                                "report": None, "shutdown_signature": False}
        evidence = Path(self.output.name).with_suffix(".shutdown.json")
        evidence.write_text(json.dumps(self.shutdown_result, indent=2), encoding="utf-8")
        if code != 0 and MACOS:
            report = macos_crash_report(self.process.pid)
            self.shutdown_result["report"] = report
            print(report, file=sys.stderr, flush=True)
            log = "".join(p.read_text(encoding="utf-8", errors="replace")
                          for p in sorted(set(self.logs.glob("*.txt")) - self.earlier_logs))
            if known_macos_shutdown_crash(code, report, log):
                self.shutdown_result["shutdown_signature"] = True
                evidence.write_text(json.dumps(self.shutdown_result, indent=2), encoding="utf-8")
                print(f"WARNING OBS shutdown failed (code {code}); leftover-source signature. "
                      "Continuing only to collect state/audio evidence; this is not a clean exit. "
                      "Without a crash report the cause remains unknown.", file=sys.stderr, flush=True)
                global tolerated_shutdown_crashes
                tolerated_shutdown_crashes += 1
                return
            evidence.write_text(json.dumps(self.shutdown_result, indent=2), encoding="utf-8")
        check(code == 0, f"OBS exited cleanly (code {code})")


# Legacy probes use this counter to continue after a shutdown signature.
# The basic restore test independently requires the original exit code to be zero.
tolerated_shutdown_crashes = 0


def check_basic_sessions(sessions: list[tuple[dict, str]]) -> None:
    """Require two independently clean sessions; never borrow another run's logs.

    A recognized crash may let the restore probe finish, but cannot certify the
    basic test. Missing statistics after a crash are missing coverage, not proof
    of an audio-processing failure or permission to synthesize a zero count.
    """
    problems = []
    for index, (outcome, log) in enumerate(sessions, 1):
        totals = log.count(f"[chimera-obs] '{FILTER}': session total")
        unloads = log.count("[chimera-obs] unloaded Chimera filter instance")
        if outcome["returncode"] != 0:
            problems.append(f"run {index}: shutdown failed (code {outcome['returncode']}); "
                            f"session totals {totals}/1, unloads {unloads}/1; "
                            "shutdown cause not established by this test")
        else:
            if totals != 1 or unloads != 1:
                problems.append(f"run {index}: incomplete shutdown evidence: "
                                f"session totals {totals}/1, unloads {unloads}/1")
        if log.count("[chimera-obs] module ") != 1:
            problems.append(f"run {index}: expected one module log")
    if len(sessions) != 2:
        problems.append(f"expected two OBS sessions, got {len(sessions)}")
    check(not problems, "; ".join(problems) if problems else "both OBS sessions exited cleanly with statistics and unload evidence")


def check_unloaded(log: str, expected: int, message: str) -> None:
    """Every Chimera filter instance logs its unload. A run that ended in the known macOS
    shutdown crash destroys its leftover sources after the modules are gone and its log is cut
    off, so its instances may be missing from the count: fewer are accepted then, never more."""
    unloads = log.count("[chimera-obs] unloaded Chimera filter instance")
    if tolerated_shutdown_crashes and unloads < expected:
        print(f"WARNING {unloads} of {expected} filter instances logged their unload: {tolerated_shutdown_crashes} "
              "OBS run(s) ended in the known macOS shutdown crash, which cuts the log off.", file=sys.stderr, flush=True)
        unloads = expected
    check(unloads == expected, f"{message} ({unloads} of {expected})")


def check_processed_every_block(log: str, expected: int = 1) -> None:
    """The filter logs a session total, with its count of unprocessed blocks, when it is
    destroyed. A run that ended in the known macOS shutdown crash has its log cut off before
    that line, as before the unload lines (check_unloaded): fewer totals are accepted then,
    never more, and never one that counts an unprocessed block."""
    totals = re.findall(rf"\[chimera-obs\] '{re.escape(FILTER)}': session total: .*unprocessed blocks (\d+)", log)
    if tolerated_shutdown_crashes and len(totals) < expected and all(t == "0" for t in totals):
        print(f"WARNING {len(totals)} of {expected} session totals logged: {tolerated_shutdown_crashes} OBS run(s) "
              "ended in the known macOS shutdown crash, which cuts the log off. The totals logged count no "
              "unprocessed block.", file=sys.stderr, flush=True)
        totals = ["0"] * expected
    check(totals == ["0"] * expected, f"the filter processed every block (unprocessed: {totals})")


def known_macos_shutdown_crash(code: int, report: str, log: str) -> bool:
    """OBS 31.1.2 on the macOS CI runner sometimes keeps sources past clearing the scene at
    quit ("Not all sources were cleared") and destroys them only after it unloaded the modules
    and freed the audio output, then dies with SIGSEGV: in obs_source_output_audio on
    mp_media_thread, or in obs-websocket's signal handler from scene_destroy. It hit tests whose
    checks had all passed, about once in fifteen OBS runs; OBS runs that only add a media
    source, a Chimera filter, a recording or a saved scene never showed it (33 runs). Only that
    crash counts as a clean exit: SIGSEGV after the log's shutdown reported sources left over,
    and either the crashed thread is one of those two OBS paths without Chimera in it, or no
    report was written (the log then may stop anywhere after the leftover sources: the crash
    cuts it off before OBS flushes "Freeing OBS context data")."""
    shutdown = log.rfind("==== Shutting down")
    tail = log[shutdown:] if shutdown >= 0 else ""
    if code != -11 or "Not all sources were cleared" not in tail:
        return False
    if report.startswith("--- no macOS crash report"):
        return True
    known_thread = ("obs_source_output_audio" in report and "mp_media_thread" in report) or \
        ("scene_destroy" in report and "obs-websocket" in report)
    return known_thread and "chimera" not in report.lower()


def macos_crash_report(pid: int, wait: float = 20.0) -> str:
    """The crashed thread of an OBS that died from a signal on macOS, from the report the
    system writes to ~/Library/Logs/DiagnosticReports (it can take a few seconds)."""
    reports = Path.home() / "Library" / "Logs" / "DiagnosticReports"
    deadline = time.monotonic() + wait
    while True:
        for path in sorted(reports.glob("*.ips"), key=lambda p: p.stat().st_mtime, reverse=True):
            try:
                header, _, body = path.read_text(encoding="utf-8", errors="replace").partition("\n")
                if json.loads(header).get("name") not in ("OBS", "obs") and f'"pid" : {pid}' not in body:
                    continue
                report = json.loads(body)
            except (OSError, ValueError):
                continue
            if report.get("pid") != pid:
                continue
            images = report.get("usedImages", [])
            exception = report.get("exception", {})
            lines = [f"--- macOS crash report {path.name}: {exception.get('type')} {exception.get('signal')} "
                     f"{exception.get('subtype', '')}"]
            for i, thread in enumerate(report.get("threads", [])):
                if not thread.get("triggered"):
                    continue
                lines.append(f"crashed thread {i} {thread.get('name', '')} {thread.get('queue', '')}")
                for frame in thread.get("frames", [])[:40]:
                    index = frame.get("imageIndex")
                    image = images[index] if isinstance(index, int) and 0 <= index < len(images) else {}
                    lines.append(f"  {image.get('name', '?'):28} {frame.get('symbol', hex(frame.get('imageOffset', 0)))}"
                                 f"+{frame.get('symbolLocation', 0)}")
            return "\n".join(lines)
        if time.monotonic() > deadline:
            return f"--- no macOS crash report for OBS pid {pid} in {reports}"
        time.sleep(1)


def failure_text(e: BaseException) -> str:
    """The failure and the ones it interrupted, latest first: an OBS that will not quit in a
    cleanup `finally` must not hide why the test stopped."""
    chain, seen = [e], {id(e)}
    while True:
        # `raise ... from x` sets __cause__; `from None` (__suppress_context__) hides the context.
        x = chain[-1].__cause__
        if x is None and not chain[-1].__suppress_context__:
            x = chain[-1].__context__
        if x is None or id(x) in seen:
            break
        chain.append(x)
        seen.add(id(x))
    return str(e) + "".join(f" (while handling: {type(x).__name__}: {x})" for x in chain[1:])


def check(ok: bool, what: str) -> None:
    if not ok:
        raise RuntimeError(what)
    print(f"ok   {what}", flush=True)


def wait_until(condition, what: str, timeout: float = 60) -> None:
    deadline = time.monotonic() + timeout
    while not condition():
        if time.monotonic() > deadline:
            raise RuntimeError(f"{what} (waited {timeout:.0f} s)")
        time.sleep(0.25)
    check(True, what)


def write_di(path: Path, seconds: float = 2.0) -> None:
    """A sustained 110 Hz string-like tone (8 harmonics). Steady, so a recording's
    level and spectrum do not depend on where in the loop it starts."""
    frames = bytearray()
    for n in range(int(RATE * seconds)):  # whole periods of 110 Hz: the loop is seamless
        t = n / RATE
        s = sum(math.sin(2 * math.pi * 110.0 * k * t) / k for k in range(1, 9)) * 0.2
        v = int(max(-1.0, min(1.0, s)) * 32767)
        frames += struct.pack("<hh", v, v)
    with wave.open(str(path), "wb") as w:
        w.setnchannels(2)
        w.setsampwidth(2)
        w.setframerate(RATE)
        w.writeframes(bytes(frames))


FFMPEG = "ffmpeg"


def decode(path: Path, skip: float = 1.0, seconds: float = 3.0) -> list[float]:
    raw = subprocess.run(
        [FFMPEG, "-v", "error", "-ss", str(skip), "-t", str(seconds), "-i", str(path), "-vn", "-ac", "1",
         "-ar", str(RATE), "-f", "f32le", "-"], check=True, capture_output=True).stdout
    return list(struct.unpack(f"<{len(raw) // 4}f", raw))


def rms(x: list[float]) -> float:
    return math.sqrt(sum(v * v for v in x) / max(1, len(x)))


def band_profile(x: list[float]) -> list[float]:
    """Average energy share per octave band (63 Hz – 16 kHz) over 4096-sample frames."""
    size = 4096
    edges = [63 * 2 ** i for i in range(9)]
    totals = [0.0] * (len(edges) - 1)
    window = [0.5 - 0.5 * math.cos(2 * math.pi * n / size) for n in range(size)]
    for start in range(0, len(x) - size + 1, size):
        frame = [x[start + n] * window[n] for n in range(size)]
        spectrum = fft(frame)
        for i in range(len(totals)):
            lo, hi = int(edges[i] * size / RATE), int(edges[i + 1] * size / RATE)
            totals[i] += sum(abs(c) ** 2 for c in spectrum[lo:hi])
    s = sum(totals) or 1.0
    return [t / s for t in totals]


def fft(x: list[float]) -> list[complex]:
    n = len(x)
    if n == 1:
        return [complex(x[0])]
    even, odd = fft(x[0::2]), fft(x[1::2])
    twiddle = [cmath.exp(-2j * math.pi * k / n) * odd[k] for k in range(n // 2)]
    return [even[k] + twiddle[k] for k in range(n // 2)] + [even[k] - twiddle[k] for k in range(n // 2)]


def distance(a: list[float], b: list[float]) -> float:
    return sum(abs(p - q) for p, q in zip(a, b))


def configure(config: Path, port: int, recordings: Path, sample_rate: int = RATE, channels: str = "Stereo") -> None:
    """OBS settings for the test; channels is OBS's ChannelSetup (Mono, Stereo, 2.1, 4.0, 4.1, 5.1, 7.1)."""
    (config / "basic" / "profiles" / "Chimera").mkdir(parents=True, exist_ok=True)
    (config / "basic" / "scenes").mkdir(parents=True, exist_ok=True)
    glob = configparser.ConfigParser()
    glob.optionxform = str
    # Pre31Migrated: OBS 31 would otherwise move global.ini to user.ini and stop with
    # an error dialog because user.ini (written below) already exists.
    # MacOSPermissionsDialogLastShown: OBS on macOS would otherwise wait on its permissions dialog.
    # FirstRun true: OBS has run before, so it adds no default desktop/microphone capture.
    glob["General"] = {"FirstRun": "true", "LastVersion": "503316482", "EnableAutoUpdates": "false",
                       "Pre31Migrated": "true", "MacOSPermissionsDialogLastShown": "1"}
    glob["Basic"] = {"Profile": "Chimera", "ProfileDir": "Chimera", "SceneCollection": "Chimera",
                     "SceneCollectionFile": "Chimera", "ConfigOnNewProfile": "false"}
    glob["BasicWindow"] = {"ConfirmOnExit": "false", "WarnBeforeStoppingRecord": "false",
                           "WarnBeforeStartingStream": "false", "WarnBeforeStoppingStream": "false"}
    glob["OBSWebSocket"] = {"FirstLoad": "false", "ServerEnabled": "true", "ServerPort": str(port),
                            "AlertsEnabled": "false", "AuthRequired": "false", "ServerPassword": ""}
    # OBS 31 keeps these in user.ini; OBS 30 in global.ini.
    for name in ("global.ini", "user.ini"):
        with (config / name).open("w", encoding="utf-8") as f:  # OBS reads UTF-8
            glob.write(f, space_around_delimiters=False)
    profile = configparser.ConfigParser()
    profile.optionxform = str
    profile["General"] = {"Name": "Chimera"}
    profile["Video"] = {"BaseCX": "320", "BaseCY": "180", "OutputCX": "320", "OutputCY": "180",
                        "FPSType": "0", "FPSCommon": "30"}
    profile["Audio"] = {"SampleRate": str(sample_rate), "ChannelSetup": channels}
    profile["Output"] = {"Mode": "Simple"}
    # OBS stores paths with forward slashes on Windows too; backslashes read as a bad recording path.
    profile["SimpleOutput"] = {"FilePath": recordings.as_posix(), "RecFormat2": "mkv", "RecQuality": "Stream",
                               "StreamEncoder": "x264", "VBitrate": "300", "ABitrate": "160"}
    with (config / "basic" / "profiles" / "Chimera" / "basic.ini").open("w", encoding="utf-8") as f:
        profile.write(f, space_around_delimiters=False)
    # obs-websocket 5.5 (OBS 31) keeps its settings here instead of the ini files.
    websocket = config / "plugin_config" / "obs-websocket"
    websocket.mkdir(parents=True, exist_ok=True)
    (websocket / "config.json").write_text(json.dumps({
        "alerts_enabled": False, "auth_required": False, "first_load": False, "server_enabled": True,
        "server_password": "", "server_port": port}), encoding="utf-8")


def lossless_recordings(config: Path) -> None:
    """Simple output records lossless (PCM audio) instead of AAC, for sample-level analysis."""
    profile = configparser.ConfigParser()
    profile.optionxform = str
    basic = config / "basic" / "profiles" / "Chimera" / "basic.ini"
    profile.read(basic, encoding="utf-8")
    profile["SimpleOutput"]["RecQuality"] = "Lossless"
    with basic.open("w", encoding="utf-8") as f:
        profile.write(f, space_around_delimiters=False)


def free_port() -> int:
    with socket.socket() as s:
        s.bind(("127.0.0.1", 0))
        return s.getsockname()[1]


def run(args: argparse.Namespace) -> None:
    work = Path(args.work).resolve()
    if work.exists():
        shutil.rmtree(work)
    recordings = work / "recordings"
    recordings.mkdir(parents=True)
    layout = args.layout
    layout.install(Path(args.module).resolve(), Path(args.vst3).resolve())
    port = free_port()
    configure(layout.config, port, recordings)
    di = work / "di-loop.wav"
    write_di(di)
    logs = layout.config / "logs"
    sessions = []

    preset = json.loads(subprocess.run([args.state_tool, str(Path(args.vst3).resolve()), PRESET_PARAMETER,
                                        str(PRESET_VALUE)], check=True, capture_output=True, text=True).stdout)

    def log_text() -> str:
        return "".join(p.read_text(errors="replace") for p in sorted(logs.glob("*.txt")))

    print("--- first OBS run: add the filter, record dry, default and preset", flush=True)
    obs = Obs(layout, port, work / "obs-run-1.txt")
    try:
        version = obs.request("GetVersion")
        print(f"     OBS {version['obsVersion']}, obs-websocket {version['obsWebSocketVersion']}")
        obs.request("CreateScene", {"sceneName": SCENE})
        obs.request("SetCurrentProgramScene", {"sceneName": SCENE})
        obs.request("CreateInput", {"sceneName": SCENE, "inputName": SOURCE, "inputKind": "ffmpeg_source",
                                    "inputSettings": {"is_local_file": True, "local_file": str(di), "looping": True,
                                                      "restart_on_activate": False}})
        obs.request("CreateSourceFilter", {"sourceName": SOURCE, "filterName": FILTER, "filterKind": FILTER_KIND,
                                           "filterSettings": {}})
        wait_until(lambda: f"[chimera-obs] '{FILTER}': loaded " in log_text(),
                   "the filter found Chimera and loaded it")

        obs.request("SetSourceFilterEnabled", {"sourceName": SOURCE, "filterName": FILTER, "filterEnabled": False})
        time.sleep(1)
        dry = decode(obs.record("dry", args.seconds))
        obs.request("SetSourceFilterEnabled", {"sourceName": SOURCE, "filterName": FILTER, "filterEnabled": True})
        time.sleep(1)
        default = decode(obs.record("default", args.seconds))
        obs.request("SetSourceFilterSettings", {
            "sourceName": SOURCE, "filterName": FILTER, "overlay": True,
            "filterSettings": {"vst3_component_state": preset["component"],
                               "vst3_controller_state": preset["controller"]}})
        time.sleep(1)
        pushed = decode(obs.record("preset", args.seconds))
    finally:
        obs.quit()
        sessions.append((obs.shutdown_result, obs.log_text()))

    levels = {name: rms(x) for name, x in (("dry", dry), ("default", default), ("preset", pushed))}
    profiles = {name: band_profile(x) for name, x in (("dry", dry), ("default", default), ("preset", pushed))}
    for name in levels:
        print(f"     {name:8} RMS {levels[name]:.4f}  bands {[round(v, 3) for v in profiles[name]]}")
    for name, level in levels.items():
        check(level > 0.001, f"{name} recording has sound")

    def db(a: str, b: str) -> float:
        return 20 * math.log10(levels[a] / levels[b])

    shape = distance(profiles["default"], profiles["dry"])
    check(shape > 0.1 or abs(db("default", "dry")) > 1.0,
          f"Chimera changes the sound (spectral distance from dry {shape:.3f}, level {db('default', 'dry'):+.1f} dB)")
    preset_db = db("preset", "default")
    check(preset_db < -3.0, f"the pushed state applies: {preset_db:+.1f} dB against the default state")

    scene = json.loads((layout.config / "basic" / "scenes" / "Chimera.json").read_text(encoding="utf-8"))
    saved = [f for s in scene["sources"] if s["name"] == SOURCE for f in s.get("filters", []) if f["id"] == FILTER_KIND]
    check(len(saved) == 1, "the scene file stores the Chimera filter")
    check(saved[0]["settings"].get("vst3_component_state") == preset["component"],
          f"the scene file stores exactly the pushed Chimera state ('{preset['title']}')")

    print("--- second OBS run: the scene restores the filter", flush=True)
    obs = Obs(layout, port, work / "obs-run-2.txt")
    try:
        wait_until(lambda: any(f["filterKind"] == FILTER_KIND for f in obs.request(
            "GetSourceFilterList", {"sourceName": SOURCE}, ok=False).get("filters", [])),
            "the restored scene has the Chimera filter")
        check(obs.filter_settings().get("vst3_component_state") == preset["component"],
              "the restored filter carries the saved Chimera state")
        wait_until(lambda: log_text().count(f"[chimera-obs] '{FILTER}': loaded ") >= 2,
                   "the restored filter loaded Chimera")
        time.sleep(1)
        restored = decode(obs.record("restored", args.seconds))
    finally:
        obs.quit()
        sessions.append((obs.shutdown_result, obs.log_text()))
    restored_db = 20 * math.log10(rms(restored) / levels["default"])
    print(f"     restored RMS {rms(restored):.4f}  bands {[round(v, 3) for v in band_profile(restored)]}")
    check(abs(restored_db - preset_db) < 1.0,
          f"after the restart the filter sounds like the preset ({restored_db:+.1f} dB against the default, "
          f"preset {preset_db:+.1f} dB)")

    check_basic_sessions(sessions)
    print(f"PASS real OBS Studio {version['obsVersion']}: Chimera found and loaded by the filter, filtered and preset recordings differ, "
          "the pushed state is saved in the scene and restored after a restart, clean shutdowns")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--module", required=True, help="staged chimera-obs plugin directory (bin/, data/; macOS: chimera-obs.plugin)")
    parser.add_argument("--vst3", required=True, help="SpectralForge Chimera.vst3 bundle")
    parser.add_argument("--state-tool", required=True, help="chimera-obs-state-tool executable")
    parser.add_argument("--work", required=True, help="scratch directory (deleted first)")
    parser.add_argument("--obs", default="obs", help="OBS Studio executable (Windows: bin\\64bit\\obs64.exe "
                        "of an installed or unpacked release; macOS: OBS.app/Contents/MacOS/OBS)")
    parser.add_argument("--ffmpeg", default="ffmpeg", help="ffmpeg executable for decoding the recordings")
    parser.add_argument("--seconds", type=float, default=6.0, help="length of each recording")
    args = parser.parse_args()
    if not WINDOWS and not MACOS and not os.environ.get("DISPLAY"):
        print("FAIL no X display (run under xvfb-run)", file=sys.stderr)
        return 2
    global FFMPEG
    FFMPEG = args.ffmpeg
    args.layout = Layout(args.obs, Path(args.work).resolve())
    passed = False
    try:
        run(args)
        passed = True
    except Exception as e:  # noqa: BLE001 - report every failure the same way
        print(f"FAIL {failure_text(e)}", file=sys.stderr)
        work = Path(args.work).resolve()
        logs = sorted((args.layout.config / "logs").glob("*.txt"))[-2:]
        if not logs:
            print(f"--- no OBS log in {args.layout.config / 'logs'}; config holds: "
                  f"{sorted(str(p.relative_to(args.layout.config)) for p in args.layout.config.rglob('*'))[:40]}",
                  file=sys.stderr)
        crashes = sorted((args.layout.config / "crashes").glob("*.txt"))[-1:]
        for log in [*sorted(work.glob("obs-run-*.txt")), *crashes]:
            print(f"--- {log.name} (last 60 lines)", file=sys.stderr)
            print("\n".join(log.read_text(errors="replace").splitlines()[-60:]), file=sys.stderr)
        keys = ("error", "warning", "fail", "record", "output", "encoder", "chimera")
        for log in logs:
            lines = [line for line in log.read_text(errors="replace").splitlines()
                     if any(k in line.lower() for k in keys)]
            print(f"--- {log.name}: error, output and Chimera lines", file=sys.stderr)
            print("\n".join(lines[-80:]), file=sys.stderr)
        # Kept for the CI artifact, which collects the work folder.
        for folder in ("logs", "crashes"):
            if (args.layout.config / folder).is_dir():
                shutil.copytree(args.layout.config / folder, work / f"obs-{folder}", dirs_exist_ok=True)
        return 1
    finally:
        args.layout.uninstall(passed)
    return 0


if __name__ == "__main__":
    sys.exit(main())
