"""End-to-end host tests exercising main.c, ui.c, workout.c, storage.c, and sound.c."""

import os
from pathlib import Path
import re
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]


class AppIntegrationTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.build = tempfile.TemporaryDirectory(prefix="nxbiketracker-app-tests-")
        cls.addClassCleanup(cls.build.cleanup)
        directory = Path(cls.build.name)
        cls.executable = directory / "app"
        cc = os.environ.get("CC", "cc")
        san = ["-fsanitize=address,undefined", "-fno-omit-frame-pointer"] if os.environ.get("NXBIKETRACKER_SANITIZE") == "1" else []
        flags = [
            cc, "-std=c11", "-O2", "-Wall", "-Wextra", "-Werror", *san,
            "-DWORKOUT_UI_TEST_HOOK",
            '-DNXBIKETRACKER_DATA_DIR="test_data"',
            "-I" + str(ROOT / "tests/fakes"),
            "-I" + str(ROOT / "include"),
        ]
        sources = [
            ("source/app.c", "app.o", []),
            ("source/fitness.c", "fitness.o", []),
            ("source/sd_io.c", "sd_io.o", []),
            ("source/ui.c", "ui.o", []),
            ("source/ui_font_aa.c", "ui_font_aa.o", []),
            ("source/activity.c", "activity.o", []),
            ("source/workout.c", "workout.o", []),
            ("source/calories.c", "calories.o", []),
            ("source/heartrate.c", "heartrate.o", []),
            ("source/ir_camera.c", "ir_camera.o", []),
            ("tests/fakes/irs.c", "irs.o", []),
            ("source/storage.c", "storage.o", []),
            ("source/sound.c", "sound.o", []),
            ("source/sound_synth.c", "sound_synth.o", []),
            ("source/haptics.c", "haptics.o", []),
        ]
        objs = []
        for rel, obj_name, extra in sources:
            out_obj = str(directory / obj_name)
            subprocess.run(flags + extra + ["-c", str(ROOT / rel), "-o", out_obj], check=True)
            objs.append(out_obj)
        subprocess.run(flags + objs + [str(ROOT / "tests/app_harness.c"), "-o", str(cls.executable)],
                       check=True)

    def run_scenario(self, scenario):
        with tempfile.TemporaryDirectory(prefix=f"run-{scenario}-") as run_dir:
            res = subprocess.run([str(self.executable), scenario], capture_output=True, text=True,
                                 cwd=run_dir, timeout=10)
            self.assertEqual(res.returncode, 0, res.stderr)
            frames = [f.strip() for f in res.stdout.split("\x1e") if f.strip()]
            self.assertTrue(frames)
            return frames

    def cues(self, frames):
        lines = [f for f in frames if f.startswith("CUES ")]
        self.assertEqual(len(lines), 1, frames)
        return lines[0]

    def test_dashboard_weight_note_plan_tabs_and_visibility(self):
        self.assertTrue(self.run_scenario("dashboard"))

    def test_quick_start_shutdown_then_resume_effort_mood_and_finish(self):
        with tempfile.TemporaryDirectory() as folder:
            for scenario in ("quick-start", "continue"):
                run = subprocess.run([str(self.executable), scenario], cwd=folder,
                                     text=True, capture_output=True, timeout=10)
                self.assertEqual(run.returncode, 0, run.stderr)
            data = Path(folder) / "test_data"
            self.assertEqual((data / "resume.bin").read_bytes(), bytes(4))
            self.assertTrue((data / "fitness.bin").stat().st_size > 0)

    def test_placement_adjustment_lock_and_release_prompts(self):
        self.assertEqual(self.run_scenario("guide"), ["guide OK"])

    def test_animation_timing_reversal_reset_and_framebuffer_stride(self):
        self.assertEqual(self.run_scenario("motion"), ["motion OK"])

    def test_controller_reaches_last_quest_edits_deletes_and_restores_it(self):
        frames = self.run_scenario("quest-cursor")
        self.assertIn("scr=0", [f for f in frames if f.startswith("UI ")][-1])

    def test_idle_reporting_and_retry_when_display_services_reject_requests(self):
        frames = self.run_scenario("display-fallback")
        self.assertTrue(any("scr=3" in f for f in frames))

    def test_touch_targets_match_visible_controls(self):
        self.assertEqual(self.run_scenario("targets"), ["targets OK"])

    def test_swipe_scrolls_without_activating_buttons_under_finger(self):
        frames = self.run_scenario("list-swipe")
        screens = [f for f in frames if f.startswith("UI ")]
        self.assertIn("scr=1", screens[0])
        self.assertIn("scr=0", screens[-1])

    def test_setup_start_dings_phase_transitions_and_summary(self):
        frames = self.run_scenario("setup-start-complete")
        ui = [f for f in frames if f.startswith("UI ")]
        self.assertIn("scr=0", ui[0])
        self.assertTrue(any("scr=3" in f and "ph=0/3" in f for f in ui), ui)
        self.assertTrue(any("scr=3" in f and "ph=1/3" in f for f in ui), ui)
        self.assertTrue(any("scr=3" in f and "ph=2/3" in f for f in ui), ui)
        self.assertIn("scr=4", ui[-1])
        self.assertIn("nat=1", ui[-1])
        self.assertIn("hist=1", ui[-1])
        # Countdown dings (D), phase transitions (P), and ride-complete chime (C).
        c = self.cues(frames)
        self.assertIn("DDP", c)
        self.assertTrue(c.endswith("C"), c)

    def test_pause_freezes_timer_and_end_confirm_times_out_before_confirming(self):
        frames = self.run_scenario("pause-and-end-confirm")
        ui = [f for f in frames if f.startswith("UI ")]
        self.assertTrue(any("pause=1" in f for f in ui), ui)
        self.assertTrue(any("endc=1" in f for f in ui), ui)
        # After 4s timeout, endc resets back to 0 before the quick double-press.
        first_endc = next(i for i, f in enumerate(ui) if "endc=1" in f)
        self.assertTrue(any("endc=0" in f and "scr=3" in f for f in ui[first_endc + 1:]), ui)
        self.assertIn("scr=4", ui[-1])
        self.assertIn("nat=0", ui[-1])
        self.assertIn("hist=1", ui[-1])

    def test_side_quest_reroll_minitimer_done_and_summary_count(self):
        frames = self.run_scenario("side-quest-flow")
        ui = [f for f in frames if f.startswith("UI ")]
        self.assertTrue(any("evt=1" in f for f in ui), ui)
        self.assertIn("scr=4", ui[-1])
        self.assertIn("qdone=1", ui[-1])
        # Phase skip (P), event open (E), reroll soft tick (T), skip (P), complete (C).
        c = self.cues(frames)
        self.assertIn("ET", c)
        self.assertTrue(c.endswith("C"), c)

    def test_touch_navigates_setup_presets_tracker_and_summary(self):
        frames = self.run_scenario("touch-setup-and-tracker")
        ui = [f for f in frames if f.startswith("UI ")]
        self.assertTrue(any("mode=1" in f for f in ui), ui)
        self.assertTrue(any("main=30" in f for f in ui), ui)
        self.assertTrue(any("scr=3" in f and "pause=1" in f for f in ui), ui)
        self.assertTrue(any("snd=0" in f for f in ui), ui)
        self.assertTrue(any("scr=4" in f for f in ui), ui)
        self.assertIn("scr=0", ui[-1])
        hashes = [re.search(r"hash=([0-9a-f]+)", f).group(1) for f in ui]
        self.assertGreaterEqual(len(set(hashes)), 5)

    def test_events_and_history_subviews_open_and_render(self):
        frames = self.run_scenario("events-and-history-views")
        ui = [f for f in frames if f.startswith("UI ")]
        self.assertTrue(any("scr=1" in f for f in ui), ui)
        self.assertTrue(any("scr=2" in f for f in ui), ui)

    def test_screen_off_draws_black_and_wakes_safely_without_ending_ride(self):
        frames = self.run_scenario("screen-off-wake")
        self.assertTrue(any(f.startswith("BLACK black=1") for f in frames), frames)
        ui = [f for f in frames if f.startswith("UI ")]
        self.assertIn("scr=3", ui[-1])
        self.assertIn("endc=0", ui[-1])

    def test_standalone_heartbeat_is_isolated_and_releases_the_camera(self):
        frames = self.run_scenario("pulse-test")
        self.assertTrue(any("scr=5" in f and "ir=1" in f for f in frames))
        self.assertTrue(any("scr=0" in f and "starts=1" in f and "ir=0" in f for f in frames))
        self.assertTrue(any("scr=3" in f and "ir=0" in f for f in frames))
        self.assertTrue(all("checks=0" in f and "hist=0" in f for f in frames if f.startswith("UI ")))

    def test_heartbeat_start_by_button_and_touch(self):
        frames = self.run_scenario("pulse-touch")
        self.assertTrue(any("scr=5" in f and "starts=1 ir=1" in f for f in frames))
        self.assertTrue(any("scr=5" in f and "starts=2 ir=1" in f for f in frames))
        self.assertTrue(any("scr=0" in f and "starts=2 ir=0 checks=0" in f for f in frames))

    def test_successful_standalone_check_is_discarded(self):
        frames = self.run_scenario("pulse-isolation")
        self.assertTrue(any("scr=3" in f and "starts=1 ir=0 checks=0" in f for f in frames))

    def test_accepted_ir_pulse_reaches_ride_and_history(self):
        frames = self.run_scenario("pulse-success")
        self.assertTrue(any("scr=3" in f and "checks=1" in f for f in frames))
        self.assertTrue(any("scr=4" in f and "hist=1" in f and "checks=1" in f for f in frames))

    def test_assumed_default_hr_when_sensor_closed_accumulates_calories_and_persists(self):
        frames = self.run_scenario("assumed-hr-ride")
        self.assertTrue(any("scr=3" in f and "checks=1" in f and "starts=0" in f for f in frames))
        self.assertTrue(any("scr=4" in f and "hist=1" in f and "checks=1" in f for f in frames))

    def test_minute_prompts_and_skip_do_not_interrupt_active_time(self):
        frames = self.run_scenario("pulse-ride")
        self.assertTrue(any("scr=3" in f and "act=0 " in f and "starts=1 ir=1" in f for f in frames))
        self.assertTrue(any("act=59 " in f and "starts=1 ir=0" in f for f in frames))
        self.assertTrue(any("act=60 " in f and "starts=2 ir=1" in f for f in frames))
        self.assertTrue(any("pause=1" in f and "starts=2 ir=0" in f for f in frames))

    def test_audio_failure_keeps_app_working_silently(self):
        frames = self.run_scenario("audio-error-silent")
        self.assertEqual(self.cues(frames), "CUES n=0 seq=")
        ui = [f for f in frames if f.startswith("UI ")]
        self.assertTrue(any("scr=3" in f and "ph=1/3" in f for f in ui), ui)

    def test_surround_6ch_audio_renders_cleanly_to_front_lr(self):
        frames = self.run_scenario("audio-surround-6ch")
        self.assertEqual(self.cues(frames), "CUES n=1 seq=P")

    def test_focus_loss_autopause_and_plus_exit_guard_save_ride(self):
        frames = self.run_scenario("focus-loss-and-plus-guard")
        ui = [f for f in frames if f.startswith("UI ")]
        self.assertTrue(any("pause=1" in f and "act=6 " in f for f in ui), ui)
        self.assertIn("scr=3", ui[-1])

    def test_touch_screenoff_pill_and_heartbeat_stop_button(self):
        frames = self.run_scenario("touch-screenoff-and-stop-pulse")
        self.assertTrue(any("scr=5" in f and "ir=1" in f for f in frames), frames)
        self.assertTrue(any("scr=5" in f and "ir=0" in f and "starts=1" in f for f in frames), frames)
        self.assertTrue(any(f.startswith("BLACK black=1") for f in frames), frames)
        ui = [f for f in frames if f.startswith("UI ")]
        self.assertIn("scr=3", ui[-1])
        self.assertIn("pause=0", ui[-1])

    def test_setup_stepper_writes_are_debounced_before_saving(self):
        frames = self.run_scenario("debounced-setup-save")
        ui = [f for f in frames if f.startswith("UI ")]
        self.assertIn("main=47", ui[-1])

    def test_volume_levels_scale_pcm_and_play_preview_ticks(self):
        frames = self.run_scenario("volume-preview-and-scaling")
        self.assertEqual(self.cues(frames), "CUES n=3 seq=TTT")

    def test_haptics_trigger_and_minus_undoes_accidental_skip(self):
        frames = self.run_scenario("haptics-and-undo-skip")
        ui = [f for f in frames if f.startswith("UI ")]
        self.assertTrue(any("ph=1/3" in f for f in ui), ui)
        self.assertIn("ph=0/3", ui[-1])
        self.assertEqual(self.cues(frames), "CUES n=2 seq=PT")

    def test_swkbd_adds_edits_deletes_events_and_lr_pages_list(self):
        frames = self.run_scenario("swkbd-edit-and-list-paging")
        ui = [f for f in frames if f.startswith("UI ")]
        self.assertIn("scr=1", ui[0])
        self.assertIn("scr=0", ui[-1])

    def test_touch_hold_repeats_stepper_and_modes_remember_durations(self):
        frames = self.run_scenario("touch-hold-repeat-and-mode-memory")
        ui = [f for f in frames if f.startswith("UI ")]
        # Holding + increments beyond 46, switching to Intervals goes to 30, returning restores >46
        self.assertTrue(any("mode=1 main=30" in f for f in ui), ui)
        self.assertIn("mode=0", ui[-1])
        m = re.search(r"main=(\d+)", ui[-1])
        self.assertIsNotNone(m)
        self.assertGreaterEqual(int(m.group(1)), 48)

    def test_activity_grid_day_detail_manual_entry_and_goals(self):
        frames = self.run_scenario("activity-grid-and-manual-log")
        ui = [f for f in frames if f.startswith("UI ")]
        self.assertTrue(any("scr=2" in f for f in ui), ui)
        self.assertIn("scr=0", ui[-1])
        hashes = [re.search(r"hash=([0-9a-f]+)", f).group(1) for f in ui]
        self.assertGreaterEqual(len(set(hashes)), 8)
