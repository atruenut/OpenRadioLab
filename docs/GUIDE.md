# OpenRadio Lab - Guide

## 1. What you are looking at

* **Top graph - spectrum.** Signal strength (dBFS, 0 = the strongest the receiver can represent) at every
  frequency in view. A transmission is a hill; the ragged floor is noise.
* **Bottom graph - waterfall.** The same data over time, newest line at the top, brighter = stronger.
  A steady station is a vertical streak, a burst is a dash, drifting signals lean.
* **Centre spike.** A narrow spike exactly in the middle is a receiver artefact (DC offset), not a station.
* **Dotted line** marks the centre (tuned) frequency. The visible span equals the sample rate.

## 2. Worked example (works with no hardware, using the simulator)

1. Start the app: the simulator starts at 100.000 MHz.
2. In the spectrum you will see a wide hill near 100.5 MHz. Hover over it: the cursor shows the frequency.
3. **Click** the hill. A marker appears and a box reports the signal centre, level, how far it is above the noise,
   and an estimated width (~180 kHz - typical of broadcast FM).
4. **Double-click** it: the receiver re-centres on the signal.
5. Use **Quick jump to... > 2 m amateur radio (145.0 MHz)**. A narrow signal appears and disappears.
   Click it: the measurement reports "intermittent" and a width of roughly 10-20 kHz.
6. Switch to **Mode: Advanced**. Raise the gain to 50 dB: the noise floor rises and strong signals flatten and
   spread as the receiver overloads (the simulator clips like a real 8-bit ADC).
   Change **FFT size** and **Window** and watch resolution versus leakage trade off.

## 2b. Listening (new)

1. Pick **Listen as**: WFM for broadcast FM, NFM for two-way voice, AM for aircraft and AM radio.
   In Beginner mode the mode follows the band automatically; in Advanced mode it is yours to choose,
   so you can try the wrong mode on purpose and hear what that does.
2. **Double-click** any signal on the graphs to listen to it. The red marker and strip show the frequency
   and the width of the channel filter. The frequency box, +/- buttons and presets move the whole view.
3. Advanced: **Bandwidth** sets the channel filter (NFM 3-30 kHz, AM 3-15 kHz; WFM is fixed at 180 kHz),
   **Squelch** mutes the audio below a chosen channel level (shown as "Signal ... dBFS" in the status bar),
   **Audio out** picks the sound device.
4. Hiss on an empty channel is normal: it is the receiver amplifying noise.

## 3. Controls

| Control | What it does |
|---|---|
| Device | Pick a detected RTL-SDR or the simulator. Rescan re-detects (also automatic on USB hot-plug). |
| Frequency | Type `100.5`, `145 MHz`, `433920 kHz`, `1.09g`; Enter or Go. +/- step by the Step size. |
| Quick jump | Common services. Real tuners cannot reach HF (below ~24 MHz) yet. |
| Listen as / Volume / Mute | Demodulation mode and output level. Quadratic volume curve, hard-limited so it cannot clip the speakers. |
| Pause | Freezes the display so you can inspect it. Hardware keeps running. |
| Beginner / Advanced | Beginner uses automatic gain and hides technical controls. Switching never loses settings. |
| Sample rate | Width of the view. Higher = wider but heavier. 2.048 MS/s is a safe default. |
| FFT size / Window | Frequency resolution vs speed; window shape controls spectral leakage. |
| Gain | Receiver sensitivity (Advanced; real dongles snap to their supported steps). |
| Smoothing / Contrast | Averaging of the trace; dynamic range shown by the colours. |

## 4. Automatic hardware detection

1. **USB scan (SetupAPI):** looks for ~60 known SDR USB IDs (RTL-SDR variants, Airspy, HackRF, LimeSDR, BladeRF,
   SDRplay, PlutoSDR, USRP, FUNcube) and checks which Windows driver each is using. This works even when no
   driver is installed, so the app can explain *why* a dongle is unusable.
2. **Driver library:** loads `rtlsdr.dll` and asks it which devices it can open and which tuner chip is inside
   (E4000, FC0012/13, FC2580, R820T/R820T2, R828D). Tuning range is set per tuner chip.

Only RTL-SDR (RTL2832U) devices can stream today. Other families are recognised and reported as "not supported
yet". Adding one means writing a class that implements `SDRDevice` (see `src/sdr/SDRDevice.h`).

### Troubleshooting

