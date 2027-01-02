# FujiHeatPump (bundled)

Copy of [unreality/FujiHeatPump](https://github.com/unreality/FujiHeatPump)
(commit 72e00ec, MIT License, see LICENSE) with these changes for Fuji-Atom:

- an `onFrame` callback that receives every frame read from the bus,
  used for feature auto-detection and for the diagnostic log of unknown bits
- `updateFields` is initialized: a random value could send a write after power on
- a write repeats the fields sent in the last seconds that the unit has not reported yet, not to undo them.
  A field sent twice in that time is repeated until the time is over
- a write waits for a frame with a valid mode (up to three frames)
- the message type is read from four bits, they were two. Types above 2 get no answer, before they were
  taken for another type
- a write sends the sensor bit of the wired remote and the horizontal swing (byte 5, bits 7 and 4) as read from
  the bus, they were always zero. As Master the sensor bit stays zero: the Atom has no sensor

Changes are marked with `[Fuji-Atom]`.
