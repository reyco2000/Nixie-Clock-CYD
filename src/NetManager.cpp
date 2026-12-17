#include "NetManager.h"
#include <algorithm>
#include <esp_wifi.h>
#include "core/ClockMath.h"

static const char* AP_NAME = "NixieClock-AP";
static const uint32_t RETRY_MS = 30000;

// Written by the WiFi event task, read by loop().
static volatile bool gotIp = false;
static volatile bool dropped = false;
static volatile uint8_t dropReason = 0;
static volatile uint8_t authFailures = 0;

static bool isAuthFailure(uint8_t reason) {
  return reason == WIFI_REASON_AUTH_FAIL || reason == WIFI_REASON_4WAY_HANDSHAKE_TIMEOUT ||
         reason == WIFI_REASON_HANDSHAKE_TIMEOUT;
}

static void onWifiEvent(arduino_event_id_t id, arduino_event_info_t info) {
  if (id == ARDUINO_EVENT_WIFI_STA_GOT_IP) {
    gotIp = true;
  } else if (id == ARDUINO_EVENT_WIFI_STA_DISCONNECTED) {
    gotIp = false;
    uint8_t reason = info.wifi_sta_disconnected.reason;
    if (reason == WIFI_REASON_ASSOC_LEAVE) return;
    dropReason = reason;
    if (isAuthFailure(reason)) authFailures++;
    dropped = true;
  }
}

void NetManager::begin() {
  WiFi.onEvent(onWifiEvent);
  WiFi.setAutoReconnect(false);
  WiFi.mode(WIFI_STA);

  if (!settings.importDone) {
    wifi_config_t old;
    if (!settings.hasWifi() && esp_wifi_get_config(WIFI_IF_STA, &old) == ESP_OK && old.sta.ssid[0]) {
      char s[33] = {0}, p[65] = {0};
      memcpy(s, old.sta.ssid, 32);
      memcpy(p, old.sta.password, 64);
      settings.saveWifi(s, p);
    }
    settings.markImportDone();
  }
  // From here the WiFi driver's own storage is unused; Settings is the record.
  esp_wifi_set_storage(WIFI_STORAGE_RAM);

  wm.setDebugOutput(false);
  wm.setConfigPortalBlocking(false);
  wm.setConfigPortalTimeout(0);
  wm.setTitle("Nixie Clock");
  std::vector<const char*> menu = {"wifi"};
  wm.setMenu(menu);
  wm.setWebServerCallback([this] { installPages(); });
}

bool NetManager::connected() const { return gotIp && !attempt.active(); }

void NetManager::connectSaved() {
  if (settings.hasWifi()) start(settings.ssid, settings.pass, false);
}

void NetManager::tryNew(const String& newSsid, const String& newPass) { start(newSsid, newPass, true); }

void NetManager::abandon() {
  attempt.cancel();
  result = NetResult::None;
  phonePending = false;
  isNew = false;
  if (!gotIp) WiFi.disconnect();
  idleSince = millis();
}

void NetManager::start(const String& newSsid, const String& newPass, bool asNew) {
  if (scanning) {
    esp_wifi_scan_stop();
    scanning = false;
  }
  ssid = newSsid;
  pass = newPass;
  isNew = asNew;
  result = NetResult::None;
  WiFi.disconnect();
  // begin() does nothing if the old link still looks up.
  for (int i = 0; i < 20 && WiFi.status() == WL_CONNECTED; i++) delay(10);
  gotIp = dropped = false;
  dropReason = authFailures = 0;
  rejoinAt = 0;
  attempt.start(millis());
  join();
}

void NetManager::join() { WiFi.begin(ssid.c_str(), pass.length() ? pass.c_str() : nullptr); }

void NetManager::loop() {
  uint32_t now = millis();

  // While the touchscreen's choice is connecting the phone still gets its status page.
  if (portalOpen) wm.process();

  // A short delay lets the phone receive its page before the radio changes channel.
  if (phonePending && now - phoneAt > 1500) {
    phonePending = false;
    if (!(busy() && isNew)) {
      start(ssid, pass, true);
      if (onPhoneConnect) onPhoneConnect();
    }
  }

  if (attempt.active()) {
    if (dropped) {
      dropped = false;
      rejoinAt = now + 1000;
    }
    if (rejoinAt && int32_t(now - rejoinAt) >= 0) {
      rejoinAt = 0;
      join();
    }
    AttemptState state = attempt.poll(gotIp, now);
    if (state == AttemptState::Running && authFailures >= 2) {
      attempt.cancel();
      state = AttemptState::Failed;
    }
    if (state == AttemptState::Succeeded) {
      if (isNew) settings.saveWifi(ssid, pass);
      lastFailed = false;
      result = NetResult::Connected;
    } else if (state == AttemptState::Failed) {
      WiFi.disconnect();
      lastFailed = true;
      result = NetResult::Failed;
    }
    idleSince = now;
    return;
  }

  if (gotIp || phonePending) idleSince = now;
  if (autoRetry && !scanning && settings.hasWifi() && now - idleSince >= RETRY_MS) connectSaved();
}

