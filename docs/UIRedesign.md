# VOCALIS studio editor

The editor uses native JUCE controls and the same 18 processor parameters as the original plugin. The original audio path, preset values, VST3 identifiers, latency and saved state are unchanged. All artwork ships inside the plugin.

The [idle](screenshots/design-idle.png) and [Airy](screenshots/design-airy.png) images are design references. The Windows job also renders the actual editor with JUCE. Its layout test uses a repeatable pitch phrase so the trace can be reviewed without connecting a microphone.

## Compare the two states

| State | How to reproduce it | What to check |
| --- | --- | --- |
| New instance | Insert the effect on a clean mixer track | The selector reads Custom, key C, scale Chromatic. Correction is zero. The display explains how to start tracking. |
| Portfolio cover | Select A, Minor and Airy. Play a solo vocal. | The input pitch display follows the vocal. Correction reads 55%, Retune 35%, Transition 60%, Hardness 0% and Bloom 75%. |
| Interactive example | Select Natural in A minor | Correction reads 65%, Retune 40%, Transition 55%, Hardness 0% and Bloom 15%. |
| Preset comparison | Step through Natural, Pop and Hard Tune | Correction moves from 65% to 95% to 100%. The key and scale stay in place. |
| Editing | Change a dial, then restore its original value | The selector shows Custom until the parameters match a preset again. |
| Bypass and idle | Toggle Bypass, then stop playback | Bypass clears the trace. When playback stops, the previous phrase scrolls away and the meters fall to silence. |

Drag a dial up or down. Hold Shift for finer adjustment. Use the value field for precise entry. Double-click a dial for the parameter default. Tab moves between controls. Arrow keys change values, Shift with an arrow uses the smallest step, Enter edits the field, and Home and End select the limits. Input and Output have editable dB fields with drag handles. The segmented bars display the actual peaks.

## Native implementation

- The reference canvas is 1120 x 800. The editor accepts 900 x 700 through 1600 x 1200. Components use scaled edges and circular controls use the shorter dimension.
- The wordmark and Bloom symbol are SVG assets. The dial faces come from the design artwork. The pointers, scales and arcs are drawn independently at the current parameter values.
- The monitor reads the input detector at 25 Hz on the message thread. Timestamps determine the four-second window. Gaps have no interpolated notes. The highlighted note is the input, before pitch correction and transposition.
- The comparison table calls the existing BloomMapping function. The effective column is read-only. It never writes to host parameters. Humanize, Vibrato and Smoothness require automatic correction to affect pitch. Formant remains independent.
- The input meter reads the signal before input gain. The output meter follows the blend, output gain and bypass.
- Host controls retain their parameter IDs and automation ranges. Transition, Hardness and Preserve are the shorter editor names for Note Transition, Natural / Hard and Formant Preserve.

## Checking a build

The Windows editor review job builds the VST3 and test host, renders the editor, then runs the release tests and checks bundle integrity. Download the native layouts and the Windows review archive from the same successful run. The Windows Studio installer job packages that tested VST3. Use the file ending in `-Studio-Setup.exe`. The earlier release installer contains the original UI.

For a DAW check, open a copy of a session that uses the previous plugin, confirm its parameter values and automation lanes, and compare bypass at the same latency. Exercise the preset selector and Bloom while playing a vocal. Resize the editor, save a new copy, close it and reopen it. Check the readouts and play the automation again.
