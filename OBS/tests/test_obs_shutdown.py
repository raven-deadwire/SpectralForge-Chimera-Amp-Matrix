#!/usr/bin/env python3
"""Shutdown verdict regressions; mocked process/logs, not an OBS compatibility test."""
import contextlib
import io
import json
from pathlib import Path
import tempfile
import unittest
from unittest.mock import Mock, patch

import obs_app_test as app


class ShutdownTests(unittest.TestCase):
    clean = ("[chimera-obs] module 0.1.0\n"
             f"[chimera-obs] '{app.FILTER}': session total: audio, unprocessed blocks 0\n"
             "[chimera-obs] unloaded Chimera filter instance\n")

    def session(self, code=0, log=None):
        return ({"returncode": code}, self.clean if log is None else log)

    def test_two_clean_sessions(self):
        app.check_basic_sessions([self.session(), self.session()])

    def test_recorded_rosetta_failure_is_shutdown_failure(self):
        truncated = "[chimera-obs] module 0.1.0\nNot all sources were cleared\n"
        with self.assertRaisesRegex(RuntimeError, r"run 1: shutdown failed \(code -11\)"):
            app.check_basic_sessions([self.session(-11, truncated), self.session()])

    def test_crash_with_complete_logs_still_fails(self):
        with self.assertRaisesRegex(RuntimeError, "shutdown failed"):
            app.check_basic_sessions([self.session(-11), self.session()])

    def test_other_run_cannot_supply_missing_statistics(self):
        with self.assertRaisesRegex(RuntimeError, "run 1: incomplete"):
            app.check_basic_sessions([self.session(0, ""), self.session(0, self.clean * 2)])

    def test_prior_global_tolerance_cannot_hide_missing_logs(self):
        with patch.object(app, "tolerated_shutdown_crashes", 9):
            with self.assertRaisesRegex(RuntimeError, "incomplete"):
                app.check_basic_sessions([self.session(), self.session(0, "")])

    def test_missing_second_run(self):
        with self.assertRaisesRegex(RuntimeError, "expected two"):
            app.check_basic_sessions([self.session()])

    def test_quit_preserves_signal_and_never_prints_clean_exit(self):
        with tempfile.TemporaryDirectory() as d:
            root = Path(d)
            (root / "obs.txt").write_text("==== Shutting down\nNot all sources were cleared\n")
            obs = app.Obs.__new__(app.Obs)
            obs.ws = Mock()
            obs.process = Mock(pid=42107)
            obs.process.wait.return_value = -11
            obs.logs = root
            obs.earlier_logs = set()
            obs.output = (root / "run.txt").open("w")
            out, err = io.StringIO(), io.StringIO()
            with patch.object(app, "MACOS", True), patch.object(app, "WINDOWS", False), \
                 patch.object(app, "tolerated_shutdown_crashes", 0), \
                 patch.object(app, "macos_crash_report", return_value="--- no macOS crash report"), \
                 contextlib.redirect_stdout(out), contextlib.redirect_stderr(err):
                obs.quit()
            self.assertEqual(obs.shutdown_result["returncode"], -11)
            self.assertEqual(json.loads((root / "run.shutdown.json").read_text())["returncode"], -11)
            self.assertNotIn("exited cleanly", out.getvalue())
            self.assertIn("cause remains unknown", err.getvalue())

    def test_unknown_signal_is_not_accepted(self):
        self.assertFalse(app.known_macos_shutdown_crash(-6, "--- no macOS crash report",
                         "==== Shutting down\nNot all sources were cleared"))


if __name__ == "__main__":
    unittest.main()
