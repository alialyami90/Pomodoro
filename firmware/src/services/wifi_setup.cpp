#include "wifi_setup.h"

#include <Arduino.h>
#include <DNSServer.h>
#include <Preferences.h>
#include <WebServer.h>
#include <WiFi.h>
#include <esp_sntp.h>
#include <time.h>

#include "clock.h"

namespace services {

namespace {

constexpr uint32_t kSetupTimeoutMs = 10u * 60u * 1000u;
constexpr uint32_t kJoinTimeoutMs = 20u * 1000u;
constexpr uint32_t kNtpTimeoutMs = 15u * 1000u;
constexpr uint32_t kSyncEveryMs = 24u * 3600u * 1000u;
constexpr uint32_t kRetryMs = 60u * 60u * 1000u;  // after a failed daily sync

enum class State : uint8_t { Off, Portal, Joining, Syncing };

Preferences prefs;  // namespace "wifi": ssid, pass
WebServer* server = nullptr;
DNSServer* dns = nullptr;
State state = State::Off;
uint32_t stateAtMs = 0;
uint32_t setupAtMs = 0;
uint32_t lastSyncMs = 0;
bool everSynced = false;
bool syncedFlag = false;
bool joinPending = false;  // join after the portal's "Saved" page went out
uint32_t joinAtMs = 0;
bool syncAllowed = true;   // the app allows the daily sync (not during a focus)
bool failedFlag = false;   // a join or sync failed (the app may open the portal)
bool closedFlag = false;   // the setup portal closed (the app leaves Welcome)
bool closedTimedOut = false;  // ... after 10 minutes with no phone (Phone setup timed out)
bool portalAfterJoin = false;  // keep the portal open after a join attempt from it
char ssid[33] = "";
char pass[65] = "";
String networksHtml;

String esc(const String& s) {
  String o;
  o.reserve(s.length() + 8);
  for (size_t i = 0; i < s.length(); ++i) {
    const char c = s[i];
    if (c == '&') o += "&amp;";
    else if (c == '<') o += "&lt;";
    else if (c == '>') o += "&gt;";
    else if (c == '"') o += "&quot;";
    else if (c == '\'') o += "&#39;";
    else o += c;
  }
  return o;
}

// The page asks the phone for its time zone and turns the phone's own UTC
// offsets over this year into a POSIX TZ rule, so the device needs no zone table.
const char kPage1[] PROGMEM = R"HTML(<!doctype html><html><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1"><title>Flora of Focus</title>
<style>body{font-family:Georgia,serif;background:#F6F1E6;color:#2F52A0;max-width:28em;margin:2em auto;padding:0 1em}
h1{font-style:italic;font-weight:600}label{font:600 12px monospace;letter-spacing:.08em;display:block;margin-top:1.2em}
input,select{width:100%;font-size:16px;padding:.5em;border:1px solid #2F52A0;background:#fff;box-sizing:border-box}
button{margin-top:1.6em;width:100%;font-size:17px;padding:.7em;border:0;border-radius:2em;background:#2F52A0;color:#F6F1E6}
small{color:#1E2F5C}</style></head><body><h1>Flora of Focus</h1>
<p>Pick your Wi-Fi so the herbarium can learn the time. It only connects once a day to set its clock.</p>
<form method="post" action="/save"><label>NETWORK</label><select name="ssid">)HTML";

const char kPage2[] PROGMEM = R"HTML(</select><label>OR TYPE IT</label><input name="ssid2" maxlength="32">
<label>PASSWORD</label><input name="pass" type="password" maxlength="64">
<label>TIME ZONE</label><input name="tzname" id="tzname" readonly><small>From this phone.</small>
<input type="hidden" name="tz" id="tz"><button>Save</button></form>
<script>
function p2(n){return String(n).padStart(2,'0')}
function posix(){
 var y=new Date().getFullYear(),off=function(t){return -new Date(t).getTimezoneOffset()};
 var a=off(Date.UTC(y,0,1)),b=off(Date.UTC(y,6,1)),std=Math.min(a,b),dst=Math.max(a,b);
 var f=function(m){var w=-m,s=w<0?'-':'',x=Math.abs(w);return s+Math.floor(x/60)+(x%60?':'+p2(x%60):'')};
 if(std==dst)return 'LST'+f(std);
 var tr=[],prev=off(Date.UTC(y,0,1));
 for(var t=Date.UTC(y,0,1);t<Date.UTC(y+1,0,1);t+=1800e3){var o=off(t);if(o!=prev){tr.push({t:t,from:prev,to:o});prev=o}}
 var r=function(x){var l=new Date(x.t+x.from*60e3),mo=l.getUTCMonth()+1,d=l.getUTCDate(),
  dim=new Date(Date.UTC(l.getUTCFullYear(),mo,0)).getUTCDate(),wk=d+7>dim?5:Math.ceil(d/7);
  return 'M'+mo+'.'+wk+'.'+l.getUTCDay()+'/'+l.getUTCHours()+(l.getUTCMinutes()?':'+p2(l.getUTCMinutes()):'')};
 var s=tr.filter(function(x){return x.to==dst})[0],e=tr.filter(function(x){return x.to==std})[0];
 if(!s||!e)return 'LST'+f(std);
 return 'LST'+f(std)+'LDT'+f(dst)+','+r(s)+','+r(e)}
document.getElementById('tz').value=posix();
document.getElementById('tzname').value=Intl.DateTimeFormat().resolvedOptions().timeZone||'';
</script></body></html>)HTML";

const char kSaved[] PROGMEM = R"HTML(<!doctype html><html><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1"><title>Flora of Focus</title>
<style>body{font-family:Georgia,serif;background:#F6F1E6;color:#2F52A0;max-width:28em;margin:2em auto;padding:0 1em}</style>
</head><body><h1><i>Saved.</i></h1><p>The herbarium is joining your Wi-Fi to set its clock. You can close this page.
If the screen still says it doesn't know the time, join <b>herbarium-setup</b> again and check the password.</p></body></html>)HTML";

bool validTz(const String& tz) {
  if (tz.length() == 0 || tz.length() > 60) return false;
  for (size_t i = 0; i < tz.length(); ++i) {
    const char c = tz[i];
    if (!(isalnum(static_cast<unsigned char>(c)) || c == ',' || c == '.' || c == ':' || c == '/' || c == '+' ||
          c == '-'))
      return false;
  }
  return true;
}

bool scanPending = false;

// Async scan: the tap that opens setup must not freeze the screen.
void collectScan() {
  const int n = WiFi.scanComplete();
  if (n == WIFI_SCAN_RUNNING) return;
  scanPending = false;
  if (n < 0) return;  // failed: the page still has the "type it" field
  networksHtml = "";
  for (int i = 0; i < n && i < 20; ++i) {
    const String s = WiFi.SSID(i);
    if (s.length() == 0) continue;
    networksHtml += "<option>" + esc(s) + "</option>";
  }
  WiFi.scanDelete();
}

void handleRoot() {
  String page = FPSTR(kPage1);
  page += networksHtml;
  page += FPSTR(kPage2);
  server->send(200, "text/html", page);
}

void beginJoin();

void handleSave() {
  String s = server->arg("ssid2");
  if (s.length() == 0) s = server->arg("ssid");
  const String p = server->arg("pass");
  const String tz = server->arg("tz");
  const String tzName = server->arg("tzname");
  if (s.length() == 0 || s.length() > 32 || p.length() > 64) {
    server->send(400, "text/plain", "Network name missing or too long.");
    return;
  }
  strncpy(ssid, s.c_str(), sizeof(ssid) - 1);
  strncpy(pass, p.c_str(), sizeof(pass) - 1);
  prefs.putString("ssid", ssid);
  prefs.putString("pass", pass);
  if (validTz(tz)) clockSetZone(tz.c_str(), tzName.substring(0, 39).c_str());
  server->send(200, "text/html", FPSTR(kSaved));
  portalAfterJoin = true;
  // Joining can move the access point to another channel; give the phone
  // time to get the "Saved" page first (review F19).
  joinAtMs = millis();  // elapsed times only: join 1.5 s from here
  joinPending = true;
}

void stopPortal() {
  closedFlag = true;
  joinPending = false;  // a join armed by a save never outlives its portal (F19)
  if (server) {
    server->stop();
    delete server;
    server = nullptr;
  }
  if (dns) {
    dns->stop();
    delete dns;
    dns = nullptr;
  }
  WiFi.softAPdisconnect(true);
}

void radioOff() {
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);
}

void beginJoin() {
  if (!ssid[0]) return;
  WiFi.mode(server ? WIFI_AP_STA : WIFI_STA);
  WiFi.begin(ssid, pass);
  state = State::Joining;
  stateAtMs = millis();
}

void finish(bool ok) {
  if (esp_sntp_enabled()) esp_sntp_stop();  // no background retries; the next configTime() starts clean
  if (ok) {
    everSynced = true;
    syncedFlag = true;
    lastSyncMs = millis();
  } else {
    lastSyncMs = millis() - kSyncEveryMs + kRetryMs;  // try again in an hour
    failedFlag = true;
  }
  if (server && (ok || !portalAfterJoin)) stopPortal();
  if (server) {
    state = State::Portal;  // wrong password: keep the portal open for another try
    WiFi.disconnect(false);
    WiFi.mode(WIFI_AP);
  } else {
    state = State::Off;
    radioOff();
  }
  portalAfterJoin = false;
}

}  // namespace

void wifiBegin() {
  prefs.begin("wifi", false);
  prefs.getString("ssid", ssid, sizeof(ssid));
  prefs.getString("pass", pass, sizeof(pass));
  WiFi.persistent(false);  // our own copy in "wifi"; don't write the driver's on every begin
  radioOff();
  // Sync at most daily, across reboots too: count from the last sync saved in NVS.
  // With no valid clock (or no record), sync shortly after boot.
  const int64_t last = prefs.getLong64("last", 0);
  const int64_t now = clockUtcNow();
  int64_t waitS = 5;
  if (clockValid() && last > 0 && now >= last && now - last < 24 * 3600) waitS = 24 * 3600 - (now - last);
  lastSyncMs = millis() - kSyncEveryMs + static_cast<uint32_t>(waitS * 1000);
}

void wifiStartSetup() {
  if (server) {
    setupAtMs = millis();
    return;
  }
  joinPending = false;  // a fresh portal never inherits a join from an old one
  WiFi.mode(WIFI_AP_STA);
  networksHtml = "";
  WiFi.scanNetworks(true);
  scanPending = true;
  WiFi.softAP(kSetupApName);
  dns = new DNSServer();
  dns->start(53, "*", WiFi.softAPIP());
  server = new WebServer(80);
  server->on("/", HTTP_GET, handleRoot);
  server->on("/save", HTTP_POST, handleSave);
  server->onNotFound(handleRoot);  // captive portal: every URL shows the form
  server->begin();
  state = State::Portal;
  setupAtMs = millis();
}

void wifiStopSetup() {
  if (!server) return;
  stopPortal();
  if (state == State::Portal) {
    state = State::Off;
    radioOff();
  }
}

bool wifiSetupActive() { return server != nullptr; }

void wifiPoll() {
  const uint32_t now = millis();
  if (scanPending) collectScan();
  if (server) {
    dns->processNextRequest();
    server->handleClient();
    if (state == State::Portal && now - setupAtMs > kSetupTimeoutMs) {
      wifiStopSetup();
      closedTimedOut = true;  // nobody sent anything: the app shows Phone setup timed out
    }
  }
  switch (state) {
    case State::Off:
      if (syncAllowed && ssid[0] && now - lastSyncMs >= kSyncEveryMs) beginJoin();
      break;
    case State::Portal:
      if (joinPending && now - joinAtMs >= 1500u) {
        joinPending = false;
        beginJoin();
      }
      break;
    case State::Joining:
      if (WiFi.status() == WL_CONNECTED) {
        // The system clock is already past 2026 after the first sync, so only
        // the SNTP status says a fresh answer came in (review F6).
        sntp_set_sync_status(SNTP_SYNC_STATUS_RESET);
        configTime(0, 0, "pool.ntp.org", "time.google.com");  // UTC; the zone is applied locally
        state = State::Syncing;
        stateAtMs = now;
      } else if (now - stateAtMs > kJoinTimeoutMs) {
        Serial.println("wifi: could not join");
        finish(false);
      }
      break;
    case State::Syncing: {
      const time_t t = time(nullptr);
      if (sntp_get_sync_status() == SNTP_SYNC_STATUS_COMPLETED && t > 1767225600) {
        clockSetUtc(static_cast<int64_t>(t));
        clockRestoreZone();  // configTime() replaced TZ with UTC
        prefs.putLong64("last", static_cast<int64_t>(t));  // "at most daily" survives reboots
        Serial.println("wifi: clock synced");
        finish(true);
      } else if (now - stateAtMs > kNtpTimeoutMs) {
        Serial.println("wifi: no answer from NTP");
        finish(false);
      }
      break;
    }
  }
}

bool wifiBusy() { return state != State::Off || scanPending; }

const char* wifiName() { return ssid; }

void wifiAllowSync(bool allowed) { syncAllowed = allowed; }

bool wifiTakeSyncFailed() {
  const bool f = failedFlag;
  failedFlag = false;
  return f;
}

bool wifiTakeSetupClosed(bool* timedOut) {
  const bool f = closedFlag;
  if (timedOut) *timedOut = closedTimedOut;
  closedFlag = false;
  closedTimedOut = false;
  return f;
}

uint32_t wifiSetupMsLeft() {
  if (!server) return 0;
  const uint32_t gone = millis() - setupAtMs;
  return gone >= kSetupTimeoutMs ? 0 : kSetupTimeoutMs - gone;
}

bool wifiTakeClockSynced() {
  const bool f = syncedFlag;
  syncedFlag = false;
  return f;
}

}  // namespace services
