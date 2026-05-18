#include "multistream-manager.hpp"
#include <obs-module.h>
#include <obs-encoder.h>
#include <obs-output.h>
#include <obs-service.h>
#include <util/platform.h>
#include <QMetaObject>
#include <QPointer>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QDir>
#include <QFile>
#include <QDateTime>
#include <QStandardPaths>

namespace crypto_lunaticos {

static QString settingsPath() {
  QString base = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation);
  QDir dir(base + "/obs-studio/plugin_config/crypto-lunaticos");
  if (!dir.exists()) dir.mkpath(".");
  return dir.filePath("multistream.json");
}

// ---- Callbacks ----

void MultistreamManager::onOutputStarted(void* ptr, calldata_t*) {
  auto* p = static_cast<PlatformOutput*>(ptr);
  if (!p || !p->mgr) return;
  blog(LOG_INFO, "[crypto-lunaticos] output STARTED for %s", p->label.toUtf8().constData());
  QPointer<MultistreamManager> safeMgr(p->mgr);
  QString id = p->id;
  QMetaObject::invokeMethod(p->mgr, [safeMgr, id]() {
    if (safeMgr) {
      for (auto& pp : safeMgr->platforms_) {
        if (pp.id == id) { pp.active = true; break; }
      }
    }
  }, Qt::QueuedConnection);
}

void MultistreamManager::onOutputStopped(void* ptr, calldata_t* cd) {
  auto* p = static_cast<PlatformOutput*>(ptr);
  if (!p) return;
  int code = calldata_int(cd, "code");
  QString err;
  switch (code) {
    case 0:  err = "Disconnected"; break;
    case -1: err = "Invalid RTMP URL or stream key"; break;
    case -2: err = "Connection failed - check server URL"; break;
    case -3: err = "Handshake failed - check stream key"; break;
    case -4: err = "Server refused connection"; break;
    default: err = QString("Error code %1").arg(code); break;
  }
  blog(LOG_ERROR, "[crypto-lunaticos] output STOPPED for %s: %s", p->label.toUtf8().constData(), err.toUtf8().constData());
  QPointer<MultistreamManager> safeMgr(p->mgr);
  QString id = p->id;
  QMetaObject::invokeMethod(p->mgr, [safeMgr, id, err]() {
    if (safeMgr) {
      // update cache on main thread to prevent timer from re-emitting
      for (auto& pp : safeMgr->platforms_) {
        if (pp.id == id) { pp.active = false; break; }
      }
      safeMgr->emit platformStatusChanged(id, false, err);
    }
  }, Qt::QueuedConnection);
}

void MultistreamManager::onOutputReconnect(void* ptr, calldata_t*) {
  auto* p = static_cast<PlatformOutput*>(ptr);
  if (p) { /* could emit status */ }
}

void MultistreamManager::onOutputReconnected(void* ptr, calldata_t*) {
  auto* p = static_cast<PlatformOutput*>(ptr);
  if (p) p->active = true;
}

// ---- Constructor ----

static PlatformInfo makePI(const QString& id, const QString& label,
    const QString& rtmp, const QString& rtmps, bool rtmpsOk,
    int dbr, int mbr, int abr, int asr, int kfi, bool vert, bool keyReset,
    bool needTitle, bool needCat, bool needDesc, bool needAction,
    const QString& actionText, const QString& reqs)
{
  PlatformInfo pi;
  pi.id = id; pi.label = label;
  pi.defaultRtmpUrl = rtmp; pi.defaultRtmpsUrl = rtmps; pi.supportsRtmps = rtmpsOk;
  pi.defaultBitrate = dbr; pi.maxBitrate = mbr;
  pi.audioBitrate = abr; pi.audioSampleRate = asr; pi.keyframeInterval = kfi;
  pi.vertical = vert; pi.keyResetsPerSession = keyReset;
  pi.needsTitle = needTitle; pi.needsCategory = needCat;
  pi.needsDescription = needDesc; pi.needsExtraAction = needAction;
  pi.extraActionText = actionText; pi.requirements = reqs;
  return pi;
}

