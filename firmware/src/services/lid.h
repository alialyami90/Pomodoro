// Lid sensor: hall switch next to the cover magnet (enclosure spec), debounced.
#pragma once

namespace services {

// Returns true if the lid is closed at boot.
bool lidBegin();
// Returns true when the debounced state changed; `closed` holds the new state.
bool lidPoll(bool& closed);

}  // namespace services
