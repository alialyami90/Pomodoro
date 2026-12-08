// Plays the short UI sounds through I2S -> PCM5101 -> speaker, on its own task
// so the screen never stalls. Gains follow docs/ui/build-notes.md.
#pragma once
#include <stdint.h>

#include "app/app.h"
#include "core/settings.h"

namespace services {

bool soundBegin();
// Queue a sound; ignored if chime is off. `lidClosed` raises the gain so the
// bell is heard through the closed book.
void soundPlay(app::Sound s, core::Chime chime, bool lidClosed);
// True while a sound plays or I2S is still running (about 1 s after it).
bool soundBusy();

}  // namespace services