MultistreamManager::MultistreamManager(QObject* parent) : QObject(parent) {
  platformInfos_.push_back(makePI("youtube",   "YouTube Live",
    "rtmp://a.rtmp.youtube.com/live2",
    "rtmps://a.rtmps.youtube.com/live2",  true,
    8000, 40000, 128, 44100, 2, false, false,
    true, true, true, false, {},
    "H.264, CBR, 2s keyframe, up to 2160p60. RTMPS recommended."));
  platformInfos_.push_back(makePI("facebook",  "Facebook Live",
    "rtmp://rtmp-api.facebook.com:80/rtmp",
    "rtmps://rtmp-api.facebook.com:443/rtmp", true,
    6000, 9000, 128, 44100, 2, false, false,
    true, false, true, false, {},
    "Account 60d+ / 100+ followers. RTMPS recommended."));
  platformInfos_.push_back(makePI("twitch",    "Twitch",
    "rtmp://live.twitch.tv/app", "", false,
    6000, 8000, 160, 48000, 2, false, false,
    true, true, false, false, {},
    "H.264 only. Keyframe EXACTLY 2s. CBR. Max 1080p60."));
  platformInfos_.push_back(makePI("tiktok",    "TikTok Live",
    "rtmp://live-push.bytedance.com/live-push", "", false,
    4500, 6000, 160, 44100, 2, true, true,
    false, false, false, true,
    "Open tiktok.com/live/producer BEFORE streaming. Do NOT close.",
    "18+ / 1000+ followers. Key expires per session. VERTICAL."));
  platformInfos_.push_back(makePI("instagram", "Instagram Live",
    "rtmp://live-upload.instagram.com:80/live", "", false,
    3500, 6000, 128, 44100, 2, true, true,
    true, false, false, true,
    "Open instagram.com -> + -> Live -> RTMP. Keep page open.",
    "Professional account, 1000+ followers. VERTICAL 9:16."));
  platformInfos_.push_back(makePI("kick",      "Kick",
    "rtmp://live.kick.com/app",
    "rtmps://fa723fc1b171.global-contribute.live-video.net:443/app", true,
    6000, 8000, 128, 48000, 2, false, false,
    true, true, false, true,
    "Set title & category on Kick dashboard BEFORE streaming.",
    "No restrictions. Supports multistream natively."));
  platformInfos_.push_back(makePI("x",         "X / Twitter",
    "", "", false,
    4500, 6000, 128, 44100, 2, false, true,
    true, true, true, true,
    "Go to studio.x.com -> Sources -> Create Source. Then Create Broadcast.",
    "Requires X Premium (verified). Key expires per session."));
  platformInfos_.push_back(makePI("linkedin",  "LinkedIn Live",
    "", "rtmps://live-api.linkedin.com:443/live", true,
    3500, 6000, 128, 48000, 2, false, true,
    true, false, true, true,
    "Go to linkedin.com/video/golive -> Get URL -> Go live.",
    "Requires LinkedIn approval. 720p recommended. H.264 Baseline."));

  for (auto& info : platformInfos_) {
    PlatformOutput p;
    p.id = info.id;
    p.label = info.label;
    p.rtmpUrl = info.defaultRtmpUrl;
    p.bitrate = info.defaultBitrate;
    p.info = &info;
    p.width = info.vertical ? 1080 : 1920;
    p.height = info.vertical ? 1920 : 1080;
    platforms_.push_back(p);
  }

  scheduleTimer_ = new QTimer(this);
  scheduleTimer_->setInterval(1000);
  connect(scheduleTimer_, &QTimer::timeout, this, &MultistreamManager::onScheduleTick);

  loadSettings();
}

MultistreamManager::~MultistreamManager() { stopAll(); }

const PlatformInfo* MultistreamManager::platformInfo(const QString& id) const {
  for (const auto& info : platformInfos_) {
    if (info.id == id) return &info;
  }
  return nullptr;
}

void MultistreamManager::setPlatformEnabled(const QString& id, bool enabled) {
  if (streaming_) return;
  for (auto& p : platforms_) { if (p.id == id) { p.enabled = enabled; saveSettings(); break; } }
}

void MultistreamManager::setPlatformConfig(const QString& id, const QString& rtmpUrl,
    const QString& streamKey, int bitrate, bool useRtmps) {
  if (streaming_) return;
  for (auto& p : platforms_) {
    if (p.id == id) {
      p.rtmpUrl = rtmpUrl; p.streamKey = streamKey;
      p.bitrate = bitrate; p.useRtmps = useRtmps;
      saveSettings();
      break;
    }
  }
}

void MultistreamManager::setPlatformMetadata(const QString& id, const QString& title,
    const QString& category, const QString& description) {
  if (streaming_) return;
  for (auto& p : platforms_) {
    if (p.id == id) {
      p.title = title; p.category = category; p.description = description;
      saveSettings();
      break;
    }
  }
}

// ---- Platform lifecycle ----

