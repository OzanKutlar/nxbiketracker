# Zone 2 Bike Timer (`nxbiketracker`)

A native Nintendo Switch homebrew (`.nro`) stationary bike timer built for steady Zone 2 aerobic cardio, interval training, and knee-safe side-quests.

## Features

- **Zone 2 Steady & Intervals Modes**: Configure main duration (`30m` / `45m` / `60m` / `90m` presets or custom `1-360m`), Easy/Brisk intervals (`0.5-60m`), Warm-up (`0-30m`), and Cooldown (`0-30m`) with live total ride preview.
- **Random Side-Quests + Built-in Mini-Timer**: Automatically pauses the bike timer during main workout phases (`Light` 15-20m, `Balanced` 10-15m, or `Frequent` 7-10m) with a shuffled non-repeating deck, auto-detected duration mini-timer (`30s` / `45s` / `60s` presets), Reroll, and Skip.
- **Synthesized Audio Cues (`audout`)**: Pure-C 48 kHz synthesized countdown beeps (5-1s), phase-change chimes, side-quest alerts, and ride-complete fanfare with automatic idle power-down.
- **1280x720 Framebuffer UI**: Full Joy-Con/Pro Controller and touchscreen support, segmented color-coded progress bar, giant high-contrast countdown readable from an exercise bike, battery indicator, and optional `X` Screen Off mode.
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
- **Touchscreen**: Tap any tab, preset, stepper, toggle, or button
- **+ (Plus)**: Exit to hbmenu

### Active Ride Screen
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
python build.py --no-package
```

Build and deploy directly to a Switch running an anonymous FTP server:

```bash
python build.py --switch-ip 192.168.1.50
```
