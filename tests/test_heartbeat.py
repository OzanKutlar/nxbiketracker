"""Build the production sensor, estimator, workout and storage code against fake IR."""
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
        subprocess.run([
            "cc", "-std=c11", "-O2", "-Wall", "-Wextra", "-Werror", "-Iinclude", "-Itests/fakes",
            "tests/heartbeat.c", "tests/fakes/irs.c", "source/ir_camera.c", "source/heartrate.c",
            "source/calories.c", "source/workout.c", "source/storage.c", "-lm", "-o", str(cls.binary),
        ], cwd=ROOT, check=True)

    def test_signal(self):
        subprocess.run([self.binary, "signal"], check=True, timeout=5)

    def test_sensor_lifecycle(self):
        subprocess.run([self.binary, "camera"], check=True, timeout=5)

    def test_controller_routing_and_slow_camera(self):
        subprocess.run([self.binary, "discovery"], check=True, timeout=5)

    def test_image_transfer_and_failed_startup(self):
        subprocess.run([self.binary, "fallback"], check=True, timeout=5)

    def test_calories_and_timing(self):
        subprocess.run([self.binary, "ride"], check=True, timeout=5)

    def test_persistence(self):
        subprocess.run([self.binary, "storage"], check=True, timeout=5)
