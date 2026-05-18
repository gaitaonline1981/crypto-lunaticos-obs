#include "bridge-client.hpp"

#include <QNetworkReply>
#include <QNetworkRequest>
#include <QUrl>

namespace crypto_lunaticos {

BridgeClient::BridgeClient(QObject* parent) : QObject(parent) {}

BridgeConfig BridgeClient::config() const {
  return config_;
}

void BridgeClient::setConfig(const BridgeConfig& config) {
  config_ = config;
}

void BridgeClient::testHealth() {
  if (!isAllowedHost()) {
    emit healthChecked(false, QStringLiteral("Bridge host must be loopback unless explicitly relaxed."));
    return;
  }

  QNetworkRequest request(healthUrl());
  request.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("crypto-lunaticos-obs-native/%1").arg(CL_OBS_NATIVE_PLUGIN_VERSION));

  if (!config_.token.isEmpty()) {
    request.setRawHeader("Authorization", QString("Bearer %1").arg(config_.token).toUtf8());
  }

  QNetworkReply* reply = network_.get(request);
  connect(reply, &QNetworkReply::finished, this, [this, reply]() {
    const bool ok = reply->error() == QNetworkReply::NoError;
    const QString message = ok ? QStringLiteral("Bridge responded.") : reply->errorString();
    reply->deleteLater();
    emit healthChecked(ok, message);
  });
}

bool BridgeClient::isAllowedHost() const {
  if (!config_.requireLoopback) {
    return true;
  }

  return config_.host == QStringLiteral("127.0.0.1") ||
         config_.host == QStringLiteral("localhost") ||
         config_.host == QStringLiteral("::1");
}

QUrl BridgeClient::healthUrl() const {
  QUrl url;
  url.setScheme(QStringLiteral("http"));
  url.setHost(config_.host);
  url.setPort(config_.port);
  url.setPath(QString::fromUtf8(kDefaultBridgePath));
  return url;
}

} // namespace crypto_lunaticos
