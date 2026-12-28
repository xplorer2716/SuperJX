# Exchanges with the owner's JX-10

<!-- RQ-IDX-001, RQ-IDX-003, RQ-SYX-004, TASK-IDX-012, TASK-IDX-013: what the reports of the hardware check show -->
Reports of the program `superjx_hardware_check` (TASK-MID-007), run by the owner on 2026-12-24 on a JX-10 with Vecoven firmware
3.14 or 3.15, through the interface "Babyface Midi Port 1". MIDI menus: control channel 16, Upper 1, Lower 2; 17 TONE CC, 21
SYSTEM EXCLUSIVE, 22 SYSEX APR and 23 SYSEX IPR on ON.

- `superjx-hardware-check-20261224-002553.txt`: first run, with six changes of Patch. No answer in it proves anything on
  NRPN: no note was held while the values were sent.
- `superjx-hardware-check-20261224-002818.txt`: complete run.
- `superjx-hardware-check-20261224-010100.txt`: sending of whole Patches (TASK-MID-009). The owner states that the JX-10 was still
  in Patch edit mode after the second and third sendings: both answers "n" on the names prove nothing.

## Changes received by the JX-10
The LPF cutoff of Tones A and B follows an IPR message on the control channel, and an NRPN change on the control channel:
controllers 99 (0 for Tone A, 1 for Tone B), 98 (23), then 6 with the value. The other ways were not needed: controller 38, Upper
and Lower channels.

## Repetition of the received changes
The JX-10 sends back neither the IPR messages nor the NRPN changes that it receives: no such message in both reports.

## Messages of a change of Patch
When a Patch is chosen on the panel, the JX-10 sends, in this order: controller 7 on the Upper channel, PGR of the Patch, APR of
the Patch, PGR then APR of Tone A, PGR then APR of Tone B, then a program change on the control channel. All of it takes about 80 ms.

## Whole Patch of 53 bytes
The APR message of a Patch has 53 data bytes, 61 bytes in all, in every message received, and not the 51 of the manual
(FACT-VEC-205). The two more bytes are at the end, where the parameters `33H` and `34H` would be: the first is always `00H`, the
second is `00H` or `01H`, as the 12-semitone bend range can be. That of a Tone has 59 data bytes, as in the manual.

## Origin of the difference with the manuals
The 51 bytes are an error of the Roland manual, not a change made by the Vecoven firmware:
- The MIDI implementation of the MKS-70 (FACT-MKE-083) says "51 byte total", but its own table numbers the Patch parameters from 0
  to 52, hence 53: `51` completes the key mode, `52` the bend range (FACT-MKE-081). For a Tone, table and total agree: 59.
- A MKS-70 with the Roland ROM v1.08 sends 53 bytes too, and its last two are described as "KEY MODE (PART 2)" and "BEND RANGE
  (PART 2)": complete message published at <https://llamamusic.com/super-jx/mks70SysEx_I.html>, read on 2026-12-24 and counted again.
- The Vecoven manual repeats the total of Roland (FACT-VEC-205), with the same two parameters in its list (FACT-VEC-219, FACT-VEC-221).

Why Roland wrote 51 is not documented. The two parameters extend `23` and `24`, so they may have been added after the total was written.

The zero before the number in a PGR message has the same origin: it is in the Roland manual (FACT-MKE-083, FACT-MKE-084), but the
MKS-70 with the Roland ROM v1.08 sends 10 bytes, as at <https://llamamusic.com/super-jx/mks70SysEx_II.html>. The JX-8P does send
this zero (FACT-SXJ-001).

## Program numbers
The PGR messages of the JX-10 have 10 bytes: the number, then `00H`, without the zero before the number that other documents show.

## Changes made on the panel
Each step of a Tone parameter is sent twice: an IPR message, then the same value by NRPN (controllers 99, 98 and 6 of the control
channel). Steps can follow each other every 11 ms. Seen for DCO1 Range (`0BH`, control number 0) on Tone A and DCO1 Waveform
(`0CH`, control number 1) on Tone B. A Patch parameter is sent by IPR only: Lower Hold (`2AH`), and the key mode, `18H` then `33H`.

## Full stop in a name
The name of a Tone, `E.GRAND 1`, holds the character `2EH`: the full stop is stored in ASCII.

## Whole Patches sent to the JX-10
- With 53 data bytes, the Patch is accepted: its name, X-Fade (`33H` = `01H`) and the bend range of 12 (`34H` = `01H`) were shown. 40 ms
  later, the JX-10 sent controller 7 on the Upper and Lower channels, as when a Patch is chosen on the panel.
- With 51 data bytes, without `33H` and `34H`, X-Fade and 12 semitones were still shown: these two values are not reset. Whether the rest
  of the message was accepted is unknown: the JX-10 was in Patch edit mode, and sent nothing after it.

