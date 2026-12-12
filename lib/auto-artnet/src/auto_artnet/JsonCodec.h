#pragma once

// ArduinoJson mapping of the core types. Internal to the library;
// shared by Settings (persistence) and WebApi (HTTP bodies).

#include <string>

#include <ArduinoJson.h>

#include "ArtNetProtocol.h"
#include "Keyframe.h"
#include "Settings.h"

namespace auto_artnet {

void writeColor(JsonObject out, const Color& color);
// Missing channels keep their value; values are clamped to 0...255.
bool readColor(JsonVariantConst in, Color& color);

void writeFade(JsonObject out, const Fade& fade);
bool readFade(JsonVariantConst in, Fade& fade, std::string& error);

void writeKeyframeAnimation(JsonObject out, const KeyframeAnimation& anim);
bool readKeyframeAnimation(JsonVariantConst in, KeyframeAnimation& anim,
                           std::string& error);

void writeSettings(JsonObject out, const Settings& s);
bool readSettings(JsonObjectConst in, Settings& s, std::string& error);

void writeNode(JsonObject out, const ArtNetNode& node);

} // namespace auto_artnet