| Symptom | Cause / fix |
|---|---|
| "rtlsdr.dll is missing" | Copy 64-bit `rtlsdr.dll` + `libusb-1.0.dll` next to the .exe. |
| "wrong driver" | Run Zadig, Options > List All Devices, select the dongle (Bulk-In, Interface 0), choose WinUSB, Replace Driver. Never replace drivers on keyboards/mice/hubs. |
| Found but cannot open | Close SDR#, rtl_tcp or other programs using it; try another USB port; avoid unpowered hubs. |
| V4 dongle misbehaves | Use the RTL-SDR Blog build of librtlsdr. |
| Nothing but noise | Normal indoors with the stock antenna: try a window, a different frequency, a longer antenna. |

## 5. Architecture

```
SDRDevice (interface)  <-  SimulatedSDR | RTLSDRDevice      (device thread produces IQ)
        |  float IQ
DspPipeline   (own thread; bounded queue so the device thread never waits)
   |--> SpectrumProcessor  (window -> FFT -> power average -> dBFS lines)  -> UI timer -> SpectrumView
   '--> Demodulator       (mixer -> channel FIR+decimate -> WFM/NFM/AM -> 48 kHz audio) -> AudioOutput (waveOut thread)
```
The UI never touches hardware directly and never blocks on USB or DSP. Threads use raw Win32 primitives
(`src/Sync.h`), so the build works with both the "win32" and "posix" MinGW thread models.

## 6. Roadmap (next)

1. HF direct sampling, more SDR backends.
2. Learning Center (lesson engine, the six starter lessons) and Radio Dictionary.
3. Signal Lab: generator, AM/FM modulation playground, FFT visualiser.
4. Experiment Journal (SQLite), Frequency Atlas with Canadian (ISED) data, HF via direct sampling.

## 7. Tests

`make test` runs two suites. The demodulator suite renders simulator stations and checks the AUDIO holds exactly the embedded tones (WFM, NFM, AM, on and off centre), FIR alias rejection (> 100 dB), channel selectivity, squelch, mute, audio length at all six sample rates, CPU cost (~5% of a core at 2.4 MS/s) and the threaded pipeline. The core suite runs: FFT vs a naive DFT, tone-in-correct-bin level check (-6.0 dBFS), the simulator + DSP pipeline
(finds the expected station, noise floor, DC spike, CPU cost ~6% of one core), retune behaviour, ADC clipping,
and frequency parsing/formatting.

## Scan FM (0.3.0)

**Scan FM** hops the receiver across 87.8-108 MHz (about 17 hops at 2.048 MS/s), averages the spectrum at each
hop, and checks the 101 broadcast channels (87.9-107.9 MHz, 200 kHz apart). A channel counts as a station when its
core is at least 8 dB above the noise floor (taken as a quiet channel's level) and it is not just the skirt of a
much stronger neighbour. Results appear in **Stations**; picking one tunes to it. If nothing is found the app
reports the noise floor and the best margin so you can tell "no antenna" from "weak area". It warns when something
is strong enough to overload the receiver. Audio is muted while scanning. This is an observation of signal
strength, not an identification of what is broadcast.

## Learn (0.4.0)

The **Learn** button opens the Learning Center: eight short lessons for complete beginners (what radio is, reading
the screen, your first station, antennas including a quarter-wave length table, gain and overload, AM vs FM, strange
things on the screen, listening responsibly in Canada) and an A-Z radio dictionary. Some lessons have a **Try it**
button that tunes the main window to a good example. The text lives in `src/learn/Content.cpp`; contributions welcome.

## Stereo FM and signal hints (0.5.0)

**Stereo** (tick box next to Mute, on by default): broadcast stereo hides a 19 kHz "pilot" tone in the signal. When the
app finds it, it rebuilds left and right and the status bar says "WFM stereo". Weak or mono stations stay mono, with
a short fade between the two so you do not hear a click. A pure-tone test gives about 38 dB of left/right separation.
**Click a signal** and the info panel now combines where it is (band), how wide it is and whether it is steady or
on-and-off into a cautious hint, for example "sits on the 200 kHz FM channel grid" or "comes and goes, which fits
short radio calls". It is a possibility, never an identification.

## Recording and playback (0.6.0)

**Record** asks where to save (the dialog starts in the folder you used last, first time `Documents\OpenRadioLab\Recordings`), then saves the whole captured band, about 2 MHz of radio at once. When you press **Stop rec** it offers to open the file's folder. It stops by itself at 1 GB (about 4 minutes at
2.048 MS/s) and also stops if you change the centre frequency, because a recording has one fixed centre.
**Open recording...** adds a saved file to the device list and plays it back in real time, looping. The screen, listening,
stereo and click-to-measure all work on it, so you can study an interesting signal as often as you like, or share
the file with someone who has no dongle. A recording cannot be retuned or scanned, only listened into.
File format (`.orliq`): a 32-byte header (magic `ORLIQ001`, sample rate, format, centre frequency, flags) followed by
8-bit unsigned I/Q pairs, the same data an RTL-SDR produces. Recordings of the simulator are flagged as simulated and
always labelled that way. Only record things you are allowed to receive, and see lesson 10 before sharing captures.

