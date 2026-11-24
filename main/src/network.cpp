#include "network.h"
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>

namespace {

const char* kApSsid = "ESP32-Sulari-Setup";
const char* kApPassword = "setup1234"; // WPA2 AP requires >=8 chars

enum class ConfigPhase {
    kIdle,
    kStartingAp,
    kApReady,
    kPhoneConnected,
    kCredentialsSaved,
    kConnecting,
    kConnected,
    kConnectFailed,
};

const char* PhaseText(ConfigPhase phase) {
    switch (phase) {
        case ConfigPhase::kStartingAp:       return "AP START";
        case ConfigPhase::kApReady:          return "AP READY";
        case ConfigPhase::kPhoneConnected:   return "PHONE OK";
        case ConfigPhase::kCredentialsSaved: return "SAVED";
        case ConfigPhase::kConnecting:       return "CONNECTING";
        case ConfigPhase::kConnected:        return "CONNECTED";
        case ConfigPhase::kConnectFailed:    return "CONN FAIL";
        default:                             return "IDLE";
    }
}

const byte kDnsPort = 53;

WebServer server(80);
DNSServer dnsServer;
ConfigPhase configPhase = ConfigPhase::kIdle;

// Only valid while config mode is active - the web handlers below need to
// reach DataHandler, but can't take a parameter (WebServer calls them with
// a fixed signature), so this is how they get it.
DataHandler* activeDataHandler = nullptr;

void HandleRoot() {
    String currentSsid = (activeDataHandler != nullptr) ? activeDataHandler->GetNetworkSsid() : "";

    String page = "<html><body><h3>Sulari Wi-Fi setup</h3><p>Saved network: ";
    page += currentSsid.length() ? currentSsid : String("(none)");
    page += "</p><form method='POST' action='/save'>";
    page += "SSID:<br><input name='ssid' maxlength='32'><br>";
    page += "Password:<br><input name='password' type='password' maxlength='64'><br><br>";
    page += "<input type='submit' value='Save'></form></body></html>";

    server.send(200, "text/html", page);
}

void HandleSave() {
    String ssid = server.arg("ssid");
    String password = server.arg("password");

    if (ssid.length() == 0 || activeDataHandler == nullptr) {
        server.send(400, "text/plain", "SSID required");
        return;
    }

    activeDataHandler->AddNetwork(ssid, password);
    server.send(200, "text/html", "<html><body>Saved. Trying to connect now - check the device screen.</body></html>");

    WiFi.begin(ssid.c_str(), password.c_str());
    configPhase = ConfigPhase::kConnecting;
}

} // namespace

Network::Network() : dataHandler(nullptr), configModeActive(false) {
}

void Network::Setup(DataHandler* dataHandlerIn) {
    dataHandler = dataHandlerIn;

    // We keep credentials in our own NVS namespace via DataHandler, so
    // there's no need to also wear down the Wi-Fi driver's own flash-backed
    // config store on every WiFi.begin() call.
    WiFi.persistent(false);

    // Stay off by default - station mode only comes up on demand, via
    // ConnectStation() (a sync attempt) or StartConfigMode() (Maintenance,
    // for provisioning).
    WiFi.mode(WIFI_OFF);
}

bool Network::IsConnected() {
    return WiFi.status() == WL_CONNECTED;
}

bool Network::ConnectStation(unsigned long timeoutMs) {
    if (dataHandler == nullptr || !dataHandler->HasNetwork()) return false;

    WiFi.mode(WIFI_STA);
    WiFi.begin(dataHandler->GetNetworkSsid().c_str(), dataHandler->GetNetworkPassword().c_str());

    unsigned long start = millis();
    while (WiFi.status() != WL_CONNECTED && (millis() - start) < timeoutMs) {
        delay(100);
    }

    return WiFi.status() == WL_CONNECTED;
}

void Network::DisconnectStation() {
    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);
}

void Network::StartConfigMode() {
    activeDataHandler = dataHandler;
    configPhase = ConfigPhase::kStartingAp;
    configModeActive = true;

    WiFi.mode(WIFI_AP_STA); // keep any existing station connection alive while the AP is up
    WiFi.softAP(kApSsid, kApPassword);

    // Answer every DNS query from AP clients with our own IP, so typing any
    // address (or an OS's auto captive-portal check) lands on the config
    // page instead of needing to know/type 192.168.4.1.
    dnsServer.start(kDnsPort, "*", WiFi.softAPIP());

    server.on("/", HandleRoot);
    server.on("/save", HTTP_POST, HandleSave);
    server.begin();

    configPhase = ConfigPhase::kApReady;
}

void Network::UpdateConfigMode() {
    if (!configModeActive) return;

    dnsServer.processNextRequest();
    server.handleClient();

    if (configPhase == ConfigPhase::kApReady && WiFi.softAPgetStationNum() > 0) {
        configPhase = ConfigPhase::kPhoneConnected;
    } else if (configPhase == ConfigPhase::kConnecting) {
        if (WiFi.status() == WL_CONNECTED) {
            configPhase = ConfigPhase::kConnected;
        } else if (WiFi.status() == WL_CONNECT_FAILED) {
            configPhase = ConfigPhase::kConnectFailed;
        }
    }
}

void Network::StopConfigMode() {
    if (!configModeActive) return;

    server.stop();
    dnsServer.stop();
    WiFi.softAPdisconnect(true);
    WiFi.mode(WIFI_OFF); // stay off by default, same as Setup()

    configModeActive = false;
    configPhase = ConfigPhase::kIdle;
    activeDataHandler = nullptr;
}

bool Network::IsConfigModeActive() {
    return configModeActive;
}

String Network::GetConfigPhaseText() {
    return String(PhaseText(configPhase));
}
