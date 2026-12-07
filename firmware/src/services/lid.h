// Lid sensor: hall switch next to the cover magnet (enclosure spec), debounced.
#pragma once

namespace services {

void lidBegin();
// Returns true when the debounced state changed; `closed` holds the new state.
bool lidPoll(bool& closed);

}  // namespace services