### Playback controls (0.7.0)
While a recording is open a bar appears under the listening row: **Play/Pause**, a **seek slider** (drag or click to jump), the
time, and a **Repeat** box. With Repeat off the recording plays once and stops at the end (**Play again** restarts it).

## Experiment Journal, Signal Lab, menus (0.8.0)

**Menu bar.** File: open a recording, **back to live radio**. Tools: Experiment Journal, add the current radio to the
journal, Signal Lab, Device report. Help: manual and Learning Center. While a recording plays there is also a
**Back to live radio** button in the playback bar (the dongle if one is plugged in, otherwise the simulator).

**Experiment Journal** (`%APPDATA%\OpenRadioLab\journal.txt`, plain text you can read and back up). *New entry from current
radio* captures the frequency, mode, gain, receiver, band, what the app measured, signal level and the last recording, and
you add a title, your antenna/setup and notes. Edits save automatically. *Tune to this* returns the radio to that
frequency and mode, *Export...* writes everything as a Markdown file anyone can read.

**Signal Lab** plots the level of the signal you are listening to, ten readings per second, for up to ten minutes. It
reports the strongest, average and weakest level, the background, how much of the time the signal is "on" (more than
6 dB above the background), the number of bursts and their typical length, and gives a cautious plain-language reading:
steady carrier, comes-and-goes, or empty. *Save as CSV* opens in any spreadsheet. The plot restarts when you change
frequency. Note: a perfectly steady signal and an empty channel look alike in the level alone, so Signal Lab says so
instead of guessing; compare with the noise floor on the spectrum.

## Frequency Atlas, Save audio (0.9.0)

**Tools -> Frequency Atlas** lists well-known bands sorted by frequency, with a search box. Each entry says what the band is,
what mode it is usually listened to in, and **where that information comes from**. Many have a **Tune** button that jumps
to a good example. It is a plain-language *summary*, not the official table: the authority is the Canadian Table of
Frequency Allocations (ISED). The weather entry records that **Weatheradio Canada was permanently shut down on 16 March
2026** (Environment and Climate Change Canada notice), so an empty 162 MHz channel is now normal in Canada.
Private services (cell phones, police and fire, business radio) are deliberately not described. The same table drives the
"which mode fits" suggestions and the click-a-signal hints.

**Save audio** (button next to Stereo, or File menu) saves what you hear as a normal 16-bit stereo 48 kHz WAV file, up to
1 GB. Unlike **Record**, which saves the raw radio for replay in this app, a WAV plays anywhere. It keeps going while you retune,
and muting records silence.

## SSB, CW, Antenna Workshop, spectrum snapshots (0.10.0)

**Sideband and Morse modes.** The Listen as list now has USB, LSB and CW. Amateur radio voice on HF uses single sideband
(LSB below 10 MHz, USB above), which has no carrier and sounds like Donald Duck until the frequency is within about
50 Hz of right: nudge the tuning. CW is Morse: a plain carrier switched on and off. The receiver adds a 700 Hz beat tone so you hear beeps.
Bandwidths are fixed (2.7 kHz for SSB, 400 Hz for CW). Both have an automatic gain control so weak and strong stations sound similar.
HF still needs a dongle with HF capability (direct sampling or an upconverter).

**Fine tuning.** The Step list now has 100 Hz, 500 Hz, 1 kHz, 5 kHz and 25 kHz steps. Small steps move the listening frequency inside the current view without retuning the dongle, so they are quick for nudging SSB voices into tune.

**Antenna Workshop** (Tools menu). Type a frequency or pick a band: it shows the wavelength and the lengths to cut for a whip, a dipole and ground-plane radials,
plus seven short build guides (dipole, V for weather satellites, ground plane, long wire for HF, safety).

