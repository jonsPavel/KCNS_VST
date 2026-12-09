# KillingCNS · Tenement 0.12.9

Enable Ensemble on Desk before Build to fit static Balance from overlapping roles. Off by default. Rebuild after changing the switch. Use Compare for the previous snapshot.

On Lead or Double, enable Vocal Auto on the Breath page before Listen. Stop and Build on Desk. This can override both Breath and Whisper, including switching both off. Compare restores the previous snapshot. Turning Vocal Auto off keeps the settings. Drag the dB control for makeup gain.

Listen and Build now cover up to ten minutes per continuous pass. Stop playback before Build. Save a project copy first. Older versions cannot load state format 11. The loudness meter retains its 60-second window.

In Relay, click the frequency above a meter, then drag Depth, Range, Attack or Release. Shift gives fine adjustment. Reset restores the four defaults on the selected band. The lower On button toggles its learned cuts. External Key stays independent.

Assign Lead, Guitar and Synth in one House. Use Synth for piano and pads. Run Listen and Build again. The Relay tab shows six independent gain envelopes. Click a band to protect it. Hold Delta to hear the removed signal. Yield scales all learned bands. Changing Band selects a single band. Save a separate copy for older builds.

For a stereo kit assign Drums and Bass in the same House. Listen, play a passage containing both, stop and Build. Inspect Band and Yield on Bass. An assigned Kick takes priority even if silent. Set Yield to 0 after Build to bypass the learned reduction.

Assign accurate roles before Build. Multiple tracks of the same role now share one vote in the level reference. Check the result on delicate fades and rare accents.

Build at 0% prepares a plan at each channel ceiling and keeps playback dry. Raise control and use Send. Build skips assignments to tracks with Limit 0. Repeated background roles share level targets when active together. This source revision has not been validated as a Windows plugin.


Windows x64 VST3 effect · Test build

## First session

1. Close the host. Back up your previous bundle outside the scan path. Copy the complete Tenement.vst3 folder into C:\Program Files\Common Files\VST3 and rescan. Keep a copy of your project before upgrading. Older versions cannot load the new state format.
2. Add one instance after the existing effects on each track you want to include. Avoid counting a bus and its children twice. Select a role on each instance. Pick the same House number from 1 to 32. All instances must share one process and one plugin binary. Use different numbers for different projects.
3. Add one Desk before mastering. Select Balance and try 35–40% control. Press Listen, play a section or a full song (up to 10 minutes) without looping, stop and press Build. The host must supply transport time. Build updates level, pan, the learned reduction curve, Glass and Courtyard. Blade stays under manual control.
4. Replay the same section. Use Send after changing a scene or control on the Desk. Compare toggles the two latest track states without loudness matching. Send 0% for the original signal after smoothing. Limit caps an individual track. Rebuild after moving parts.
5. Press Check, replay the same passage, stop and press Result. Open Ear on the lead or kick to compare the estimate and the measured input/output competition. A lower number means less overlap under this model. Listen for missing body or unnatural gaps before accepting the change.

## Desk / Texture map

After Listen and Build, click a letter to read its project time and highlight similar passages. Set that range manually in the host before Check. Controls and Map switch views. Close an active review to see the map again. A dash marks mostly silent frames. Letters describe similarity of role balance and spectrum, not song names or exact repeats. No processing or transport changes on selection.

The map covers at most 10 minutes shared by active tracks. Avoid seeks and loops. Run Listen again after arrangement or role edits. The map is temporary and disappears on project reload. Local corrections saved with Keep section remain independent.

## Desk / Trial adjustment

After Build, run Check on the same passage, stop and press Result. If Desk suggests a change, find the track by role and instance number. Try arms a temporary increase in Yield on the learned band. Keep Desk open, replay the exact passage in real time, stop and press Result again. This ends the preview. Dismiss cancels it. Avoid real-time recording during a trial.

Desk compares overlap with and without per-track RMS compensation in the calculation. Ear shows the uncompensated reading. Keep section writes an offset only on eligible map frames inside the displayed time range. The main Yield control keeps its value. Previously corrected frames are skipped. The last incomplete analysis frame and a partial starting frame are excluded. Compare recalls the prior state. If passes differ, check timing, automation and source changes, then run a fresh Check. The feature needs a linked lead and backing or kick and bass with a learned curve.

## Local yield on Channel

For different verse and chorus settings, run Listen and Build once over both passages (up to 10 minutes). Check just the chorus and use Try on the same passage. Stop and press Result. If you like the trial, choose Keep section. The amber marks on Channel show accepted frames. Check another passage independently without rebuilding. The time scale uses project seconds.

The offset adds percentage points to Yield, up to a total of 75%. Zero Yield disables it. Changing role or band parks the correction until the original assignment returns. Clear sections removes the local adjustments on this track. A fresh Build replaces the learned map and clears the local adjustments on rebuilt tracks. Compare on Desk can reverse the last operation. Make a backup before opening a project in an older version, which cannot load saved local adjustments. Recheck after moving audio on the timeline.

## Ear / Timbre

Run Check on Desk, play a continuous section with at least two active tracks, stop and press Result. On the track open Ear and choose Timbre. Shape compares relative band energies. The amber marker shows the largest change in project seconds. Level tracks active RMS. HP 150 measures the change in the fraction of power above the cutoff. Attack compares the first 20 ms to the following 80 ms at detected input onsets. Output in gaps measures energy during quiet input windows.