void MultistreamManager::cleanupPlatform(PlatformOutput& p) {
  // Clean up in reverse order of creation
  if (p.output) {
    if (obs_output_active(p.output)) {
      obs_output_force_stop(p.output);
    }
    // Disconnect signal handlers
    auto sh = obs_output_get_signal_handler(p.output);
    if (sh) {
      signal_handler_disconnect(sh, "start", onOutputStarted, &p);
      signal_handler_disconnect(sh, "stop", onOutputStopped, &p);
      signal_handler_disconnect(sh, "reconnect", onOutputReconnect, &p);
      signal_handler_disconnect(sh, "reconnect_success", onOutputReconnected, &p);
    }
  }

  if (p.videoEncoder) {
    if (p.output) obs_output_set_video_encoder(p.output, nullptr);
    obs_encoder_release(p.videoEncoder);
    p.videoEncoder = nullptr;
  }
  if (p.audioEncoder) {
    if (p.output) obs_output_set_audio_encoder(p.output, nullptr, 0);
    obs_encoder_release(p.audioEncoder);
    p.audioEncoder = nullptr;
  }
  if (p.service) {
    if (p.output) obs_output_set_service(p.output, nullptr);
    obs_service_release(p.service);
    p.service = nullptr;
  }
  if (p.output) {
    obs_output_release(p.output);
    p.output = nullptr;
  }
  p.active = false;
}