**Spectrum snapshots** (Signal Lab). *Take snapshot* stores the current spectrum (smoothed over about a second). With two snapshots the lab lists which signals appeared,
disappeared or changed strength by 3 dB or more. Both must use the same centre frequency and sample rate. Useful for comparing two antennas, two gain settings or morning against evening.

**Signal Lab** now refreshes on its own timer and says why it is not recording (no receiver, scanning, playback paused, Pause pressed).

## HF on the RTL-SDR Blog V4 (0.10.1)

If the dongle is an RTL-SDR Blog V4 (its USB name contains "V4") and you use the Blog's driver files, the tuning range now starts at 0.5 MHz, so the
shortwave and amateur presets (40 m, 20 m, 40 m Morse) work. This is untested on real hardware by the author: please report what you see.
Other dongles still stop at about 24 MHz; direct sampling is not built in. The Atlas has Morse segments for 40 m and 20 m that select CW mode automatically.
HF needs a long wire antenna (see Antenna Workshop, guide 6) and is noisy indoors; expect to hear mostly hiss without one.

## Morse Decoder (0.11.0)

Tools, then *Morse Decoder (CW text)*. With Listen as set to CW (Morse), the window shows the letters it hears, the estimated speed in words per minute, and whether
it hears a clear tone. It measures the length of each beep and gap, so it adapts to any speed. It reads clean, steady signals well; weak, fading or overlapping
stations produce errors, and a * marks a pattern it could not read. *Copy text* puts the text on the clipboard. The decoder writes down what it hears and never says who is sending.
It is checked against synthetic keyed tones (10 to 25 wpm, with noise) but not yet against real on-air signals.

## Hover help and welcome (0.11.1)

Hold the mouse over any button, list or slider in the main window for a short plain-language explanation. The first time the program runs it shows a short welcome message
pointing at the Simulator, Scan, the Learn lessons and the Tools menu.

## Station name and song text: RDS (0.12.0)

Many FM stations send a small data stream along with the sound, called RDS (RBDS in North America). While you listen to wide FM, the information panel shows
what the station sends: its name, a line of text (often the song or show), the programme type (Rock, Talk, News and so on) and its ID code. It can take several seconds to
appear and weak signals often lose it, so expect it on strong stations only. Not every station sends it, and some send only a name.
The text is exactly what the station transmitted; the program only reads it and never guesses. When you add a journal entry from a wide-FM station, the name and text are
copied into the notes. With Advanced on, the panel also shows how many data blocks were read correctly or damaged, which is useful for reporting problems.
The decoder is tested against synthetic RDS signals (through the whole receiver chain) but not yet against real broadcasts; the programme type names are the North American set.

## Station panel and favourites (0.13.0)

**Station panel.** While you listen to wide FM, the bottom of the window is split: the explanation on the left and a *Station data* card on the right
(name, text, programme type, ID code). The panel no longer jumps back to the top while you scroll it; text only refreshes when it actually changes.

**Favourites.** Tools, then *Save this station as a favourite* stores the frequency and mode under the station's own name if it sent one (otherwise the frequency).
Favourites appear at the bottom of the *Quick jump to* list marked with a star. To delete one, tune to it and choose *Remove this station from favourites*. Up to 40 are kept in the settings file.

## Discover: what is on the air around you (0.14.0)

Tools, then *Discover*. This looks for signals across the whole range your dongle can tune, not only FM.

**Quick sweep** hops through the popular services (aircraft navigation and voice, weather satellites, 2 m and 70 cm amateur, public service, marine and weather, business and family radio,
the 915 MHz band, aircraft transponders) and repeats until you press Stop. It takes about half a minute per pass. **Full sweep** covers everything from 25 MHz up, once; allow several minutes.

Every signal found goes in a list with its strength above the noise, how many sweeps it showed up in (so steady transmitters rise to the top and one-off bursts are marked), its width,
the band it is in and a suggested way to listen. Select a row to read what it might be, or double-click to tune there. *Save as favourite* adds it to the Quick jump list.
Descriptions come only from the frequency and the width of the signal: they are possibilities, not identifications.

**Auto-listen** (after a sweep) hops between the voice-sized channels it found, pausing about a second on each. When a channel's level jumps, it stops and unmutes so you hear it, and moves on three seconds after it goes quiet.
Everything it heard is written in the activity log at the bottom of the window with the time. A steady strong signal (for example a recorded weather or airport information broadcast) also counts as activity.

