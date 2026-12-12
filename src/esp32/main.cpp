// auto-artnet ESP32-C3 firmware: joins Wi-Fi, drives an Art-Net node
// (e.g. AIR2DMX) and serves the shared web UI on port 80.

#include <Arduino.h>
#include <ESPmDNS.h>
#include <WebServer.h>
#include <WiFi.h>

#include <auto_artnet/App.h>
#include <auto_artnet/ArtNetProtocol.h>

#include "EspPlatform.h"

#if __has_include("secrets.h")
#include "secrets.h"
#else
#warning "include/secrets.h missing - copy secrets.example.h"
#include "secrets.example.h"
#endif

#ifndef AUTO_ARTNET_HOSTNAME
#define AUTO_ARTNET_HOSTNAME "auto-artnet"
#endif
// Central Europe with DST; see the POSIX TZ format for other zones.
#ifndef AUTO_ARTNET_TIMEZONE
#define AUTO_ARTNET_TIMEZONE "CET-1CEST,M3.5.0,M10.5.0/3"
#endif
#ifndef AUTO_ARTNET_NTP_SERVER
#define AUTO_ARTNET_NTP_SERVER "de.pool.ntp.org"
#endif

using namespace auto_artnet;
using namespace auto_artnet::esp32;

// ── A/B firmware boot state (global for WebApi) ──────────────
uint8_t g_active_slot = 0;
uint8_t g_upload_slot = 1;
uint16_t g_boot_counter = 0;
bool g_wifi_connected = false;
void (*g_restart_fn)() = nullptr;

namespace {

EspUdpSocket udp(kArtNetPort);
EspClock systemClock;  // not "clock": collides with ::clock()
NvsSettingsStore store;
EspHost host(AUTO_ARTNET_HOSTNAME);
App app(udp, systemClock, store, host);
WebServer server(80);
bool wasConnected = false;

static void restartEsp()
{
    ESP.restart();
    while (true) {}
}

const char* methodName(HTTPMethod method)
{
    switch (method) {
    case HTTP_GET: return "GET";
    case HTTP_POST: return "POST";
    case HTTP_PUT: return "PUT";
    case HTTP_DELETE: return "DELETE";
    default: return "OTHER";
    }
}

// Every request goes through the shared WebApi router.
void handleRequest()
{
    HttpRequest request;
    request.method = methodName(server.method());
    request.path = server.uri().c_str();
    // WebServer exposes non-form bodies as the "plain" argument.
    if (server.hasArg("plain")) request.body = server.arg("plain").c_str();

    const HttpResponse response = app.handleHttp(request);
    server.sendHeader("Cache-Control", "no-store");
    server.setContentLength(response.size());
    server.send(response.status, response.contentType, "");
    server.sendContent(response.data(), response.size());
}

void onConnected()
{
    g_wifi_connected = true;
    Serial.printf("Wi-Fi connected, IP %s, web UI http://%s.local/\n",
                  WiFi.localIP().toString().c_str(), AUTO_ARTNET_HOSTNAME);
    MDNS.begin(AUTO_ARTNET_HOSTNAME);
    MDNS.addService("http", "tcp", 80);
}

// A/B firmware boot state management
void processBootState()
{
    BootStateStore bootStore;
    BootStateStore::BootState state;
    bool hadState = bootStore.load(state);

    // Increment boot counter on every boot
    state.boot_counter++;

    // Check if we've had too many consecutive boot failures - auto-rollback
    if (state.boot_counter > 5) {
        Serial.println("Boot failure threshold reached - switching to backup slot");
        state.active_slot = 1 - state.active_slot;
        state.upload_slot = state.active_slot == 0 ? 1 : 0;
        state.boot_counter = 0;
        bootStore.save(state);
        Serial.printf("Rebooting to slot %d\n", state.active_slot);
        ESP.restart();
        while (true) {}
    }

    // Restore active/upload slots from NVS
    g_active_slot = state.active_slot;
    g_upload_slot = state.upload_slot;
    g_boot_counter = state.boot_counter;

    // Reset boot counter on first successful Wi-Fi connect
    // (we do this in the loop after onConnected() fires)

    if (!hadState) {
        Serial.printf("A/B: fresh start - active=slot%d upload=slot%d\n",
                       g_active_slot, g_upload_slot);
    } else {
        Serial.printf("A/B: loaded state - active=slot%d upload=slot%d boot=%d\n",
                       g_active_slot, g_upload_slot, g_boot_counter);
    }
}

void resetBootCounter()
{
    // Called after successful Wi-Fi connect to mark the boot as healthy
    if (g_boot_counter > 0) {
        g_boot_counter = 0;
        BootStateStore bootStore;
        BootStateStore::BootState state;
        bootStore.load(state);
        state.boot_counter = 0;
        bootStore.save(state);
    }
}

} // namespace

void setup()
{
    Serial.begin(115200);
    delay(200);
    Serial.println("\nauto-artnet starting");

    // Process A/B boot state before anything else
    processBootState();

    // Register restart callback
    g_restart_fn = restartEsp;

    WiFi.mode(WIFI_STA);
    WiFi.setHostname(AUTO_ARTNET_HOSTNAME);
    // Modem sleep adds up to ~100 ms latency per frame; keep it off.
    WiFi.setSleep(false);
    WiFi.setAutoReconnect(true);
    WiFi.begin(AUTO_ARTNET_WIFI_SSID, AUTO_ARTNET_WIFI_PASSWORD);

    systemClock.begin(AUTO_ARTNET_TIMEZONE, AUTO_ARTNET_NTP_SERVER);
    app.begin();

    // The shared WebApi router handles every path; onNotFound is the
    // catch-all. Registering the known routes too keeps the core from
    // logging "request handler not found" for normal traffic (it logs
    // that before falling back, and the fallback serves the request).
    static const char* const routes[] = {
        "/", "/api/state", "/api/config", "/api/color", "/api/fade",
        "/api/discover", "/api/system/status", "/api/system/switch",
        "/api/system/swap-upload", "/api/system/factory-reset",
    };
    for (const char* path : routes) server.on(path, handleRequest);
    server.onNotFound(handleRequest);
    server.begin();
}

void loop()
{
    const bool connected = WiFi.status() == WL_CONNECTED;
    if (connected && !wasConnected) {
        onConnected();
        resetBootCounter();  // mark boot as healthy
    }
    wasConnected = connected;

    app.loop();
    server.handleClient();
    delay(1);  // yield to the Wi-Fi task
}