These values describe the last pass. Repeat Check after edits. A large shift can be intentional. Try changing the responsible module or reducing Channel Limit before repeating the test.

## Courtyard / Depth and vocal space

Enable Courtyard on guitar. Try Width 100%, Early 25% and Guard 6 dB. Balance lets you hear the early reflections alone. Next door adds the Space tail. Map follows the learned overlap curve on replay. Assign Lead to the voice and run Listen and Build. For live ducking switch to External key and route the voice into the sidechain. Keep the separate Channel key at zero to leave the dry signal alone. Check Blade and Yield too.

Learn fits Early and Guard and considers the existing input balance when placing layers. Turn Learn off to keep manual Early and Guard values on Build. Build still sets Pan and Width. Check the result in mono. Bass and Kick skip early reflections.

## Basement / Bass harmonics

On the Bass track enable Basement and raise Plugin control. Leave Sub at 0 dB and Centre at 0%. Try Harmonics at 30–55%. Hold the 150 Hz button to hear the processed track in high-passed mono. Compare with Harmonics at zero. Release before recording. Other tracks still play full range. The display shows estimated input partials and the relative mono level above the cutoff before and after processing.

Check the full mix again. Sub adjusts the low centre level. Centre narrows low frequencies. Learn on Bass lets Listen and Build set all three controls. Disable Learn to retain manual edits. The standard detector needs about 140 ms to start. For a staccato bass try Short notes. It enables an earlier, weaker harmonic contribution after two matching short estimates. Leave it off for the original behaviour. Short notes, slides and chords can give unreliable pitch readings. Use this on a separate bass track and check peaks before mastering.

## Pulse / Transient shaper

Choose an active track role and raise control. Open Pulse and click Bypass to enable it. The three controls start at 0 dB. On a kick try +2 dB Attack, 0 dB Body and -3 dB Tail. For a plucked bass try -1, +1 and 0 dB. Compare the same section at similar loudness. Check the bus peaks after boosts.

Attack covers the first 16 ms and fades into Body by 38 ms. Tail responds to falling level after 75 ms. Sustained notes stay in Body while their level holds. The amber line shows the input and the blue line shows the isolated Pulse gain applied to that input, before other processing. They cover 2.4 seconds. Pulse does not generate new audio or guarantee a peak ceiling.

On Kick, Drums or Bass, enable Learn before Listen and Build. Use Bass for a sustained 808. Build needs three clear events to change Attack and Body. Tail needs three intervals of at least 300 ms. With enough data Learn sets bass Tail to zero to preserve the note. Turn Learn off before rebuilding to keep manual edits. Fast legato or a dense drum loop can merge several hits into one.

## Whisper / De-esser

Choose Lead or Double and raise control. Open Whisper and click Bypass to enable it. Start with 4 dB Range and 100% Guard. Lower Threshold until sharp consonants soften. Hold Delta during playback to hear what is being removed. If entire words leak through, raise Threshold or reduce Range. Release the button before recording a live output. The monitor is temporary and unavailable during analysis or a host-declared offline render.

Enable Learn on each vocal you want to calibrate before Listen and Build. On Build the plugin estimates a threshold from bright vocal frames. If there is too little data or the track has zero authority it keeps your setting. Turn Learn off to preserve manual threshold edits. The rest of the mix plan is still rebuilt.

The graph shows 2.4 seconds of gain reduction at the 6.2 kHz centre. The number shows the peak for the most recent 100 ms. Guard protects steady pitched tones and can miss a narrow whistle. The detector may react to bright percussion or loud breaths. If Blade is active at 7.2 kHz, check that the two stages do not dull the voice together.

## Blade / DEQ

Select a track role, raise control above zero, open Blade and click Bypass to enable the module. All three bands operate together. Select a frequency to edit its own Threshold and Range. Each Range limits the cut at full control, from 0 to 9 dB. Set it to zero to disable that band. The thin line shows available attenuation at the current control setting. The bright line follows actual reduction. The number below the knobs reports the selected band's reduction.

| Centre | Use | Detector / attack / release |
|---|---|---|
| 95 Hz | Make room for kick hits in a bass part | 15 / 9 / 145 ms |
| 1.85 kHz | Ease a guitar behind a vocal | 6 / 4 / 90 ms |
| 7.2 kHz | Soften short bright peaks | 2 / 1.5 / 55 ms |

Track input follows the channel itself. External key follows the corresponding bands of the host sidechain. Route the key in the host first. A missing or silent key gives no sustained reduction. The linked detector uses the stronger channel. Each band uses a 6 dB soft knee and a 2 to 1 slope above it. The three centre frequencies are fixed.

For kick and bass, put Blade on bass and route the kick to its sidechain. Select External key. Set the mid and high ranges to zero. Start with 3 dB of low range and lower its threshold until the bass moves only on hits. Leave Channel's separate External key amount at zero to avoid doubling the effect. Check the learned Channel reduction as well. For vocal and guitar, try the same arrangement at 1.85 kHz with 2 dB of range.

## Metering and limitations

Desk and Observer monitor the signal at their own insert positions. Put Observer after mastering for a second reading. M and S use 400 ms and 3 s windows. The gated reading covers the most recent 60 seconds at most. Peak is a 4x interpolated estimate and Mono measures energy loss on fold-down. These meters do not limit the output. Tests used synthetic material in an offline host. Verify your mix in the actual session.