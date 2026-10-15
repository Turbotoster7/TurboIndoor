// Copy this file to broker.hpp and fill in your broker. broker.hpp is in .gitignore,
// so the password never ends up on GitHub.
#pragma once
#include <cstdint>
constexpr const char* brokerURL = "";
constexpr const char* brokerUser = "";
constexpr const char* brokerPass = "";
// Standard MQTT port (8883 with TLS). 1880 is the Node-RED web panel, not the broker.
// Used only when brokerURL has no port, e.g. "mqtt://192.168.1.10"
constexpr const uint32_t port = 1883;
// potem przerobić na handlera as/chipid
constexpr const char* topic = "";
// tutaj ma byc po chipid
constexpr const char* pubtopic = "";