Notes: a dongle makes a few false signals of its own (spikes that always appear at the same spot), so a signal that sounds like nothing may be one. Strong FM or television stations can overload the receiver and create ghosts;
in Advanced mode lower the gain if the list fills with strong rubbish. Calls that sound like private conversations (phones, walkie-talkies) are not for recording or sharing.

## Aircraft tracker: ADS-B on 1090 MHz (0.15.0)

Tools, then *Aircraft tracker*. Aircraft broadcast short digital reports on 1090 MHz: who they are (flight number or registration), their height, speed, heading, climb rate and GPS position. This window listens for them, lists each aircraft and plots those with a position on a simple radar-style picture (north up, a small tick shows the heading).

**Start tracking** tunes the receiver to 1090 MHz at 2.048 MS/s and sets a fixed high gain (about 40 dB), because these reports are very short bursts and automatic gain does not suit them. Sound is switched off while tracking. **Stop tracking** puts your frequency, rate and gain back; so does retuning or closing the window.
Enter your own latitude and longitude (decimal degrees, west negative; 47.5 and -64.9 is the right idea for Tracadie) to get distances; they are saved in the settings file. Without them the plot is centred on the middle of the aircraft.

What to expect: a short vertical antenna about 7 cm long (a quarter wave at 1090 MHz) with a view of the sky does far better than the telescopic whip left at FM length. Near a window you may hear a few aircraft; outside with a good antenna, dozens at 100 km or more.
A new aircraft first shows only its address; the callsign, height and speed arrive within seconds, and a position needs two different reports (even and odd), so it can take 10 to 30 seconds.
Damaged messages are detected with the built-in 24-bit check and ignored, so what is shown is what the aircraft reported. It is an observation, not a verification: the list shows what each aircraft says about itself.

Limits: the decoder reads the standard extended squitter (DF17) messages only; it does not do the older interrogation replies. It is tested against published real message examples and against synthetic over-the-air signals, but has not yet been tried on a real antenna. The simulator has no aircraft, so tracking needs the RTL-SDR.

## Discover grows up: sorting, saved scans, favourites window (0.16.0)

**Sorting.** Click any column heading in the Discover list to sort by it; click again to reverse. Strength, Seen, Width and the dates start with the biggest or newest first. The plain "best first" order is what you see until you click a heading.
Two tick boxes narrow the list: *Only new since last scan* and *Hide wide blocks (TV, cellular)*.

**Saved scans.** The list is saved automatically when a sweep pass ends, when you stop, and when you close the program, and it comes back the next time you open Discover (file: `discovery.tsv` next to your settings).
New sweeps *add to* what is already there instead of starting over, so the list becomes a picture of your location over time. Each signal remembers when it was first and last seen.
*Save scan...* and *Open scan...* keep named scans (for example one per place or per day); *Export to CSV...* writes a spreadsheet file; *Clear list* empties the list and the automatic save.

