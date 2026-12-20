"""Build the production sensor, estimator, workout and storage code against fake IR."""
import os
from pathlib import Path
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]


class HeartbeatTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        directory = tempfile.TemporaryDirectory(prefix="nxbike-hr-")
        cls.addClassCleanup(directory.cleanup)
        cls.binary = Path(directory.name) / "heartbeat"
        cc = os.environ.get("CC", "cc")
        san = ["-fsanitize=address,undefined", "-fno-omit-frame-pointer"] if os.environ.get("NXBIKETRACKER_SANITIZE") == "1" else []
        subprocess.run([
            cc, "-std=c11", "-O2", "-Wall", "-Wextra", "-Werror", *san, "-Iinclude", "-Itests/fakes",
            "tests/heartbeat.c", "tests/fakes/irs.c", "source/ir_camera.c", "source/heartrate.c",
            "source/calories.c", "source/workout.c", "source/activity.c", "source/storage.c", "-lm", "-o", str(cls.binary),
        ], cwd=ROOT, check=True)

    def test_signal(self):
        subprocess.run([self.binary, "signal"], check=True, timeout=5)

    def test_sensor_lifecycle(self):
        subprocess.run([self.binary, "camera"], check=True, timeout=5)

    def test_controller_routing_and_slow_camera(self):
        subprocess.run([self.binary, "discovery"], check=True, timeout=5)

    def test_dim_image_startup_errors_and_cancel(self):
        subprocess.run([self.binary, "startup"], check=True, timeout=5)

    def test_weak_wave_on_a_drifting_baseline_and_flat_control(self):
        subprocess.run([self.binary, "trace"], check=True, timeout=5)

    def test_noisy_weak_pulses_across_rates(self):
        subprocess.run([self.binary, "noisy"], check=True, timeout=5)

    def test_uncovered_contact_and_invalid_sources(self):
        subprocess.run([self.binary, "contact"], check=True, timeout=5)

    def test_calories_and_timing(self):
        subprocess.run([self.binary, "ride"], check=True, timeout=5)

    def test_persistence(self):
        subprocess.run([self.binary, "storage"], check=True, timeout=5)
