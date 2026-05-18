#pragma once

#include <QObject>
#include <QString>
#include <QVector>
#include <QTimer>
#include <QDateTime>
#include <obs.h>

namespace crypto_lunaticos {

class MultistreamManager; // forward decl

struct PlatformInfo {
  QString id;
  QString label;
  QString defaultRtmpUrl;
  QString defaultRtmpsUrl;
  bool supportsRtmps = false;
  int defaultBitrate = 4500;
  int maxBitrate = 9000;
  int audioBitrate = 128;
  int audioSampleRate = 44100;
  int keyframeInterval = 2;
  bool vertical = false;
  bool keyResetsPerSession = false;
  bool needsTitle = false;
  bool needsCategory = false;
  bool needsDescription = false;
  bool needsExtraAction = false;
  QString extraActionText;
  QString requirements;
};

struct PlatformOutput {
  QString id;
  QString label;
  QString rtmpUrl;
  QString streamKey;
  QString title;
  QString category;
  QString description;
  bool enabled = false;
  bool active = false;
  bool useRtmps = false;
  int bitrate = 4500;
  int width = 1920;
  int height = 1080;

  // OBS objects (owned - must be cleaned up properly)
  obs_output_t* output = nullptr;
  obs_encoder_t* videoEncoder = nullptr;
  obs_encoder_t* audioEncoder = nullptr;
  obs_service_t* service = nullptr;

  const PlatformInfo* info = nullptr;
  MultistreamManager* mgr = nullptr;
};

class MultistreamManager final : public QObject {
  Q_OBJECT

public:
  explicit MultistreamManager(QObject* parent = nullptr);
  ~MultistreamManager() override;

  void setPlatformEnabled(const QString& id, bool enabled);
  void setPlatformConfig(const QString& id, const QString& rtmpUrl,
    const QString& streamKey, int bitrate, bool useRtmps);
  void setPlatformMetadata(const QString& id, const QString& title,
    const QString& category, const QString& description);
  const QVector<PlatformOutput>& platforms() const { return platforms_; }
  const PlatformInfo* platformInfo(const QString& id) const;
  bool isStreaming() const { return streaming_; }

  // Scheduling
  void setScheduledTime(const QDateTime& dt);
  void cancelScheduled();
  bool isScheduled() const { return scheduled_; }
  QDateTime scheduledTime() const { return scheduledTime_; }

public slots:
  bool startAll();
  bool stopAll();
  void refreshStatus();

signals:
  void statusChanged(const QString& message);
  void streamStarted();
  void streamStopped();
  void platformStatusChanged(const QString& id, bool active, const QString& error);
  void scheduledCountdown(const QString& remaining);

private:
  static void onOutputStarted(void* ptr, calldata_t* cd);
  static void onOutputStopped(void* ptr, calldata_t* cd);
  static void onOutputReconnect(void* ptr, calldata_t* cd);
  static void onOutputReconnected(void* ptr, calldata_t* cd);

  bool startPlatform(PlatformOutput& p);
  void stopPlatform(PlatformOutput& p);
  void cleanupPlatform(PlatformOutput& p);

  void saveSettings();
  void loadSettings();
  void onScheduleTick();

  QVector<PlatformInfo> platformInfos_;
  QVector<PlatformOutput> platforms_;
  bool streaming_ = false;
  bool scheduled_ = false;
  QDateTime scheduledTime_;
  QTimer* scheduleTimer_ = nullptr;
};

} // namespace crypto_lunaticos
