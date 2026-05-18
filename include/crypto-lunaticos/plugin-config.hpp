#pragma once

#include <QString>

namespace crypto_lunaticos {

struct BridgeConfig {
  QString host = QStringLiteral("127.0.0.1");
  int port = 5173;
  QString token;
  bool requireLoopback = true;
};

constexpr const char* kPluginId = "crypto-lunaticos-obs";
constexpr const char* kDockId = "crypto-lunaticos-obs-dock";
constexpr const char* kDefaultBridgePath = "/api/native/health";

} // namespace crypto_lunaticos
