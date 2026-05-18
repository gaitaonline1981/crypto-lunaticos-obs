#pragma once

#include "multistream-manager.hpp"

#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QWidget>
#include <QCheckBox>
#include <QScrollArea>
#include <QVector>
#include <QTimer>
#include <QDateTimeEdit>

namespace crypto_lunaticos {

struct PlatformCard {
  QWidget* container = nullptr;
  QCheckBox* toggle = nullptr;
  QLineEdit* rtmpInput = nullptr;
  QLineEdit* keyInput = nullptr;
  QSpinBox* bitrateInput = nullptr;
  QCheckBox* rtmpsToggle = nullptr;
  QLabel* statusLabel = nullptr;
  QLabel* infoLabel = nullptr;
  QWidget* metadataPanel = nullptr;
  QLineEdit* titleInput = nullptr;
  QLineEdit* categoryInput = nullptr;
  QLineEdit* descriptionInput = nullptr;
};

class PluginDock final : public QWidget {
  Q_OBJECT

public:
  explicit PluginDock(QWidget* parent = nullptr);

private slots:
  void onStartAll();
  void onStopAll();
  void onRefreshStatus();
  void onPlatformStatus(const QString& id, bool active, const QString& error);
  void onSetSchedule();
  void onCancelSchedule();
  void onScheduleCountdown(const QString& remaining);

private:
  void buildMultistreamTab(QWidget* tab);
  void updatePlatformConfig(const QString& id);
  void refreshAllPlatformUi();

  MultistreamManager multistream_;
  QTimer* refreshTimer_ = nullptr;

  // UI
  QVector<PlatformCard> platformCards_;
  QPushButton* startAllButton_ = nullptr;
  QPushButton* stopAllButton_ = nullptr;
  QLabel* msStatusLabel_ = nullptr;
  QPlainTextEdit* log_ = nullptr;

  // Scheduling
  QDateTimeEdit* scheduleTimeEdit_ = nullptr;
  QPushButton* scheduleSetButton_ = nullptr;
  QPushButton* scheduleCancelButton_ = nullptr;
  QLabel* scheduleCountdownLabel_ = nullptr;
};

} // namespace crypto_lunaticos
