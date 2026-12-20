# Zone 2 Bike Timer (`nxbiketracker`)

A native Nintendo Switch homebrew (`.nro`) stationary bike timer built for steady Zone 2 aerobic cardio, interval training, and knee-safe side-quests.

## Today, Ride, Calendar, Progress and Profile

Use **L / R** to move between tabs. On a right Joy-Con use **R** to cycle forward and **B** to return to Today. The stick works in place of the directional pad. The touch screen also works on the tabs.

- **Today** shows active time, estimated energy and this week's activity. **A** starts the highlighted action. **ZR** starts the saved workout, using today's planned main minutes if set. **X** opens today's journal and prefills the most recent weight or profile value for review. **Y** plans tomorrow. Select Ride history to see recent rides, effort and mood.
- **Ride** contains workout setup. Choose the top row to change between steady riding and intervals. Quick start uses that tab's current settings. Starting a planned ride updates the main duration for that mode.
- **Calendar** uses Left / Right for one day and Up / Down for a week. **X / Y** changes months. Press **A** for a dated entry and **ZR** for activity details and manual exercise. Green bars show progress toward your time goal. Blue bars compare weight within the displayed month. A check means a completed ride or manual entry, a gold spark marks a new longest ride, an outlined circle marks rest, and a clock marks a planned session.
- **Day editor** uses Up / Down to select a row and Left / Right to adjust. Hold to repeat. Weight is optional and logged once per date in tenths of a kilogram from 30 to 300 kg. When no earlier value is available the first adjustment offers 70 kg as an editable starting value. Confirm your own value before saving. Future dates allow planning and notes only. **A** opens the note keyboard or toggles rest on those rows. **X** clears weight, minutes or a note. **ZR** saves the entire entry from any row. **B** cancels.
- **Progress** uses Up / Down or A to switch reports. Left / Right changes the weight chart range (7, 30, 90 days or all time), month or year. Daily points represent weigh-ins. The rolling mean uses only recorded weights in the trailing seven calendar days. Weeks start Monday. The month view compares its first and last weigh-ins. The consistency map shows one calendar year.
- **Profile** holds pulse configuration, activity goals, weight target, weight visibility, scenery and effort reminders. Hiding weight masks the figures on screen. It does not erase or encrypt them. Weigh-ins never change the separate calorie profile.

### Ride controls and results

- **Up** toggles Focus. **Down** logs effort on a five-point scale. Optional reminders appear every 15 active minutes. **Right** starts or skips an enabled pulse check. **Left** undoes a recent phase skip or cycles cooldown prompts. Press **ZR** for ride controls including sound, pulse, focus, effort and extensions. The workout continues while this menu is open.
- The progress strip shows the phases. White dots mark upcoming scheduled pulse checks. The estimated finish time assumes no further pauses. The previous ride marker shows the active duration of your most recent saved ride in the same mode. It does not measure speed or distance.
- Encouragement uses active minutes, halfway progress and ride records. The last 30 seconds of the final main interval offer one extra 5 or 10 minutes through **ZR**. The extension is steady in Zone 2 and easy in Intervals. The scheduled cooldown or finish follows automatically if you do nothing.
- Pulse capture fills a ring as samples and confirmations accumulate. The graph plots accepted BPM readings and leaves gaps across missed checks. Use **Right** just before cooldown and during it for an optional comparison. The app compares the latest accepted main and cooldown readings. Open **X** on Results for the elapsed time between them, the comparison to your previous ride and a five-point mood check. **A** saves mood, **B** skips. On Results **B** returns to Today and **A** opens Ride.
- The finish animation, audio and rumble use the original completion rules and respect sound and haptic settings. The app estimates pulse and calories. It does not score fitness or prescribe a weight target.

### Storage and interrupted rides

Back up the SD folder before changing versions. The app keeps the existing settings, manual activity, event and ride history formats. New files use versioned binary records with checksums, local to this app. Personal information is readable by anyone with access to the SD card, including backup files.