bool MultistreamManager::startPlatform(PlatformOutput& p) {
  blog(LOG_INFO, "[crypto-lunaticos] startPlatform: %s (%s)", p.label.toUtf8().constData(), p.id.toUtf8().constData());
  if (p.output) cleanupPlatform(p);

  // Determine final RTMP URL
  QString finalUrl = p.rtmpUrl;
  if (p.useRtmps && p.info && p.info->supportsRtmps && !p.info->defaultRtmpsUrl.isEmpty()) {
    finalUrl = p.info->defaultRtmpsUrl;
    blog(LOG_INFO, "[crypto-lunaticos] using RTMPS for %s: %s", p.id.toUtf8().constData(), finalUrl.toUtf8().constData());
  }

  // 1. Create service
  obs_data_t* serviceSettings = obs_data_create();
  obs_data_set_string(serviceSettings, "server", finalUrl.toUtf8().constData());
  obs_data_set_string(serviceSettings, "key", p.streamKey.toUtf8().constData());

  QString serviceName = QString("cl_svc_%1").arg(p.id);
  p.service = obs_service_create("rtmp_custom", serviceName.toUtf8().constData(),
    serviceSettings, nullptr);
  obs_data_release(serviceSettings);
  if (!p.service) {
    blog(LOG_ERROR, "[crypto-lunaticos] FAILED to create service for %s", p.id.toUtf8().constData());
    emit platformStatusChanged(p.id, false, "Failed to create service");
    return false;
  }
  blog(LOG_INFO, "[crypto-lunaticos] service created for %s", p.id.toUtf8().constData());

  // 2. Create output
  obs_data_t* outputSettings = obs_data_create();
  QString outputName = QString("cl_out_%1").arg(p.id);
  p.output = obs_output_create("rtmp_output", outputName.toUtf8().constData(),
    outputSettings, nullptr);
  obs_data_release(outputSettings);
  if (!p.output) {
    blog(LOG_ERROR, "[crypto-lunaticos] FAILED to create output for %s", p.id.toUtf8().constData());
    cleanupPlatform(p);
    emit platformStatusChanged(p.id, false, "Failed to create RTMP output");
    return false;
  }
  blog(LOG_INFO, "[crypto-lunaticos] output created for %s", p.id.toUtf8().constData());

  p.mgr = this;

  // 3. Connect signal handlers
  auto sh = obs_output_get_signal_handler(p.output);
  if (sh) {
    signal_handler_connect(sh, "start", onOutputStarted, &p);
    signal_handler_connect(sh, "stop", onOutputStopped, &p);
    signal_handler_connect(sh, "reconnect", onOutputReconnect, &p);
    signal_handler_connect(sh, "reconnect_success", onOutputReconnected, &p);
  }

  // 4. Set service on output
  obs_output_set_service(p.output, p.service);
  blog(LOG_INFO, "[crypto-lunaticos] service set on output for %s", p.id.toUtf8().constData());

  // 5. Create video encoder (own encoder per platform - obs-multi-rtmp approach)
  obs_data_t* vencSettings = obs_data_create();
  obs_data_set_int(vencSettings, "bitrate", p.bitrate);
  obs_data_set_int(vencSettings, "keyint_sec", 2);
  obs_data_set_string(vencSettings, "rate_control", "CBR");
  obs_data_set_string(vencSettings, "preset", "veryfast");
  obs_data_set_string(vencSettings, "profile", "main");

  QString vencName = QString("cl_venc_%1").arg(p.id);
  p.videoEncoder = obs_video_encoder_create("obs_x264",
    vencName.toUtf8().constData(), vencSettings, nullptr);
  obs_data_release(vencSettings);
  if (!p.videoEncoder) {
    blog(LOG_ERROR, "[crypto-lunaticos] FAILED to create video encoder for %s", p.id.toUtf8().constData());
    cleanupPlatform(p);
    emit platformStatusChanged(p.id, false, "Failed to create video encoder (x264)");
    return false;
  }

  // Set video source
  video_t* video = obs_get_video();
  if (!video) {
    blog(LOG_ERROR, "[crypto-lunaticos] obs_get_video() returned NULL for %s", p.id.toUtf8().constData());
    cleanupPlatform(p);
    emit platformStatusChanged(p.id, false, "No video source. Add a scene first.");
    return false;
  }
  obs_encoder_set_video(p.videoEncoder, video);
  obs_encoder_set_scaled_size(p.videoEncoder, p.width, p.height);
  blog(LOG_INFO, "[crypto-lunaticos] video encoder created for %s (%dx%d)", p.id.toUtf8().constData(), p.width, p.height);

  // 6. Create audio encoder (own encoder per platform)
  obs_data_t* aencSettings = obs_data_create();
  obs_data_set_int(aencSettings, "bitrate", p.info ? p.info->audioBitrate : 128);

  QString aencName = QString("cl_aenc_%1").arg(p.id);
  p.audioEncoder = obs_audio_encoder_create("ffmpeg_aac",
    aencName.toUtf8().constData(), aencSettings, 0, nullptr);
  obs_data_release(aencSettings);
  if (!p.audioEncoder) {
    blog(LOG_ERROR, "[crypto-lunaticos] FAILED to create audio encoder for %s", p.id.toUtf8().constData());
    cleanupPlatform(p);
    emit platformStatusChanged(p.id, false, "Failed to create audio encoder (AAC)");
    return false;
  }

  audio_t* audio = obs_get_audio();
  if (!audio) {
    blog(LOG_ERROR, "[crypto-lunaticos] obs_get_audio() returned NULL for %s", p.id.toUtf8().constData());
    cleanupPlatform(p);
    emit platformStatusChanged(p.id, false, "No audio source available.");
    return false;
  }
  obs_encoder_set_audio(p.audioEncoder, audio);
  blog(LOG_INFO, "[crypto-lunaticos] audio encoder created for %s", p.id.toUtf8().constData());

  // 7. Set encoders on output
  obs_output_set_video_encoder(p.output, p.videoEncoder);
  obs_output_set_audio_encoder(p.output, p.audioEncoder, 0);
  blog(LOG_INFO, "[crypto-lunaticos] encoders set on output for %s", p.id.toUtf8().constData());

  // 8. Set reconnect
  obs_output_set_reconnect_settings(p.output, 10, 5);

  // 9. Start!
  blog(LOG_INFO, "[crypto-lunaticos] starting output for %s -> %s", p.id.toUtf8().constData(), finalUrl.toUtf8().constData());
  if (!obs_output_start(p.output)) {
    blog(LOG_ERROR, "[crypto-lunaticos] obs_output_start FAILED for %s. Check RTMP URL and stream key.", p.id.toUtf8().constData());
    cleanupPlatform(p);
    emit platformStatusChanged(p.id, false,
      QString("Failed to start. Check RTMP URL '%1' and stream key.").arg(finalUrl));
    return false;
  }

  blog(LOG_INFO, "[crypto-lunaticos] output STARTED for %s", p.id.toUtf8().constData());
  p.active = true;
  emit platformStatusChanged(p.id, true, {});
  return true;
}

void MultistreamManager::stopPlatform(PlatformOutput& p) {
  if (p.output && obs_output_active(p.output)) {
    obs_output_force_stop(p.output);
  }
  cleanupPlatform(p);
}

// ---- Start / Stop All ----

bool MultistreamManager::startAll() {
  if (streaming_) { emit statusChanged("Already streaming"); return false; }

  int count = 0;
  for (auto& p : platforms_) {
    if (p.enabled && !p.streamKey.isEmpty()) count++;
  }
  if (count == 0) {
    emit statusChanged("No platforms enabled. Enter stream keys first.");
    return false;
  }

  emit statusChanged(QString("Starting %1 platform(s)...").arg(count));

  int started = 0, failed = 0;
  for (auto& p : platforms_) {
    if (!p.enabled || p.streamKey.isEmpty()) continue;
    if (startPlatform(p)) started++;
    else failed++;
  }

  if (started > 0) {
    streaming_ = true;
    emit statusChanged(QString("Streaming: %1 OK, %2 failed").arg(started).arg(failed));
    emit streamStarted();

    for (auto& p : platforms_) {
      if (p.enabled && p.active && p.info && p.info->needsExtraAction) {
        emit statusChanged(QString("ACTION: %1 - %2").arg(p.label, p.info->extraActionText));
      }
    }
    return true;
  }

  emit statusChanged("Failed to start any platform.");
  return false;
}

