"""Unit tests for workout engine, SD storage, audio synth, build.py, and package.py."""

import ftplib
import io
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest
import zipfile

import build as build_runner
from tools import gen_icon
from tools import package as pkg_tool

ROOT = Path(__file__).resolve().parents[1]


class FakeFTP:
    def __init__(self, fail_connect=False, files=None, fail_rename_src=None):
        self.fail_connect = fail_connect
        self.files = dict(files or {})
        self.fail_rename_src = fail_rename_src
        self.dirs = set()
        self.cwd_path = "/"
        self.closed = False
        self.retr_calls = 0

    def connect(self, ip, port, timeout=10):
        if self.fail_connect:
            raise OSError("connection refused")
        self.ip, self.port, self.timeout = ip, port, timeout

    def login(self):
        return "230 OK"

    def set_pasv(self, val):
        self.pasv = val

    def mkd(self, path):
        self.dirs.add(path)

    def cwd(self, path):
        self.cwd_path = path

    def voidcmd(self, cmd):
        return "200 OK"

    def size(self, name):
        key = f"{self.cwd_path}/{name}"
        if key not in self.files:
            raise ftplib.error_perm("550 not found")
        return len(self.files[key])

    def retrbinary(self, cmd, cb):
        self.retr_calls += 1
        name = cmd.split(" ", 1)[1]
        cb(self.files[f"{self.cwd_path}/{name}"])

    def storbinary(self, cmd, fp):
        name = cmd.split(" ", 1)[1]
        self.files[f"{self.cwd_path}/{name}"] = fp.read()

    def delete(self, name):
        key = f"{self.cwd_path}/{name}"
        if key not in self.files:
            raise ftplib.error_perm("550 not found")
        del self.files[key]

    def rename(self, src, dst):
        if self.fail_rename_src and src == self.fail_rename_src:
            raise ftplib.error_perm("550 simulated rename error")
        src_key = f"{self.cwd_path}/{src}"
        if src_key not in self.files:
            raise ftplib.error_perm("550 not found")
        self.files[f"{self.cwd_path}/{dst}"] = self.files.pop(src_key)

    def quit(self):
        self.closed = True

    def close(self):
        self.closed = True