**What is new?** After a scan has been loaded, any signal that was not in it is marked **NEW** in the Seen column and written to the log ("NEW signal: 462.675 MHz..."). Leave a quick sweep running and come back later to see what turned up.
Because ratios like 3/10 now cover many sweeps, old history counts for less than new sweeps (at most the last 20 passes' worth are kept).

**Notes.** Select a signal, type in *Your note* (for example "Ferry dispatch?") and press *Save note*. Notes are saved with the scan and shown in the list and the CSV file.

**Sound clips.** With *Auto-listen saves a sound clip* ticked, each time Auto-listen stops on activity it saves what it heard as a WAV file in your recordings folder (or `clips` next to the settings). The log says where. Calls that sound like private conversations are not for sharing.

**Favourites window.** Favourites are no longer mixed into the Quick jump list. Tools, then *Favourite stations (manage)* opens a window where you can sort, rename, reorder, remove and tune to them. Double-click tunes to one; *Add what I am listening to now* adds the current station.

## Patterns, comparing scans and Watch (0.17.0)

**When is it on the air?** Every sweep notes the hour of the day. Select a signal and the detail box adds a line such as *Usually present around 18:00-22:59* and a 24-character bar (one character per hour: `#` usually there, `+` sometimes, `-` not heard, `.` not checked yet).
It needs sweeps in at least three different hours before it says anything. Run a quick sweep in the morning, evening and at night, or use Watch, and it fills in. The history is saved with the scan.

**Watch.** Choose *Watch: sweep every 10 / 30 minutes / hour* and the program runs one quick sweep on that schedule while the Discover window is open, then returns the radio to what you were listening to. New signals go in the log. It retunes the radio during each sweep, so it suits leaving the program running while you do something else.

**Compare with an older scan.** Open Discover with a current list, press *Compare with an older scan...* and choose a saved file. A report lists what is new, gone, 6 dB or more stronger, and 6 dB or more weaker. Use it to compare two places, two antennas, or the same place on two days.
"Gone" can simply mean a signal was off the air or too weak that time.

## Interference filter and HF sweeps (0.18.0)

**Hide likely interference and noise** (ticked by default in Discover). A desktop computer next to a small antenna fills a scan with false lines. The program now recognises four kinds and hides them (a note in the status line says how many; untick the box to see them, and select one to read the reason):
- lines on exact multiples of 14.4 MHz: the receiver's own crystal leaking harmonics;
- a row of evenly spaced narrow lines (for example every 128 kHz): electrical interference;
- one-bin-wide lines that are there in every sweep: the computer or the receiver itself, since a real station is modulated and wider;
- weak one-bin blips that come and go: noise.
This is a judgement from the shape of the signal, not a proof, so the box can be unticked. Auto-listen skips them.

**Shortwave and AM sweeps.** If your receiver can tune below 30 MHz (the RTL-SDR Blog V4 can, directly), the Quick sweep now starts with the AM broadcast band, the main shortwave broadcast bands, the amateur 80, 40 and 20 m bands, CHU (the Canadian time signal at 3.33, 7.85 and 14.67 MHz) and CB. These bands are the best use of a very small antenna: strong stations at night come through with only a paper clip, whereas the VHF/UHF bands need a proper antenna of the right length.

## What can I hear right now? (0.19.0)

Tools, then *What can I hear right now?* gives a short list of well-known things to tune to, best bets first, chosen from three things: the time of day, what your receiver can tune, and how big your antenna is. Select a line to read why, then press *Listen* (or double-click) and the main window tunes there in the right mode.

With *My antenna is very small* ticked (the default) it favours what a paper clip can actually pick up: the AM broadcast band, the CHU and WWV time stations, and the shortwave broadcast bands. Untick it to bring the VHF and UHF items (airband, 2 m amateur, aircraft tracking) back up the list.
Rules of thumb behind it: lower frequencies (AM, 3 to 7 MHz) travel far at night, higher ones (14 to 17 MHz) by day, and dusk and dawn are in between. It is a guide, not a live forecast; if a spot is silent, try the next one or wait for the other part of the day.
Time stations are the easiest first catch: a tick every second and a voice reading the time. CHU is Canadian (3330, 7850, 14670 kHz); WWV is American (5, 10 and 15 MHz). Both are best heard in AM mode.
Receivers that cannot tune below 24 MHz get only the VHF and UHF items.

## Logbook and new lessons (0.20.0)

**Logbook.** When you hear something worth keeping, use Tools, then *Log what I am hearing now* (or the button inside Tools, *Logbook...*). One click saves the time, frequency, mode, signal strength and the band or service; if a station sends its own name or text (RDS) that goes in the note. The Logbook window lets you sort, add a note of your own, tune back with *Listen again* (or double-click), delete an entry and *Export to CSV*. The book is saved automatically (`logbook.tsv` next to your settings).
It is lighter than the Experiment Journal, which records a whole experiment with measurements. Use the Logbook for "what did I hear, and when".
Entries made with the simulator are marked *(sim)* and do not count towards the **milestones**: First catch, FM listener, Medium wave, Shortwave, Time keeper (CHU or WWV), Sideband, Morse, Airband, Above the broadcast bands, Night owl, and ten and twenty-five different frequencies. They are small goals for a beginner, nothing more.

**Lessons 13 to 15** cover your first shortwave catch (time stations CHU and WWV), reading a Discover scan (real stations versus interference), and aircraft transponders. Lesson 13 has a *Try it* button that tunes CHU on 3330 kHz.

**More Try-it buttons (0.20.1).** Some lessons now have up to three Try buttons: the AM/FM lesson jumps to the AM broadcast band, FM and the airband; the sideband lesson to 40 m LSB, 20 m USB and 40 m Morse; and the shortwave lesson to CHU on 3330 and 7850 kHz and WWV on 5000 kHz. They tune the radio and set the mode for you.
