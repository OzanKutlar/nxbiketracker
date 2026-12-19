# Zone 2 Bike Timer (`nxbiketracker`)

A native Nintendo Switch homebrew (`.nro`) stationary bike timer built for steady Zone 2 aerobic cardio, interval training, and knee-safe side-quests.

## Features

- **Zone 2 Steady & Intervals Modes**: Configure main duration (`30m` / `45m` / `60m` / `90m` presets or custom `1-360m`), Easy/Brisk intervals (`0.5-60m`), Warm-up (`0-30m`), and Cooldown (`0-30m`) with live total ride preview.
- **Random Side-Quests + Built-in Mini-Timer**: Automatically pauses the bike timer during main workout phases (`Light` 15-20m, `Balanced` 10-15m, or `Frequent` 7-10m) with a shuffled non-repeating deck, auto-detected duration mini-timer (`30s` / `45s` / `60s` presets), Reroll, and Skip.
- **Heartbeat** lets you test the right Joy-Con IR camera from Setup, then opt into one-minute pulse checks and estimated calorie totals during a ride.
- **Synthesized Audio Cues (`audout`)**: Pure-C 48 kHz synthesized countdown beeps (5-1s), phase-change chimes, side-quest alerts, and ride-complete fanfare with automatic idle power-down.
- **1280x720 display** with a centered phase countdown, a color-coded progress bar, the upcoming stage, a battery indicator and optional screen-off mode. Phase colors fade over half a second. Timers and controls respond independently of the transitions.
- **SD Card Persistence**: Atomic writes with backups under `sdmc:/switch/nxbiketracker/`:
  - `settings.ini` — remembers your workout configuration and sound setting
  - `events.txt` — plain text list of custom side-quests (one per line)
  - `history.csv` — last 50 completed rides with rolling 7-day active minutes
- **Auto-Sleep Protection**: Keeps the Switch screen awake while a ride is active and restores auto-sleep and backlight automatically on completion or exit.

## Controls

### Setup Screen
- **D-Pad / Stick Up & Down**: Navigate options
- **D-Pad / Stick Left & Right**: Adjust values / toggle options / choose preset
- **A**: Activate / toggle / open sub-view / start ride when on `START RIDE`
- **L / R**: Switch between `Zone 2 Steady` and `Intervals`
- **ZR**: Quick Start Ride
- Tap a tab, preset, stepper, checkbox or button on the touchscreen. Easy and Brisk durations appear in Intervals mode.
- Swipe vertically or press Up/Down to scroll through events, saved rides and completed side-quests. The blue scroll indicator shows your place.
- **+ (Plus)**: Exit to hbmenu

### Heartbeat

Select **Heartbeat** below **Recent Rides** in Setup. You can test without a profile or an active workout.

1. Press **A** or tap **Start test**. The app checks handheld mode first, then player slots 1 through 8 for a Joy-Con pair or right Joy-Con. Menu controls still use handheld or player one.
2. Rest the pad of your thumb lightly over the dark window on the bottom of the right Joy-Con. Keep it still. Press **X** or tap **Close-up test** to start directly with reduced exposure if the line stays flat when covered.
3. **Moments** reads brightness statistics. A missing, constant, very bright or slow stream can trigger a switch to **Image**. Image mode averages 20 by 15 pixels in memory. It tries different exposure settings if the view is too bright or dark. The label shows **normal**, **close** or **dim**. If a custom setting is rejected, the app retries with the default settings.
4. In Image mode, each square in the light map represents six pixels. Amber squares are very bright. **Near white** shows the share of individual pixels at or above 250 out of 255. If most squares are amber, ease pressure and move your thumb slightly. For a dark image, center your thumb on the window. Watch for a change in IR level when lifting and replacing it.
5. The graph shows up to four seconds of filtered IR variation and needs about a second of usable input to start. A moving line can come from light or motion. BPM requires a repeating pattern. Hold still for up to 15 seconds after the exposure settles. A new camera mode or exposure clears the sample window, with a 25-second limit for the whole scan.
6. If the test fails, note the controller, mode, IR level, frames per second, near-white percentage and any error code. A frame count stuck at zero indicates a camera startup problem. Press **A** or **X** to retry or **B** to leave. Test readings are discarded.

Use Up/Down to select a setting and Left/Right or the touchscreen buttons to change it. **Check every minute** is off by default. Choose a formula, age in years and weight in kg to enable calorie estimates. The first adjustment of a blank number shows 30 years or 70 kg as an editable starting point. Verify your entries. Without all three values the app can still track BPM. Changes save on leaving the screen.

**During a ride** the first check starts with the timer, followed by a prompt at each multiple of 60 active seconds. Cover the IR window when prompted. The timer keeps running. Tap the bottom strip or press **ZL** to skip an active check or start a new one. Manual checks do not move the minute marks. Pauses and side-quests stop a scan and freeze active time. A scheduled check wakes a dark screen. Sound follows the existing sound setting.

A valid pulse sets the estimated rate going forward. No calories are counted before the first reading or more than two active minutes after the last valid one. The summary shows how much ride time was covered. Average BPM is the mean of successful checks. The profile is stored in plain text in `settings.ini`. History version 2 adds tenths of a kcal, covered seconds, average and peak BPM, and number of checks. Existing version 1 rides are read with no pulse data. Older builds cannot read the new history format. No camera images or pulse traces are written to disk.

**Limitations.** This experimental optical estimate can mistake rhythmic motion or lighting changes for a pulse. Compare against an independent monitor before relying on the readings. This is not a medical device. Total exercise kcal use [Keytel et al., 2005](https://pubmed.ncbi.nlm.nih.gov/15966347/), Table V, without a fitness measurement. Height is not an input. The study included regular exercisers aged 18-45 and weighing 47-120 kg. Results outside that group are extrapolations.

### Active Ride Screen
- **ZL** or tap the pulse strip to skip or repeat a check when monitoring is enabled.
- **A**: Pause / Resume
- **R**: Skip Phase (`Finish Phase` on final stage)
- **Y**: Trigger Side-Quest Now
- **L**: Toggle Sound On/Off
- **B**: End Ride (press twice within 4 seconds to confirm)
- **X**: Screen Off (any button, touch, phase change, or side-quest wakes it)
- **+ (Plus)**: Exit

### Side-Quest Overlay
- **A**: Done — Resume Ride
- **Y**: Start / Pause / Restart Side-Quest Mini-Timer
- **X**: Reset Side-Quest Mini-Timer
- **Left / Right**: Cycle Mini-Timer Presets (`30s` / `45s` / `60s`)
- **R**: Reroll Side-Quest
- **B**: Skip Side-Quest

## Building, Testing & Deploying

Run host unit tests (no Switch SDK required):

```bash
python build.py --tests-only
```

Build `nxbiketracker.nro` (requires devkitPro with `switch-dev` / `libnx`):

```bash
python build.py --no-package --switch-ip ""
```

The empty IP skips deployment. On hardware, compare several tests against a separate monitor, try removing the finger and disconnecting the controller, and confirm that a paused ride resumes on the same active-minute schedule. The host suite uses simulated camera data only.

Build and deploy directly to a Switch running an anonymous FTP server:

```bash
python build.py --switch-ip 192.168.1.50
```
