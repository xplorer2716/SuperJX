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
