// Wi-Fi: the setup portal (access point "herbarium-setup" with a captive page
// that takes the network and the phone's time zone) and the daily NTP sync.
// Wi-Fi is off the rest of the time.
#pragma once
#include <stdint.h>

namespace services {

constexpr const char* kSetupApName = "herbarium-setup";

void wifiBegin();
// Opens the access point and portal for up to 10 minutes.
void wifiStartSetup();
void wifiStopSetup();
bool wifiSetupActive();
// True while the radio is in use (portal, scan, join or sync): no light sleep then.
bool wifiBusy();
// Call from loop(): serves the portal, joins the network, syncs the clock.
void wifiPoll();
// Saved network name, "" when not set.
const char* wifiName();
// True once after each successful clock sync (the app redraws, leaves Welcome).
bool wifiTakeClockSynced();
// Join the saved network and sync now (the clock was lost, review F7).
void wifiSyncSoon();
// True once after a join or sync failed.
bool wifiTakeSyncFailed();
// True once after the setup portal closed (timeout, or a successful join).
bool wifiTakeSetupClosed();

}  // namespace services