NetResult NetManager::takeResult() {
  NetResult r = result;
  result = NetResult::None;
  return r;
}

const char* NetManager::failureText() const {
  if (isAuthFailure(dropReason)) return "Wrong password?";
  if (dropReason == WIFI_REASON_NO_AP_FOUND) return "Network not found";
  return "No answer from the network";
}

void NetManager::startPortal() {
  if (portalOpen) return;
  tzField.reserve(3000);
  tzField = "<label for='tz'>Timezone</label><select name='tz' id='tz'>";
  for (int i = 0; i < TIMEZONE_COUNT; i++) {
    char name[12], option[64];
    formatTimezone(TIMEZONES[i], name, sizeof name);
    snprintf(option, sizeof option, "<option value='%d'%s>%s</option>", TIMEZONES[i],
             TIMEZONES[i] == settings.tzMinutes ? " selected" : "", name);
    tzField += option;
  }
  tzField += "</select>";
  // WiFiManager cannot remove a parameter, so it is added once and reads tzField each time.
  if (!tzParam) {
    tzParam.reset(new WiFiManagerParameter(tzField.c_str()));
    wm.addParameter(tzParam.get());
  }
  wm.startConfigPortal(AP_NAME);
  portalOpen = true;
}

void NetManager::stopPortal() {
  if (!portalOpen) return;
  portalOpen = phonePending = false;
  wm.stopConfigPortal();
}

void NetManager::installPages() {
  wm.server->on("/wifisave", [this] { handleSave(); });
  wm.server->on("/result", [this] {
    const char* text = phonePending || (busy() && isNew) ? "wait" : gotIp ? "ok" : lastFailed ? failureText() : "wait";
    wm.server->send(200, "text/plain", text);
  });
  // The AP is open, so the maintenance pages are closed off.
  for (const char* path : {"/erase", "/restart", "/exit", "/close", "/update", "/u"}) {
    wm.server->on(path, [this] {
      wm.server->sendHeader("Location", "/");
      wm.server->send(302, "text/plain", "");
    });
  }
}

void NetManager::handleSave() {
  String newSsid = wm.server->arg("s");
  String newPass = wm.server->arg("p");
  int tz = wm.server->arg("tz").toInt();
  if (wm.server->hasArg("tz") && timezoneIndex(tz) >= 0 && onPhoneTimezone) onPhoneTimezone(tz);

  if (newSsid.length() == 0) {
    wm.server->send(200, "text/html", "<h2>Timezone saved</h2><a href='/wifi'>Back</a>");
    return;
  }
  if (newSsid.length() > 32 || newPass.length() > 64 || (busy() && isNew)) {
    wm.server->send(200, "text/html", "<h2>Not accepted</h2>The clock is busy or the text is too long. <a href='/wifi'>Back</a>");
    return;
  }
  attempt.cancel();
  ssid = newSsid;
  pass = newPass;
  isNew = true;
  phonePending = true;
  lastFailed = false;
  phoneAt = millis();
  wm.server->send(200, "text/html",
                  "<meta name='viewport' content='width=device-width'><body style='font-family:sans-serif'>"
                  "<h2 id='m'>Connecting...</h2><p>Look at the clock if this page stops.</p><a href='/wifi'>Back</a>"
                  "<script>setInterval(function(){fetch('/result').then(function(r){return r.text()}).then(function(t){"
                  "if(t!='wait')document.getElementById('m').textContent=t=='ok'?'Connected!':t})"
                  ".catch(function(){})},1500)</script>");
}

void NetManager::startScan() {
  if (scanning || (busy() && isNew)) return;
  if (busy()) abandon();  // The radio cannot scan while retrying the saved network
  scanning = WiFi.scanNetworks(true) != WIFI_SCAN_FAILED;
}

bool NetManager::takeScan(std::vector<NetInfo>& out) {
  if (!scanning) return false;
  int n = WiFi.scanComplete();
  if (n == WIFI_SCAN_RUNNING) return false;
  scanning = false;
  out.clear();
  for (int i = 0; i < n; i++) {
    NetInfo net = {WiFi.SSID(i), WiFi.RSSI(i), WiFi.encryptionType(i) != WIFI_AUTH_OPEN};
    if (net.ssid.length() == 0) continue;
    bool known = false;
    for (NetInfo& o : out) {
      if (o.ssid != net.ssid) continue;
      known = true;
      if (net.rssi > o.rssi) o.rssi = net.rssi;
    }
    if (!known) out.push_back(net);
  }
  std::sort(out.begin(), out.end(), [](const NetInfo& a, const NetInfo& b) { return a.rssi > b.rssi; });
  if (out.size() > 15) out.resize(15);
  return true;
}
