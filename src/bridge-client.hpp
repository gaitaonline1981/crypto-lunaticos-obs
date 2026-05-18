#pragma once

#include "crypto-lunaticos/plugin-config.hpp"

#include <QNetworkAccessManager>
#include <QObject>

namespace crypto_lunaticos {

class BridgeClient final : public QObject {
  Q_OBJECT

public:
  explicit BridgeClient(QObject* parent = nullptr);

  BridgeConfig config() const;
  void setConfig(const BridgeConfig& config);
  void testHealth();

signals:
  void healthChecked(bool ok, QString message);

private:
  bool isAllowedHost() const;
  QUrl healthUrl() const;

  BridgeConfig config_;
  QNetworkAccessManager network_;
};

} // namespace crypto_lunaticos
