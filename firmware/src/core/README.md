Timer state machine, plate records and day history. Plain C++17 with no Arduino or
hardware includes, so everything here builds and runs in `pio test -e native`.

| File | What it does |
|---|---|
| `civil.h` | Calendar math on local time; the 4 AM day boundary (`logicalDay`). |
| `settings.h` | Settings with the spec's ranges and steppers. |
| `timer.*` | Ready / Focus / Paused / Pressed / break state machine on a millis() clock. |
| `species.*` | The 32 plants (tiers, windows, rules) and the picker: met milestones and feats first, window plants with chances and guarantees, then a weighted pool; misprint and paw-print rolls. |
| `history.*` | Sessions, day summaries, year totals, streaks, per-plant counts and the feat queue, re-dating of sessions saved on the unset clock, and the flash blob format. |
| `wrapups.*` | When the day, week, month and year wrap-ups show themselves. |

Run the tests with `pio test -e native` from `firmware/`.