class BuildAndPackageTests(unittest.TestCase):
    def test_msys_path_conversion_and_validation(self):
        paths = build_runner.msys_to_windows_path("/c/devkitPro")
        self.assertTrue(any(p.as_posix().lower().startswith("c:/devkitpro") for p in paths))
        self.assertEqual(build_runner.validate_ip(" 192.168.1.42 "), "192.168.1.42")
        with self.assertRaises(ValueError):
            build_runner.validate_ip("999.1.1.1")
        self.assertEqual(build_runner.validate_port(5000), 5000)
        with self.assertRaises(ValueError):
            build_runner.validate_port(0)

    def test_ftp_deploy_uploads_then_skips_when_identical(self):
        with tempfile.TemporaryDirectory() as tmp:
            tmp_path = Path(tmp)
            nro = tmp_path / "nxbiketracker.nro"
            nro.write_bytes(b"NRO0payload")
            cfg = tmp_path / ".nxbiketracker_switch.json"
            shared_files = {}

            def factory():
                return FakeFTP(files=shared_files)

            # First deploy uploads new
            status1 = build_runner.run_deploy("192.168.1.25", 5000, local=nro, config_path=cfg,
                                              factory=factory, interactive=False)
            self.assertEqual(status1, "Uploaded (new)")
            self.assertEqual(build_runner.load_switch_config(cfg), {"ip": "192.168.1.25", "port": 5000})

            # Cached SHA-256 + matching remote size skips full RETR download
            server = FakeFTP(files={"/switch/nxbiketracker/nxbiketracker.nro": b"NRO0payload"})
            status2 = build_runner.run_deploy(None, None, local=nro, config_path=cfg,
                                              factory=lambda: server, interactive=False)
            self.assertEqual(status2, "Already up to date")
            self.assertEqual(server.retr_calls, 0)

            # Failed final rename restores the previous .nro from .bak
            broken = FakeFTP(
                files={"/switch/nxbiketracker/nxbiketracker.nro": b"OLD-NRO"},
                fail_rename_src="nxbiketracker.nro.part",
            )
            with self.assertRaises(RuntimeError):
                build_runner.deploy(b"NEW-PAYLOAD", "192.168.1.25", 5000, factory=lambda: broken)
            self.assertEqual(broken.files.get("/switch/nxbiketracker/nxbiketracker.nro"), b"OLD-NRO")

            # Blank IP skips deploy cleanly
            status3 = build_runner.run_deploy("", 5000, local=nro, config_path=cfg,
                                              factory=factory, interactive=False)
            self.assertIsNone(status3)

    def test_package_creates_release_zip(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            (root / "nxbiketracker.nro").write_bytes(b"FAKE-NRO")
            (root / "README.md").write_text("# Readme\n", encoding="utf-8")
            (root / "LICENSE").write_text("MIT\n", encoding="utf-8")
            archive = pkg_tool.create_release_zip("1.0.0", root=root)
            self.assertTrue(archive.is_file())
            with zipfile.ZipFile(archive) as zf:
                names = set(zf.namelist())
                self.assertIn("switch/nxbiketracker/nxbiketracker.nro", names)
                self.assertIn("README.md", names)
                self.assertIn("LICENSE", names)

    def test_generate_icon_produces_valid_256x256_baseline_jpeg(self):
        with tempfile.TemporaryDirectory() as tmp:
            icon = gen_icon.generate_icon(Path(tmp) / "icon.jpg")
            data = icon.read_bytes()
            self.assertTrue(data.startswith(b"\xFF\xD8"))
            self.assertTrue(data.endswith(b"\xFF\xD9"))
            self.assertGreater(len(data), 2000)
            self.assertLess(len(data), 65536)

            # Parse markers and fully Huffman-decode all 3072 MCU blocks to verify bitstream integrity.
            pos = 2
            sof = None
            huff_tables = {}
            scan_start = None
            while pos < len(data) - 2:
                self.assertEqual(data[pos], 0xFF)
                marker = data[pos + 1]
                pos += 2
                length = int.from_bytes(data[pos:pos + 2], "big")
                seg = data[pos + 2:pos + length]
                pos += length
                if marker == 0xC0:
                    prec = seg[0]
                    h = int.from_bytes(seg[1:3], "big")
                    w = int.from_bytes(seg[3:5], "big")
                    ncomp = seg[5]
                    sof = (prec, w, h, ncomp)
                elif marker == 0xC4:
                    tc_th = seg[0]
                    bits = seg[1:17]
                    vals = seg[17:]
                    self.assertEqual(len(vals), sum(bits))
                    dec = {}
                    code = 0
                    idx = 0
                    for blen in range(1, 17):
                        for _ in range(bits[blen - 1]):
                            dec[(blen, code)] = vals[idx]
                            code += 1
                            idx += 1
                        code <<= 1
                    huff_tables[tc_th] = dec
                elif marker == 0xDA:
                    scan_start = pos
                    break
            self.assertEqual(sof, (8, 256, 256, 3))
            self.assertIsNotNone(scan_start)

            # Unstuff scan entropy data and confirm no rogue markers appear before EOI.
            raw = bytearray()
            i = scan_start
            while i < len(data) - 2:
                b = data[i]
                i += 1
                if b == 0xFF:
                    self.assertEqual(data[i], 0x00, f"unstuffed 0xFF at {i - 1}")
                    i += 1
                raw.append(b)

            bit_pos = 0
            total_bits = len(raw) * 8

            def next_bit():
                nonlocal bit_pos
                self.assertLess(bit_pos, total_bits)
                b = (raw[bit_pos >> 3] >> (7 - (bit_pos & 7))) & 1
                bit_pos += 1
                return b

            def decode_sym(dec):
                code = 0
                for blen in range(1, 17):
                    code = (code << 1) | next_bit()
                    if (blen, code) in dec:
                        return dec[(blen, code)]
                self.fail("invalid Huffman code in icon JPEG")

            # 32x32 MCUs x 3 components (4:4:4)
            for _ in range(32 * 32):
                for dc_id, ac_id in ((0x00, 0x10), (0x01, 0x11), (0x01, 0x11)):
                    nb = decode_sym(huff_tables[dc_id])
                    self.assertLessEqual(nb, 11)
                    for _ in range(nb):
                        next_bit()
                    k = 1
                    while k < 64:
                        sym = decode_sym(huff_tables[ac_id])
                        if sym == 0x00:
                            break
                        if sym == 0xF0:
                            k += 16
                            continue
                        run = sym >> 4
                        size = sym & 0x0F
                        k += run + 1
                        self.assertLessEqual(k, 64)
                        for _ in range(size):
                            next_bit()
            self.assertLess(total_bits - bit_pos, 8)


@unittest.skipUnless(shutil.which(os.environ.get("CC", "cc")), "requires host C compiler")
class WorkoutCTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.build = tempfile.TemporaryDirectory(prefix="nxbiketracker-c-tests-")
        cls.addClassCleanup(cls.build.cleanup)

    def compile_and_run(self, name, code, extra_sources):
        directory = Path(self.build.name)
        src = directory / f"{name}.c"
        exe = directory / name
        src.write_text(code, encoding="utf-8")
        cc = os.environ.get("CC", "cc")
        san = ["-fsanitize=address,undefined", "-fno-omit-frame-pointer"] if os.environ.get("NXBIKETRACKER_SANITIZE") == "1" else []
        cmd = [cc, "-std=c11", "-Wall", "-Wextra", "-Werror", *san, "-I" + str(ROOT / "include"), str(src)]
        cmd.extend(str(ROOT / s) for s in extra_sources)
        cmd.extend(["-o", str(exe)])
        subprocess.run(cmd, check=True)
        res = subprocess.run([str(exe)], capture_output=True, text=True, timeout=15)
        self.assertEqual(res.returncode, 0, res.stderr)

    def test_workout_engine_schedule_timer_quests_and_history(self):
        self.compile_and_run(
            "test_workout_core",
            r"""
#include "workout.h"
#include <assert.h>
#include <string.h>

int main(void) {
    WorkoutState w;
    workout_init(&w, 12345u);
    assert(w.settings.mode == WORKOUT_MODE_ZONE2);
    assert(w.settings.main_min == 45);
    assert(w.event_pool.count == 8);

    // Preview formatting
    char prev[192];
    workout_format_preview(&w.settings, prev, sizeof(prev));
    assert(strstr(prev, "Total Ride: 55m") != NULL);
    assert(strstr(prev, "45m Zone 2") != NULL);

    // Intervals schedule rounding & 100-set cap
    w.settings.mode = WORKOUT_MODE_INTERVALS;
    w.settings.main_min = 12;
    w.settings.slow_half_min = 4; // 2m
    w.settings.fast_half_min = 6; // 3m -> 5m per set -> 3 sets (15m)
    workout_format_preview(&w.settings, prev, sizeof(prev));
    assert(strstr(prev, "3 sets") != NULL);
    assert(strstr(prev, "rounded to full sets") != NULL);

    WorkoutPreview wp;
    workout_compute_preview(&w.settings, &wp);
    assert(wp.sets == 3 && wp.rounded && !wp.capped);
    assert(strstr(wp.headline, "(rounded)") != NULL);

    // 100-set cap is labeled separately from rounding
    WorkoutSettings capped_s = w.settings;
    capped_s.main_min = 360;
    capped_s.slow_half_min = 1;
    capped_s.fast_half_min = 1;
    workout_compute_preview(&capped_s, &wp);
    assert(wp.sets == WORKOUT_MAX_SETS && wp.capped && !wp.rounded);
    assert(strstr(wp.headline, "(max 100)") != NULL);
    workout_format_preview(&capped_s, prev, sizeof(prev));
    assert(strstr(prev, "capped at 100 sets") != NULL);

    WorkoutPhase phases[WORKOUT_MAX_PHASES];
    uint16_t pcount = 0, sets = 0;
    uint64_t total_ms = 0;
    assert(workout_build_schedule(&w.settings, phases, WORKOUT_MAX_PHASES, &pcount, &sets, &total_ms));
    assert(sets == 3 && pcount == 8); // warmup + 3*(slow+fast) + cooldown
    assert(total_ms == 25ULL * 60000ULL);

    // Duration parser for side-quests (ranges, decimals, compounds, singular units)
    uint32_t secs = 0;
    bool detected = false;
    workout_parse_quest_duration("Forearm Plank - 30-45 sec", &secs, &detected);
    assert(detected && secs == 30);
    workout_parse_quest_duration("Chest Stretch - 45 sec", &secs, &detected);
    assert(detected && secs == 45);
    workout_parse_quest_duration("Hold squat - 2 min", &secs, &detected);
    assert(detected && secs == 120);
    workout_parse_quest_duration("Plank - 1.5 min", &secs, &detected);
    assert(detected && secs == 90);
    workout_parse_quest_duration("Stretch - 0.5 minutes", &secs, &detected);
    assert(detected && secs == 30);
    workout_parse_quest_duration("Plank - 1.5-2 min", &secs, &detected);
    assert(detected && secs == 90);
    workout_parse_quest_duration("Wall Sit - 1m 30s", &secs, &detected);
    assert(detected && secs == 90);
    workout_parse_quest_duration("Wall Sit - 1 min 30 sec", &secs, &detected);
    assert(detected && secs == 90);
    workout_parse_quest_duration("Hold - 1 minute", &secs, &detected);
    assert(detected && secs == 60);
    workout_parse_quest_duration("Hold - 45 second stretch", &secs, &detected);
    assert(detected && secs == 45);
    workout_parse_quest_duration("Dumbbell Curls - 2.5kg each arm", &secs, &detected);
    assert(!detected && secs == 30);
    workout_parse_quest_duration("Pushups - 2 sets of 10 reps", &secs, &detected);
    assert(!detected && secs == 30);

    // Duration string formatting
    char dstr[24];
    workout_format_duration(95, false, dstr, sizeof(dstr));
    assert(strcmp(dstr, "01:35") == 0);
    workout_format_duration(3661, false, dstr, sizeof(dstr));
    assert(strcmp(dstr, "01:01:01") == 0);
    workout_format_duration(95, true, dstr, sizeof(dstr));
    assert(strcmp(dstr, "00:01:35") == 0);

    // Auto-trigger side-quest during Zone 2 & no back-to-back repeat
    workout_settings_defaults(&w.settings);
    w.settings.warmup_half_min = 0;
    w.settings.cooldown_half_min = 0;
    w.settings.main_min = 30;
    w.settings.event_freq = EVENT_FREQ_FREQUENT; // 7-10m
    assert(workout_start(&w, 0));
    workout_tick(&w, 11ULL * 60000ULL, 1000000ULL);
    assert(w.is_event_active);
    assert(workout_take_cue(&w) == WORKOUT_CUE_EVENT_CHIME);
    char first_evt[WORKOUT_EVENT_TEXT_MAX];
    strcpy(first_evt, w.current_event_text);
    workout_reroll_event(&w, 11ULL * 60000ULL + 100ULL);
    assert(strcmp(first_evt, w.current_event_text) != 0);
    assert(workout_take_cue(&w) == WORKOUT_CUE_SOFT_TICK);
    // Quest mini-timer emits 3-2-1 soft countdown ticks and event chime at 0
    workout_quest_timer_set_secs(&w, 5u, false);
    workout_quest_timer_toggle(&w, 11ULL * 60000ULL + 200ULL);
    workout_tick(&w, 11ULL * 60000ULL + 2500ULL, 1000000ULL); // 2.7s left -> 3s tick
    assert(workout_take_cue(&w) == WORKOUT_CUE_SOFT_TICK);
    workout_tick(&w, 11ULL * 60000ULL + 3500ULL, 1000000ULL); // 1.7s left -> 2s tick
    assert(workout_take_cue(&w) == WORKOUT_CUE_SOFT_TICK);
    workout_tick(&w, 11ULL * 60000ULL + 4500ULL, 1000000ULL); // 0.7s left -> 1s tick
    assert(workout_take_cue(&w) == WORKOUT_CUE_SOFT_TICK);
    workout_tick(&w, 11ULL * 60000ULL + 5500ULL, 1000000ULL); // 0s left -> chime
    assert(workout_take_cue(&w) == WORKOUT_CUE_EVENT_CHIME);
    assert(!w.quest_timer.is_running && w.quest_timer.remaining_ms == 0u);
    workout_close_event(&w, true, 11ULL * 60000ULL + 5600ULL);
    assert(!w.is_event_active && w.completed_event_count == 1);

    // Interrupted ride save records active rides >= 5s and ignores < 5s
    workout_save_interrupted(&w, 1000100ULL);
    assert(!w.is_running && w.history.count == 1 && !w.history.items[0].completed_naturally);
    assert(workout_start(&w, 0));
    workout_tick(&w, 2000ULL, 1000200ULL);
    workout_save_interrupted(&w, 1000200ULL);
    assert(!w.is_running && w.history.count == 1);

    // Per-mode remembered durations
    WorkoutSettings ms;
    workout_settings_defaults(&ms);
    ms.main_min = 65;
    workout_set_mode(&ms, WORKOUT_MODE_INTERVALS);
    assert(ms.mode == WORKOUT_MODE_INTERVALS && ms.main_min == 30);
    ms.main_min = 25;
    workout_set_mode(&ms, WORKOUT_MODE_ZONE2);
    assert(ms.mode == WORKOUT_MODE_ZONE2 && ms.main_min == 65);
    workout_set_mode(&ms, WORKOUT_MODE_INTERVALS);
    assert(ms.main_min == 25);

    // Remaining ride time & Undo Skip window
    workout_settings_defaults(&w.settings);
    assert(workout_start(&w, 1000));
    assert(workout_remaining_ms(&w) == 55ULL * 60000ULL);
    workout_tick(&w, 61000, 2000000ULL); // 1m into 5m warmup
    assert(workout_remaining_ms(&w) == 54ULL * 60000ULL);
    workout_skip_phase(&w, 61000, 2000000ULL);
    assert(w.phase_index == 1 && w.can_undo_skip);
    assert(workout_undo_skip(&w, 65000));
    assert(w.phase_index == 0 && w.phase_remaining_ms == 4ULL * 60000ULL && !w.can_undo_skip);
    workout_skip_phase(&w, 65000, 2000000ULL);
    workout_tick(&w, 74000, 2000009ULL); // >8s expires undo
    assert(!w.can_undo_skip && !workout_undo_skip(&w, 74000));

    // Skip phase confirmation requires 2 presses within 4s
    assert(!workout_request_skip(&w, 75000, 2000010ULL));
    assert(w.skip_confirm_pending && w.phase_index == 1);
    workout_tick(&w, 80000, 2000015ULL); // >4s expires skip confirm
    assert(!w.skip_confirm_pending && w.phase_index == 1);
    assert(!workout_request_skip(&w, 80000, 2000015ULL));
    assert(w.skip_confirm_pending);
    assert(workout_request_skip(&w, 81000, 2000016ULL));
    assert(!w.skip_confirm_pending && w.phase_index == 2);

    // Weekly stats filter out > 7 days and guard invalid RTC (0)
    w.history.count = 2;
    w.history.items[0] = (RideHistoryItem){.timestamp_sec = 2000000ULL, .active_sec = 1800, .completed_naturally = true};
    w.history.items[1] = (RideHistoryItem){.timestamp_sec = 100000ULL, .active_sec = 3600, .completed_naturally = true};
    uint32_t rides = 0, mins = 0;
    workout_weekly_stats(&w.history, 2000010ULL, &rides, &mins);
    assert(rides == 1 && mins == 30);
    workout_weekly_stats(&w.history, 0ULL, &rides, &mins);
    assert(rides == 0 && mins == 0);
    return 0;
}
""",
            ["source/workout.c", "source/calories.c"],
        )

    def test_storage_roundtrip_and_utf8_normalization(self):
        self.compile_and_run(
            "test_storage",
            r"""
#include "storage.h"
#include <assert.h>
#include <string.h>

int main(void) {
    WorkoutSettings s, out_s;
    workout_settings_defaults(&s);
    s.mode = WORKOUT_MODE_INTERVALS;
    s.main_min = 60;
    s.slow_half_min = 5;
    s.fast_half_min = 7;
    s.warmup_half_min = 6;
    s.cooldown_half_min = 8;
    s.events_enabled = false;
    s.event_freq = EVENT_FREQ_FREQUENT;
    s.sound_enabled = false;
    s.sound_volume = SOUND_VOL_LOW;

    uint8_t sbuf[STORAGE_SETTINGS_BUF_SIZE];
    size_t ssz = 0;
    assert(storage_settings_serialize(&s, sbuf, sizeof(sbuf), &ssz));
    assert(storage_settings_deserialize(&out_s, sbuf, ssz));
    assert(out_s.mode == s.mode && out_s.main_min == 60 && out_s.slow_half_min == 5);
    assert(out_s.fast_half_min == 7 && out_s.warmup_half_min == 6 && out_s.cooldown_half_min == 8);
    assert(!out_s.events_enabled && out_s.event_freq == EVENT_FREQ_FREQUENT);
    assert(!out_s.sound_enabled && out_s.sound_volume == SOUND_VOL_LOW);

    // Old settings without sound_volume default cleanly to High
    const char *legacy_s = "version=1\nsound_enabled=1\n";
    assert(storage_settings_deserialize(&out_s, (const uint8_t *)legacy_s, strlen(legacy_s)));
    assert(out_s.sound_enabled && out_s.sound_volume == SOUND_VOL_HIGH);

    const char *bad_s = "version=1\nmain_min=999\n";
    assert(!storage_settings_deserialize(&out_s, (const uint8_t *)bad_s, strlen(bad_s)));
    const char *bad_vol = "version=1\nsound_volume=9\n";
    assert(!storage_settings_deserialize(&out_s, (const uint8_t *)bad_vol, strlen(bad_vol)));

    // Comments, UTF-8 BOM, and whitespace around '=' in settings.ini
    const char *friendly_s = "\xEF\xBB\xBF# Custom settings\n  version = 1 \n; comment\n main_min = 50 \n haptics_enabled = 0 \n zone2_main_min = 50 \n intervals_main_min = 25 \n";
    assert(storage_settings_deserialize(&out_s, (const uint8_t *)friendly_s, strlen(friendly_s)));
    assert(out_s.main_min == 50 && !out_s.haptics_enabled && out_s.intervals_main_min == 25);

    // UTF-8 BOM, comments, dashes, and Latin/Turkish transliteration in events.txt
    const char *utf8_ev = "\xEF\xBB\xBF# Commented out quest\nPlank \xE2\x80\x94 30\xE2\x80\x93" "45 sec\n\n  \xC5\x9E\xC4\xB1nav & \xC3\x9C" "bungen 2\xC3\x97" "10  \n";
    EventList ev;
    assert(storage_events_deserialize(&ev, (const uint8_t *)utf8_ev, strlen(utf8_ev)));
    assert(ev.count == 2);
    assert(strcmp(ev.items[0], "Plank - 30-45 sec") == 0);
    assert(strcmp(ev.items[1], "Sinav & Ubungen 2x10") == 0);

    // History roundtrip with lifetime stats (including >50 lifetime rides)
    RideHistory h = {.count = 2, .lifetime = {.total_rides = 75, .total_active_sec = 99999, .total_quests = 40, .total_kcal_tenths = 12345}};
    h.items[0] = (RideHistoryItem){1700000100ULL, WORKOUT_MODE_ZONE2, 2700, true, 3, {0}};
    h.items[1] = (RideHistoryItem){1700000000ULL, WORKOUT_MODE_INTERVALS, 915, false, 1, {0}};
    uint8_t hbuf[STORAGE_HISTORY_BUF_SIZE];
    size_t hsz = 0;
    assert(storage_history_serialize(&h, hbuf, sizeof(hbuf), &hsz));
    RideHistory out_h;
    assert(storage_history_deserialize(&out_h, hbuf, hsz));
    assert(out_h.count == 2);
    assert(out_h.lifetime.total_rides == 75 && out_h.lifetime.total_active_sec == 99999);
    assert(out_h.items[0].active_sec == 2700 && out_h.items[0].quests_completed == 3 && out_h.items[0].completed_naturally);
    assert(out_h.items[1].mode == WORKOUT_MODE_INTERVALS && !out_h.items[1].completed_naturally);

    // Legacy history without # lifetime= reconstructs totals from rows
    const char *legacy_h = "version=1\n1700000100,0,1200,1,2\n1700000000,1,600,0,1\n";
    assert(storage_history_deserialize(&out_h, (const uint8_t *)legacy_h, strlen(legacy_h)));
    assert(out_h.lifetime.total_rides == 2 && out_h.lifetime.total_active_sec == 1800 && out_h.lifetime.total_quests == 3);

    // Daily goals in settings.ini roundtrip & legacy fallback
    s.daily_time_goal_min = 60;
    s.daily_kcal_goal = 450;
    assert(storage_settings_serialize(&s, sbuf, sizeof(sbuf), &ssz));
    assert(storage_settings_deserialize(&out_s, sbuf, ssz));
    assert(out_s.daily_time_goal_min == 60 && out_s.daily_kcal_goal == 450);
    assert(storage_settings_deserialize(&out_s, (const uint8_t *)legacy_s, strlen(legacy_s)));
    assert(out_s.daily_time_goal_min == 45 && out_s.daily_kcal_goal == 300);

    // Activity CSV roundtrip & invalid row resilience
    ActivityLog alog, out_alog;
    activity_log_init(&alog);
    ActivityDate d1 = {2025, 10, 8}, d2 = {2025, 10, 9};
    assert(activity_add_entry(&alog, d1, ACTIVITY_MODE_ZONE2, 45, 3250, &d2, NULL) == ACTIVITY_OK);
    assert(activity_add_entry(&alog, d2, ACTIVITY_MODE_OTHER, 30, 2100, &d2, NULL) == ACTIVITY_OK);
    uint8_t abuf[STORAGE_ACTIVITY_BUF_SIZE];
    size_t asz = 0;
    assert(storage_activity_serialize(&alog, abuf, sizeof(abuf), &asz));
    assert(storage_activity_deserialize(&out_alog, abuf, asz));
    assert(out_alog.count == 2 && out_alog.next_id == 3);
    assert(out_alog.items[0].date.day == 8 && out_alog.items[0].duration_min == 45 && out_alog.items[0].kcal_tenths == 3250);
    assert(out_alog.items[1].mode == ACTIVITY_MODE_OTHER && out_alog.items[1].duration_min == 30);
    const char *bad_act = "version=2\n1,2025-10-08,0,45,3000\n";
    assert(!storage_activity_deserialize(&out_alog, (const uint8_t *)bad_act, strlen(bad_act)));
    return 0;
}
""",
            ["source/activity.c", "source/workout.c", "source/storage.c", "source/calories.c"],
        )

    def test_activity_dates_grid_aggregation_and_crud(self):
        self.compile_and_run(
            "test_activity",
            r"""
#include "activity.h"
#include <assert.h>
#include <string.h>

int main(void) {
    // Civil date roundtrips, leap years, and weekday alignment
    assert(activity_days_in_month(2024, 2) == 29);
    assert(activity_days_in_month(2025, 2) == 28);
    assert(activity_days_in_month(2000, 2) == 29);
    assert(activity_days_in_month(1900, 2) == 28);
    assert(activity_date_valid((ActivityDate){2024, 2, 29}));
    assert(!activity_date_valid((ActivityDate){2025, 2, 29}));
    assert(activity_date_to_days((ActivityDate){1970, 1, 1}) == 0);
    assert(activity_day_of_week((ActivityDate){1970, 1, 1}) == 3); // Thu

    ActivityDate test_dates[] = {
        {1970, 1, 1}, {2000, 2, 29}, {2024, 2, 29}, {2025, 10, 9}, {2025, 12, 31}, {2030, 1, 1}
    };
    for (size_t i = 0; i < sizeof(test_dates) / sizeof(test_dates[0]); i++) {
        ActivityDate rt = activity_date_from_days(activity_date_to_days(test_dates[i]));
        assert(activity_date_compare(rt, test_dates[i]) == 0);
    }

    // 16-week GitHub grid geometry (Monday start, ends on Sunday >= month end)
    ActivityDate gs = activity_grid_start(2025, 10);
    assert(activity_day_of_week(gs) == 0); // Monday
    ActivityDate ge = activity_date_add_days(gs, ACTIVITY_GRID_DAYS - 1);
    assert(activity_day_of_week(ge) == 6); // Sunday
    assert(activity_date_compare(ge, (ActivityDate){2025, 10, 31}) >= 0);
    assert(activity_month_rows(2025, 10) == 5);
    assert(activity_first_month_col(gs, 2025, 10) >= 10 && activity_first_month_col(gs, 2025, 10) < ACTIVITY_GRID_WEEKS);

    // CRUD validation, future-date blocking, update, delete
    ActivityLog log;
    activity_log_init(&log);
    ActivityDate today = {2025, 10, 9};
    ActivityDate tomorrow = {2025, 10, 10};
    assert(activity_add_entry(&log, tomorrow, ACTIVITY_MODE_ZONE2, 30, 2000, &today, NULL) == ACTIVITY_ERR_FUTURE_DATE);
    assert(activity_add_entry(&log, today, ACTIVITY_MODE_ZONE2, 0, 2000, &today, NULL) == ACTIVITY_ERR_INVALID_DURATION);
    assert(activity_add_entry(&log, today, ACTIVITY_MODE_ZONE2, 30, 99999, &today, NULL) == ACTIVITY_ERR_INVALID_KCAL);

    uint32_t id1 = 0, id2 = 0;
    assert(activity_add_entry(&log, today, ACTIVITY_MODE_ZONE2, 20, 1400, &today, &id1) == ACTIVITY_OK);
    assert(activity_add_entry(&log, today, ACTIVITY_MODE_INTERVALS, 30, 2200, &today, &id2) == ACTIVITY_OK);
    assert(log.count == 2 && id1 == 1 && id2 == 2);

    // Intensity tiers & combined ride + manual aggregation
    assert(activity_intensity_level(0, 2700) == 0);
    assert(activity_intensity_level(600, 2700) == 1);
    assert(activity_intensity_level(1800, 2700) == 2);
    assert(activity_intensity_level(2700, 2700) == 3);

    RideHistory hist;
    memset(&hist, 0, sizeof(hist));
    ActivityDayRecord rec;
    activity_resolve_day(today, &hist, &log, 45, 300, &rec);
    assert(rec.total_sec == 3000 && rec.total_kcal_tenths == 3600);
    assert(rec.manual_count == 2 && rec.time_goal_met && rec.kcal_goal_met);
    assert(rec.time_level == 3 && rec.kcal_level == 3);

    // Update & Delete
    assert(activity_update_entry(&log, id1, today, ACTIVITY_MODE_OTHER, 10, 500, &today) == ACTIVITY_OK);
    activity_resolve_day(today, &hist, &log, 45, 300, &rec);
    assert(rec.total_sec == 2400 && rec.total_kcal_tenths == 2700);
    assert(rec.time_level == 2 && rec.kcal_level == 2 && !rec.time_goal_met);
    assert(activity_delete_entry(&log, id2));
    assert(log.count == 1 && !activity_delete_entry(&log, 999));

    // Monthly summary
    ActivityMonthSummary ms;
    activity_resolve_month(2025, 10, &hist, &log, 45, 300, &ms);
    assert(ms.active_days == 1 && ms.total_sec == 600 && ms.total_kcal_tenths == 500);
    return 0;
}
""",
            ["source/activity.c"],
        )

    def test_sound_synth_renders_all_cues_cleanly(self):
        self.compile_and_run(
            "test_sound_synth",
            r"""
#include "sound_synth.h"
#include <assert.h>
#include <string.h>

static int16_t a[SOUND_SYNTH_MAX_FRAMES], b[SOUND_SYNTH_MAX_FRAMES];

static int peak_of(const int16_t *s, size_t n) {
    int best = 0;
    for (size_t i = 0; i < n; i++) {
        int v = s[i] < 0 ? -(int)s[i] : (int)s[i];
        if (v > best) best = v;
    }
    return best;
}

int main(void) {
    assert(sound_synth_frames(WORKOUT_CUE_NONE) == 0);
    assert(sound_synth_frames(WORKOUT_CUE_COUNT) == 0);
    assert(sound_synth_render(WORKOUT_CUE_NONE, a, SOUND_SYNTH_MAX_FRAMES) == 0);
    assert(sound_synth_render(WORKOUT_CUE_DING, NULL, SOUND_SYNTH_MAX_FRAMES) == 0);
    assert(sound_synth_render(WORKOUT_CUE_DING, a, 0) == 0);

    for (int cue = WORKOUT_CUE_NONE + 1; cue < WORKOUT_CUE_COUNT; cue++) {
        size_t expected = sound_synth_frames((WorkoutCue)cue);
        assert(expected > 0 && expected <= SOUND_SYNTH_MAX_FRAMES);
        size_t n1 = sound_synth_render((WorkoutCue)cue, a, SOUND_SYNTH_MAX_FRAMES);
        size_t n2 = sound_synth_render((WorkoutCue)cue, b, SOUND_SYNTH_MAX_FRAMES);
        assert(n1 == expected && n2 == expected);
        assert(memcmp(a, b, n1 * sizeof(a[0])) == 0);
        assert(a[0] == 0 && a[n1 - 1] == 0);
        int p = peak_of(a, n1);
        assert(p >= 10800 && p <= 11200);
    }
    return 0;
}
""",
            ["source/sound_synth.c"],
        )

    def test_vector_font_renders_smooth_antialiased_glyphs(self):
        self.compile_and_run(
            "test_ui_font_aa",
            r"""
#include "ui_font_aa.h"
#include <assert.h>
#include <string.h>

static uint32_t fb[320 * 180];

int main(void) {
    ui_font_cache_reset();
    UiSurface dst = {.fb = fb, .w = 320, .h = 180, .stride = 320};
    for (int i = 0; i < 320 * 180; i++) fb[i] = 0xFF000000u;

    // Proportional metrics: narrow 'i' must be strictly narrower than wide 'W'.
    int wi = ui_font_measure("i", 24, UI_FONT_REGULAR, false);
    int ww = ui_font_measure("W", 24, UI_FONT_REGULAR, false);
    assert(wi > 0 && ww > wi);

    // Tabular digits must all share identical advance width.
    int w0 = ui_font_measure("0", 60, UI_FONT_BOLD, true);
    int w1 = ui_font_measure("1", 60, UI_FONT_BOLD, true);
    int w8 = ui_font_measure("8", 60, UI_FONT_BOLD, true);
    assert(w0 == w1 && w1 == w8 && w0 > 20);

    // Large curved digits must produce smooth intermediate anti-aliased edge pixels.
    ui_font_draw_centered(&dst, 160, 12, "05:00", 140, UI_FONT_BOLD, (UiRgb){255, 255, 255}, 255, true);
    unsigned solid = 0, antialiased = 0;
    for (int i = 0; i < 320 * 180; i++) {
        uint8_t r = (uint8_t)(fb[i] & 0xFFu);
        if (r == 255u) solid++;
        else if (r > 10u && r < 245u) antialiased++;
    }
    assert(solid > 500);
    assert(antialiased > 200);

    // Every printable ASCII character 33..126 must draw pixels without crashing.
    char one[2] = {0, 0};
    for (int ch = 33; ch <= 126; ch++) {
        for (int i = 0; i < 320 * 40; i++) fb[i] = 0xFF000000u;
        one[0] = (char)ch;
        ui_font_draw(&dst, 8, 4, one, 24, UI_FONT_SEMIBOLD, (UiRgb){255, 255, 255}, 255, 0, false);
        unsigned lit = 0;
        for (int i = 0; i < 320 * 40; i++) {
            if ((fb[i] & 0xFFu) > 0u) lit++;
        }
        assert(lit > 0);
    }

    // Exercise generational dual-bank cache eviction (>400 unique entries) without corrupting hot glyphs
    const int sizes[] = {16, 18, 20, 22, 26, 30, 36, 44};
    for (int si = 0; si < 8; si++) {
        for (int ch = 48; ch <= 110; ch++) {
            one[0] = (char)ch;
            ui_font_draw(&dst, 8, 4, one, sizes[si], (UiFontWeight)(si % 3), (UiRgb){255, 255, 255}, 255, 0, false);
        }
    }
    for (int i = 0; i < 320 * 180; i++) fb[i] = 0xFF000000u;
    ui_font_draw(&dst, 8, 8, "05:00", 44, UI_FONT_BOLD, (UiRgb){255, 255, 255}, 255, 0, true);
    unsigned after_flip = 0;
    for (int i = 0; i < 320 * 180; i++) if ((fb[i] & 0xFFu) > 0u) after_flip++;
    assert(after_flip > 150);

    // Wrapped ellipsis must respect max_w strictly
    for (int i = 0; i < 320 * 180; i++) fb[i] = 0xFF000000u;
    const char *long_str = "VeryLongUnbrokenExerciseDescriptionThatMustBeClippedWithEllipsisInsideMaxWidthBoundsWithoutOverflowingTheRightEdgeOfTheContainer";
    ui_font_draw_wrapped(&dst, 10, 10, 140, 2, 24, long_str, 18, UI_FONT_REGULAR, (UiRgb){255, 255, 255}, 255, false);
    for (int y = 0; y < 180; y++)
        for (int x = 158; x < 320; x++) assert((fb[y * 320 + x] & 0xFFu) == 0u);
    return 0;
}
""",
            ["source/ui_font_aa.c"],
        )