void MultistreamManager::refreshStatus() {
  bool anyActive = false;
  for (auto& p : platforms_) {
    if (p.output) {
      bool wasActive = p.active;
      p.active = obs_output_active(p.output);
      if (wasActive != p.active) {
        if (!p.active) {
          blog(LOG_INFO, "[crypto-lunaticos] output went inactive for %s", p.id.toUtf8().constData());
        } else {
          emit platformStatusChanged(p.id, true, {});
        }
      }
      if (p.active) anyActive = true;
    }
  }
  if (!anyActive && streaming_) {
    streaming_ = false;
    for (auto& p : platforms_) {
      if (p.output && !obs_output_active(p.output)) {
        blog(LOG_INFO, "[crypto-lunaticos] cleaning up inactive output %s", p.id.toUtf8().constData());
        cleanupPlatform(p);
      }
    }
    emit statusChanged("All outputs stopped unexpectedly.");
    emit streamStopped();
  }
}

bool MultistreamManager::stopAll() {
  if (!streaming_) return false;

  int stopped = 0;
  for (auto& p : platforms_) {
    if (p.active || p.output) {
      stopPlatform(p);
      stopped++;
    }
  }

  streaming_ = false;
  emit statusChanged(QString("Stopped %1 platform(s).").arg(stopped));
  emit streamStopped();
  return true;
}

void MultistreamManager::setScheduledTime(const QDateTime& dt) {
  scheduled_ = true;
  scheduledTime_ = dt;
  if (dt.isValid()) scheduleTimer_->start();
  emit statusChanged(QString("Scheduled: %1").arg(dt.toString("HH:mm")));
}

void MultistreamManager::cancelScheduled() {
  scheduled_ = false;
  scheduleTimer_->stop();
  emit statusChanged("Scheduling cancelled");
}

void MultistreamManager::onScheduleTick() {
  if (!scheduled_ || streaming_) { scheduleTimer_->stop(); return; }
  QDateTime now = QDateTime::currentDateTime();
  qint64 secs = now.secsTo(scheduledTime_);
  if (secs <= 0) {
    scheduled_ = false;
    scheduleTimer_->stop();
    emit statusChanged("Scheduled time reached! Starting...");
    startAll();
    return;
  }
  int h = secs / 3600, m = (secs % 3600) / 60, s = secs % 60;
  emit scheduledCountdown(QString("%1:%2:%3").arg(h,2,10,QChar('0')).arg(m,2,10,QChar('0')).arg(s,2,10,QChar('0')));
}

void MultistreamManager::saveSettings() {
  QJsonArray arr;
  for (const auto& p : platforms_) {
    QJsonObject obj;
    obj["id"] = p.id;
    obj["enabled"] = p.enabled;
    obj["rtmpUrl"] = p.rtmpUrl;
    obj["streamKey"] = p.streamKey;
    obj["bitrate"] = p.bitrate;
    obj["useRtmps"] = p.useRtmps;
    obj["title"] = p.title;
    obj["category"] = p.category;
    obj["description"] = p.description;
    arr.append(obj);
  }
  QJsonObject root; root["platforms"] = arr;
  QFile f(settingsPath());
  if (f.open(QIODevice::WriteOnly)) {
    f.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
  }
}

void MultistreamManager::loadSettings() {
  QFile f(settingsPath());
  if (!f.open(QIODevice::ReadOnly)) return;
  auto doc = QJsonDocument::fromJson(f.readAll());
  auto arr = doc.object()["platforms"].toArray();
  for (const auto& val : arr) {
    auto obj = val.toObject();
    QString id = obj["id"].toString();
    for (auto& p : platforms_) {
      if (p.id == id) {
        p.enabled = obj["enabled"].toBool(false);
        p.rtmpUrl = obj["rtmpUrl"].toString(p.rtmpUrl);
        p.streamKey = obj["streamKey"].toString();
        p.bitrate = obj["bitrate"].toInt(p.bitrate);
        p.useRtmps = obj["useRtmps"].toBool(false);
        p.title = obj["title"].toString();
        p.category = obj["category"].toString();
        p.description = obj["description"].toString();
        break;
      }
    }
  }
}

} // namespace crypto_lunaticos
