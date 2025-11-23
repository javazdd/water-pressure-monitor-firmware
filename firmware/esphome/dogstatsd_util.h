#pragma once
#ifdef ARDUINO_ARCH_ESP8266
#include <ESP8266WiFi.h>
#include <WiFiUdp.h>
#else
#include <WiFi.h>
#include <WiFiUdp.h>
#endif

inline void dogstatsd_send_metric(const std::string &host, int port,
                                  const std::string &metric, float value,
                                  const char *type, const std::string &tags) {
  if (host.empty() || port <= 0) return;
  IPAddress ip;
  if (!WiFi.hostByName(host.c_str(), ip)) return;
  static WiFiUDP udp;
  char buf[256];
  if (!tags.empty()) {
    snprintf(buf, sizeof(buf), "%s:%g|%s|#%s", metric.c_str(), (double) value, type, tags.c_str());
  } else {
    snprintf(buf, sizeof(buf), "%s:%g|%s", metric.c_str(), (double) value, type);
  }
  udp.beginPacket(ip, port);
  udp.write((uint8_t *) buf, strnlen(buf, sizeof(buf)));
  udp.endPacket();
}

inline void dogstatsd_send_gauge(const std::string &host, int port,
                                 const std::string &metric, float value,
                                 const std::string &tags = std::string()) {
  dogstatsd_send_metric(host, port, metric, value, "g", tags);
}