- `fitness.bin` holds preferences, up to 8,192 dated records, daily ride totals, plans, notes and weigh-ins, plus effort and mood details for the last 50 rides. The first run imports available history. Dates for older rides already dropped from the 50-row file cannot be recovered. Dashboard reports include manual activity. Ride records use tracked sessions only. A day's mood and effort reflect its latest saved ride. Clear History clears ride totals and feedback while keeping weigh-ins, plans, manual entries and notes.
- `resume.bin` holds the latest unfinished ride, including elapsed time, schedule position, completed activities, pulse estimates and effort. The app checkpoints every 15 seconds, on losing focus and on exit. Double-press **+** to leave a ride unfinished. To end it and record it instead, double-press **B** from the active dashboard. Next launch offers resume or confirmed discard. Resumed timers start paused, with no time added for the interruption. A checkpoint needs matching settings and history. A sudden power loss can lose progress since the last successful write. Raw camera frames and waveforms are never saved.
- A damaged journal opens read-only. If a save warning appears, preserve the files and their `.bak` copies before attempting recovery.

## Features

- **Zone 2 Steady & Intervals Modes**: Configure main duration (`30m` / `45m` / `60m` / `90m` presets or custom `1-360m`), Easy/Brisk intervals (`0.5-60m`), Warm-up (`0-30m`), and Cooldown (`0-30m`) with live total ride preview.
- **Random Side-Quests + Built-in Mini-Timer**: Automatically pauses the bike timer during main workout phases (`Light` 15-20m, `Balanced` 10-15m, or `Frequent` 7-10m) with a shuffled non-repeating deck, auto-detected duration mini-timer (`30s` / `45s` / `60s` presets), Reroll, and Skip.
- **Heartbeat** lets you test the right Joy-Con IR camera from Setup, then opt into one-minute pulse checks and estimated calorie totals during a ride.
- **Synthesized Audio Cues (`audout`) & HD Rumble**: Pure-C 48 kHz synthesized countdown beeps (5-1s), phase-change chimes, side-quest alerts, and ride-complete fanfare supporting stereo and docked 5.1 surround sound, selectable Low/Med/High volume levels, automatic idle power-down, and optional Joy-Con HD Rumble tactile cues.
- **1280x720 display** with a cached RAM backbuffer, dirty-frame rendering, centered phase countdown, total ride time remaining, a color-coded progress bar, live Zone 2 heart-rate zone indicator, battery indicator, and optional screen-off mode.
- **SD Card Persistence**: Atomic writes with backups under `sdmc:/switch/nxbiketracker/`:
  - `settings.ini` — remembers your workout configuration and sound setting
  - `events.txt` — plain text list of custom side-quests (one per line)
  - `history.csv` — last 50 completed rides with rolling 7-day active minutes
- **Ride display** requests protection against automatic dimming and sleep during a foreground ride, including pauses and quests, and during an active camera test. The app refreshes the idle timer every ten seconds. X still turns off the ride display on purpose. The app releases its display requests on focus loss, completion or exit.

## Interface

The 1280x720 interface uses a midnight palette, animated aqua focus rings and a cycling scene that changes with the ride phase. The large countdown shows the current phase. The top bar tracks the plan, including skipped stages. Active time counts only time spent riding. The results screen compares up to seven saved rides when there are no completed quests to show. The longest-ride badge compares your active time with the daily archive.

## Controls

### Setup Screen
- **D-Pad / Stick Up & Down**: Navigate options
- **D-Pad / Stick Left & Right**: Adjust values / toggle options / choose preset
- **A**: Activate / toggle / open sub-view / start ride when on `START RIDE`
- **L / R** changes the main tab. Use Left / Right on the mode row to change workouts.
- **ZR**: Quick Start Ride
- Tap a tab, preset, stepper, checkbox or button on the touchscreen. Easy and Brisk durations appear in Intervals mode.
- Press **X** to switch between Month and 16 weeks, **Y** to switch time and kcal, or **ZL** to log an activity. Tap a day to open its details. Tap the left half of Sound to mute and the right half to cycle levels.
- **+ (Plus)**: Exit to hbmenu

### Quest editor and ride history

- In the quest editor, use **Up/Down** to select a row, **ZR** to edit it, **Minus** to delete it and **A** to add one. **Y** reloads the file and **X** resets the defaults.
- Press **ZL** or tap **Undo** to restore the list after deleting a quest or resetting defaults. One previous list is kept in memory until another change, a reload or exit.
- Swipe a list or use **L/R** to move by page. In ride history, use **X** to open the calendar, **ZR** in the calendar to edit goals, and **Minus** to return to rides.

### Heartbeat

Select **Heartbeat** below **Recent Rides** in Setup. You can test without a profile or an active workout.

