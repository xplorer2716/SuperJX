#!/usr/bin/env bash
# Sets the sound of the README picture in the window of the standalone program, as a user would (RQ-DOC-002, TASK-DOC-001).
# Usage: set_example_sound.sh <process id of the program>. Places are in pixels of the window at 100 %, menu bar included.
set -euo pipefail

window="$(xdotool search --sync --onlyvisible --pid "$1" | tail -1)"
readonly window
readonly lower=752  # from a control of Tone A to the same one of Tone B
readonly pause=0.05

# Moves the pointer to a place, and lets the program see it.
point() {
    xdotool mousemove --window "$window" "$1" "$2"
    sleep "$pause"
}

# Presses a key of the panel.
press() {
    point "$1" "$2"
    xdotool click 1
    sleep "$pause"
}

# Moves the cap of a slider: x, height of the cap, height wanted.
slide() {
    point "$1" "$2"
    xdotool mousedown 1
    point "$1" "$((($2 + $3) / 2))"
    point "$1" "$3"
    xdotool mouseup 1
    sleep "$pause"
}

# Writes a name on its display, after a double click.
name() {
    point "$1" "$2"
    xdotool click --repeat 2 --delay 80 1
    sleep 0.3
    xdotool key --repeat 20 --delay 10 BackSpace  # the longest name has 18 characters
    xdotool type --delay 30 "$3"
    xdotool key Return
    sleep 0.3
}

xdotool windowfocus "$window"
name 480 70 "NIGHT DRIVE"
name 540 169 "WARM PAD"
name "$((540 + lower))" 169 "SYNC BASS"

# Tone A: two detuned saws, slow envelopes, chorus
slide 68 466 398
slide 452 279 270
slide 315 466 436
slide 373 466 432
slide 214 660 628
slide 243 618 600
slide 272 578 618
slide 301 652 606
slide 418 660 636
slide 476 578 590
slide 505 652 612
press 632 606

# Tone B: pulses one octave lower, second oscillator in sync, short envelopes
press "$((57 + lower))" 240
press "$((107 + lower))" 292
press "$((384 + lower))" 266
slide "$((68 + lower))" 466 410
slide "$((286 + lower))" 384 428
slide "$((315 + lower))" 466 420
slide "$((373 + lower))" 466 416
slide "$((243 + lower))" 618 632
slide "$((272 + lower))" 578 640
slide "$((447 + lower))" 618 606
slide "$((476 + lower))" 578 604

# Patch, then the cutoff of Tone A, which stays on the main display
slide 223 791 780
slide 467 832 800
slide 286 384 420
point 720 640
sleep 0.5