## Program number sent alone to the JX-10
A PGR message of 10 bytes, sent alone with the number of the first Patch while the JX-10 was in Patch edit mode, did not bring this Patch
back: 41 s later, the first step of the bend range on the panel went from 12 to 7, whereas the stored Patch has 2. The same message
was not tried with the normal display, nor a program change (`CFH`) in its place.

## Trial of the standalone program on 2026-12-27
TASK-GUI-005: standalone program and JX-10 through "Babyface Midi Port 1", control channel 1. The messages of the JX-10 were read by a
second program that listened to the same port; the owner read the display of the JX-10.

## Numbering of the split points
The Patch I-H2, "SYNTH BASS / CLAV", is sent with `14H` = 7 and `15H` = 38. The JX-10 shows E1 for its parameter 13 (upper split point) and
B3 for its parameter 14 (lower split point). E1 is the note 28 and B3 the note 59: the value sent is the number of the note less 21, and not
the number of the note from 21 to 108 that the MKS-70 manual gives (FACT-MKE-081). The Patches of the reports of 2026-12-24 agree: they
all have 39 and 38, hence C4 and B3.
In the other direction, `14H` = 44 and `15H` = 31, sent by IPR, are shown as F4 and E3 on the JX-10.

## Displayed values of the Tone parameters
Raw value, then value read on the JX-10: VCF cutoff 64, 50 and 127, 99; VCF resonance 32, 24 and 103, 80; DCO1 range 48, 8', 64, 4' and 127, 2';
chorus 16, OFF and 64, 2.

## Changes sent in quick succession
The standalone program was given about 550 changes per second for 28 s, on 8 sliders of Tones A and B, one at a time then all together,
stopped at once on known values; it sent them by SysEx with its delay of 20 ms, the last value of each parameter only. The JX-10, on which
nobody played, then showed the last value of all 8: VCF cutoff 99, 77 and 70, 54; VCF envelope 29, 22; LFO rate 47, 36; ENV 2 decay 81, 63;
VCF resonance 17, 13; ENV 1 decay 52, 40; DCO2 level 88, 68. The owner compared them with the window, a gap of one being accepted.

## Trial of the program numbers on 2026-12-28
JX-10 of the owner through "Babyface Midi Port 1", control channel 1. A small program outside of the project sent the messages below and
wrote down the answers; the owner read the display.

## Program change sent to the JX-10
- A program change from 0 to 63 on the control channel (`C0H` for channel 1) loads the internal Patch. About 80 ms later, the JX-10
  answers as when a Patch is chosen on the panel: controller 7, then PGR and APR of the Patch, of Tone A and of Tone B, complete
  160 ms after the sending. It does not send the program change back, whereas a choice on the panel ends with it.
- The program change of the Patch already in use gives the same whole answer, and loads the Patch again: Tone A, changed before by its
  number, came back to the Tone of the Patch.
- In Patch edit mode, the answer is the same; the JX-10 shows the new Patch, A3, and stays in edit mode.
- Three program changes sent 50 ms apart were all answered, in order. The answer to the second began 180 ms after its sending, and that to
  the third 280 ms after its own: an answer can therefore arrive after a later program change was sent.
- The number 64, first Patch of the cartridge, had no answer. Whether a cartridge was present was not noted.

## Tone numbers sent to the JX-10
- An IPR message of the Patch with `1DH` (Tone A) or `26H` (Tone B) loads this Tone. The JX-10 answers with its PGR about 40 ms later, then
  its APR, complete after 65 ms. The other Tone and the Patch are not sent.
- The value 99 loads the Tone 99, counted from 0. The values 100 and 127 are answered with the number 99 and the same Tone.

## Program numbers in PGR messages sent to the JX-10
A PGR message of 10 bytes, for the Patch then for Tone A, had no answer within 2 s with the normal display; its effect on the display was not
read. The number of the Patch and that of the Tones are therefore chosen by the two ways above.

## Bank and number of a Patch
The number 0 is shown as A1 and the number 2 as A3.

## Answers cut by the computer or the interface
- On the same day, the answer to a program change was sometimes cut before it reached SuperJX: the rest came at the next choice, or never.
  A small program without a window received 100 whole answers out of 100, with 0.3 s between them. SuperJX, which chose the Patches itself, received 97 whole
  answers out of 99; with choices made in its menus, 4 of 33 were cut.
- The receiving function of SuperJX took 0.7 ms at most. In most of the cut answers, the first messages came together, about 25 ms late.
- In the small program, cut answers appeared when its receiving function was held for 30 ms or more, not for 15 ms or less. A limit of the
  memory of the interface or of its driver is supposed, not proved.
- Later on the same day, no answer was cut in 231 choices made by SuperJX itself, 71 of them while its window was captured without pause, and 60 with a
  receiving function held for 60 ms at one number message in four. The hold is thus not enough to cut an answer, and the cause is not known.
- The computer was a VMware virtual machine, to which the USB interface, an RME Babyface Pro, was given. The owner supposes that this sharing
  causes the delay. No trial was made on a computer without a virtual machine.
- The choice of the same Patch again gave the whole answer.