1. Press **A** or tap **Start test**. The app checks handheld mode first, then player slots 1 through 8 for a Joy-Con pair or right Joy-Con. Menu controls still use handheld or player one.
2. Rest the pad of your thumb lightly over the dark window on the bottom of the right Joy-Con and keep it still.
3. The sensor captures 20 by 15 grayscale frames in memory. The app adjusts exposure for sustained dark or bright readings. It can detect changes in reflected light, but it cannot measure thumb pressure.
4. Each square in the light map represents six pixels. Amber squares are very bright. **Near white** shows the share of individual pixels at or above 250 out of 255. If the image is too bright, ease off while keeping the window covered. If it is dark, center your thumb pad across the entire window. For a weak signal, shift slightly once, then hold still. Avoid squeezing.
5. The graph fades in as a flatline, starts moving immediately as your thumb covers the window, and shows up to four seconds of filtered IR variation. A moving line can come from light or motion; BPM requires a steady repeating pattern. Hold still until your BPM locks—checks run continuously while your thumb is on the sensor with no 15-second cutoff.
6. If the test fails with a hardware or stream error, note the controller, mode, IR level, frames per second, near-white percentage and any error code. A frame count stuck at zero indicates a camera startup problem. Press **A** to retry or **B** to leave. Test readings are discarded.

Use Up/Down to select a setting and Left/Right or the touchscreen buttons to change it. **Check every minute** is off by default. Choose a formula, age in years and weight in kg to enable calorie estimates. The first adjustment of a blank number shows 30 years or 70 kg as an editable starting point. Verify your entries. Without all three values the app can still track BPM. Changes save on leaving the screen.

**During a ride** the first check starts with the timer, followed by a prompt at each multiple of 60 active seconds. The placement guide below the timer shows the right Joy-Con and a close-up of its bottom edge. Follow the current prompt. The waveform shows changes in reflected light, and any previous BPM is labeled with its age. Wait for **Lift your thumb** before releasing. The timer keeps running. Tap the bottom strip or press **ZL** to skip an active check or start a new one. Manual checks do not move the minute marks. Pauses and side-quests stop a scan and freeze active time. A scheduled check wakes a dark screen. Sound follows the existing sound setting.

A valid pulse sets the estimated rate going forward. No calories are counted before the first reading or more than two active minutes after the last valid one. The summary shows how much ride time was covered. Average BPM is the mean of successful checks. The profile is stored in plain text in `settings.ini`. History version 2 adds tenths of a kcal, covered seconds, average and peak BPM, and number of checks. Existing version 1 rides are read with no pulse data. Older builds cannot read the new history format. No camera images or raw waveforms are written to disk. Accepted pulse estimates are saved for recovery.

**Limitations.** This experimental optical estimate can mistake rhythmic motion or lighting changes for a pulse. Compare against an independent monitor before relying on the readings. This is not a medical device. Total exercise kcal use [Keytel et al., 2005](https://pubmed.ncbi.nlm.nih.gov/15966347/), Table V, without a fitness measurement. Height is not an input. The study included regular exercisers aged 18-45 and weighing 47-120 kg. Results outside that group are extrapolations.

### Active Ride Screen
- **ZL** or tap the pulse strip to skip or repeat a check when monitoring is enabled.
- **A**: Pause / Resume
- **R**: Skip Phase (`Finish Phase` on final stage; press twice within 4 seconds to confirm)
- **- (Minus)** or tap `Undo Skip`: Restore an accidentally skipped phase within 8 seconds
- **Y**: Trigger Side-Quest Now
- **L**: Toggle Sound On/Off
- **B**: End Ride (press twice within 4 seconds to confirm)
- **X** or tap `Screen Off`: Screen Off (any button, touch, phase change, or side-quest wakes it)
- **+ (Plus)**: Exit (press twice within 4 seconds during an active ride; saves a resumable checkpoint)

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
python build.py --tests-only --sanitize   # with AddressSanitizer + UBSan
python tools/render_screens.py          # render 54 UI states to build/screenshots/*.ppm
```

Place an optional 256x256 JPEG at `assets/icon.jpg` to override the default Switch Homebrew Menu icon.

Build `nxbiketracker.nro` (requires devkitPro with `switch-dev` / `libnx`):

```bash
python build.py --no-package --switch-ip ""
```

The empty IP skips deployment. On hardware, compare several tests against a separate monitor, try removing the finger and disconnecting the controller, and confirm that a paused ride resumes on the same active-minute schedule. The host suite uses simulated camera data only.

Build and deploy directly to a Switch running an anonymous FTP server:

```bash
python build.py --switch-ip 192.168.1.50
```
