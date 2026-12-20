import os
from pathlib import Path
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]


class FitnessTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        data = tempfile.TemporaryDirectory()
        cls.addClassCleanup(data.cleanup)
        cls.executable = Path(data.name) / "fitness"
        flags = ["-std=c11", "-Wall", "-Wextra", "-Werror", "-O2", "-Iinclude",
                 '-DNXBIKETRACKER_DATA_DIR="test_data"']
        if os.getenv("NXBIKETRACKER_SANITIZE") == "1":
            flags += ["-fsanitize=address,undefined", "-fno-omit-frame-pointer"]
        subprocess.run([os.environ.get("CC", "cc"), *flags, "tests/fitness.c",
                        "source/fitness.c", "source/activity.c", "source/calories.c",
                        "source/workout.c", "source/sd_io.c", "-o", cls.executable],
                       cwd=ROOT, check=True)

    def check_scenario(self, name):
        with tempfile.TemporaryDirectory() as folder:
            subprocess.run([self.executable, name], cwd=folder, check=True)

    def test_calendar_missing_days_replacement_round_trip_and_damage(self):
        self.check_scenario("journal")

    def test_daily_archive_beyond_50_sessions_and_manual_edits(self):
        self.check_scenario("archive")

    def test_milestones_pulse_pair_and_default_cooldown(self):
        self.check_scenario("coach")

    def test_extended_session_restores_paused_and_only_counts_once(self):
        self.check_scenario("recovery")
