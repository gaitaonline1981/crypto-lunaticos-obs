#include "plugin-dock.hpp"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QFrame>

namespace crypto_lunaticos {

PluginDock::PluginDock(QWidget* parent) : QWidget(parent) {
  auto* msTab = new QWidget(this);
  buildMultistreamTab(msTab);

  auto* mainLayout = new QVBoxLayout(this);
  mainLayout->addWidget(msTab);
  setLayout(mainLayout);

  // Signals
  connect(&multistream_, &MultistreamManager::statusChanged, this, [this](const QString& msg) {
    msStatusLabel_->setText(msg);
    if (log_) log_->appendPlainText(msg);
  });

  connect(&multistream_, &MultistreamManager::streamStarted, this, [this]() {
    startAllButton_->setEnabled(false);
    stopAllButton_->setEnabled(true);
    refreshAllPlatformUi();
  });

  connect(&multistream_, &MultistreamManager::streamStopped, this, [this]() {
    startAllButton_->setEnabled(true);
    stopAllButton_->setEnabled(false);
    refreshAllPlatformUi();
  });

  connect(&multistream_, &MultistreamManager::platformStatusChanged,
    this, &PluginDock::onPlatformStatus);

  // Status refresh timer
  refreshTimer_ = new QTimer(this);
  connect(refreshTimer_, &QTimer::timeout, this, &PluginDock::onRefreshStatus);
}

void PluginDock::onStartAll() {
  log_->appendPlainText("Starting multi-stream...");
  multistream_.startAll();
  refreshTimer_->start(1000);
}

void PluginDock::onStopAll() {
  multistream_.stopAll();
  refreshTimer_->stop();
}

void PluginDock::onRefreshStatus() {
  multistream_.refreshStatus();
}

void PluginDock::onPlatformStatus(const QString& id, bool active, const QString& error) {
  for (int i = 0; i < (int)platformCards_.size() && i < (int)multistream_.platforms().size(); ++i) {
    if (multistream_.platforms()[i].id == id) {
      QString label = multistream_.platforms()[i].label;
      if (active) {
        platformCards_[i].statusLabel->setText("LIVE");
        platformCards_[i].statusLabel->setStyleSheet("color: #00d4a6; font-weight: bold;");
        platformCards_[i].container->setStyleSheet("QGroupBox { border: 2px solid #00d4a6; }");
        if (log_) log_->appendPlainText(QString("[%1] LIVE").arg(label));
      } else {
        platformCards_[i].statusLabel->setText(error.isEmpty() ? "Inactive" : error);
        platformCards_[i].statusLabel->setStyleSheet("color: #ff4444;");
        platformCards_[i].container->setStyleSheet({});
        if (log_ && !error.isEmpty())
          log_->appendPlainText(QString("[%1] %2").arg(label, error));
      }
      break;
    }
  }
}

void PluginDock::onSetSchedule() {
  QDateTime dt = scheduleTimeEdit_->dateTime();
  if (dt <= QDateTime::currentDateTime()) {
    log_->appendPlainText("Schedule time must be in the future");
    return;
  }
  multistream_.setScheduledTime(dt);
  scheduleSetButton_->setEnabled(false);
  scheduleCancelButton_->setEnabled(true);
  log_->appendPlainText(QString("Stream scheduled for %1").arg(dt.toString("dd/MM/yyyy HH:mm")));
}

void PluginDock::onCancelSchedule() {
  multistream_.cancelScheduled();
  scheduleSetButton_->setEnabled(true);
  scheduleCancelButton_->setEnabled(false);
  scheduleCountdownLabel_->setText("");
  log_->appendPlainText("Schedule cancelled");
}

void PluginDock::onScheduleCountdown(const QString& remaining) {
  scheduleCountdownLabel_->setText(QString("Starts in: %1").arg(remaining));
}

void PluginDock::buildMultistreamTab(QWidget* tab) {
  msStatusLabel_ = new QLabel("Ready", tab);
  msStatusLabel_->setWordWrap(true);

  startAllButton_ = new QPushButton("Start All", tab);
  stopAllButton_ = new QPushButton("Stop All", tab);
  stopAllButton_->setEnabled(false);

  connect(startAllButton_, &QPushButton::clicked, this, &PluginDock::onStartAll);
  connect(stopAllButton_, &QPushButton::clicked, this, &PluginDock::onStopAll);

  log_ = new QPlainTextEdit(tab);
  log_->setReadOnly(true);
  log_->setMaximumBlockCount(500);
  log_->setFixedHeight(100);
  log_->appendPlainText("Crypto Lunaticos Multi-Stream v0.2");
  log_->appendPlainText("Configure each platform, enable, then click Start All.");

  auto* controls = new QHBoxLayout();
  controls->addWidget(startAllButton_);
  controls->addWidget(stopAllButton_);
  controls->addWidget(msStatusLabel_, 1);

  // Scheduling bar
  auto* schedLayout = new QHBoxLayout();
  scheduleTimeEdit_ = new QDateTimeEdit(tab);
  scheduleTimeEdit_->setDisplayFormat("dd/MM/yyyy HH:mm");
  scheduleTimeEdit_->setDateTime(QDateTime::currentDateTime().addSecs(3600));
  scheduleTimeEdit_->setMinimumDateTime(QDateTime::currentDateTime());
  scheduleSetButton_ = new QPushButton("Schedule", tab);
  scheduleCancelButton_ = new QPushButton("Cancel", tab);
  scheduleCancelButton_->setEnabled(false);
  scheduleCountdownLabel_ = new QLabel("", tab);
  schedLayout->addWidget(new QLabel("Schedule:", tab));
  schedLayout->addWidget(scheduleTimeEdit_);
  schedLayout->addWidget(scheduleSetButton_);
  schedLayout->addWidget(scheduleCancelButton_);
  schedLayout->addWidget(scheduleCountdownLabel_, 1);
  connect(scheduleSetButton_, &QPushButton::clicked, this, &PluginDock::onSetSchedule);
  connect(scheduleCancelButton_, &QPushButton::clicked, this, &PluginDock::onCancelSchedule);

  connect(&multistream_, &MultistreamManager::scheduledCountdown,
    this, &PluginDock::onScheduleCountdown);

  auto* scrollContent = new QWidget(tab);
  auto* grid = new QVBoxLayout(scrollContent);
  grid->setSpacing(12);

  const auto& platforms = multistream_.platforms();
  for (int pi = 0; pi < (int)platforms.size(); ++pi) {
    const auto& p = platforms[pi];
    auto* card = new QGroupBox(p.label, scrollContent);
    auto* cardLayout = new QVBoxLayout(card);

    // Info line
    auto* infoLabel = new QLabel(card);
    if (p.info) {
      infoLabel->setText(QString("%1 | Max bitrate: %2 kbps | %3")
        .arg(p.info->vertical ? "VERTICAL 9:16" : "Horizontal 16:9")
        .arg(p.info->maxBitrate)
        .arg(p.info->requirements));
    }
    infoLabel->setWordWrap(true);
    infoLabel->setStyleSheet("font-size: 10px; color: #888; padding: 2px 0;");

    // Row 1: Enable toggle
    auto* toggle = new QCheckBox("Enable", card);

    // Row 2: Server / Stream Key
    auto* rtmpInput = new QLineEdit(p.rtmpUrl, card);
    rtmpInput->setPlaceholderText("RTMP URL");

    auto* keyInput = new QLineEdit(card);
    keyInput->setPlaceholderText("Stream Key");
    keyInput->setEchoMode(QLineEdit::Password);

    auto* rtmpsToggle = new QCheckBox("RTMPS", card);
    if (!p.info || !p.info->supportsRtmps) {
      rtmpsToggle->setVisible(false);
    }

    auto* bitrateInput = new QSpinBox(card);
    bitrateInput->setRange(500, p.info ? p.info->maxBitrate : 50000);
    bitrateInput->setValue(p.bitrate);
    bitrateInput->setSuffix(" kbps");

    auto* urlKeyLayout = new QHBoxLayout();
    urlKeyLayout->addWidget(new QLabel("RTMP:", card), 0);
    urlKeyLayout->addWidget(rtmpInput, 1);
    urlKeyLayout->addWidget(rtmpsToggle);
    urlKeyLayout->addWidget(new QLabel("Key:", card), 0);
    urlKeyLayout->addWidget(keyInput, 1);
    urlKeyLayout->addWidget(new QLabel("Bitrate:", card), 0);
    urlKeyLayout->addWidget(bitrateInput);

    // Metadata section (title, category, description)
    QWidget* metaPanel = nullptr;
    QLineEdit* titleInput = nullptr;
    QLineEdit* categoryInput = nullptr;
    QLineEdit* descriptionInput = nullptr;

    bool needsMeta = p.info && (p.info->needsTitle || p.info->needsCategory || p.info->needsDescription);
    if (needsMeta) {
      metaPanel = new QWidget(card);
      auto* metaLayout = new QHBoxLayout(metaPanel);
      metaLayout->setContentsMargins(0, 0, 0, 0);

      if (p.info->needsTitle) {
        titleInput = new QLineEdit(card);
        titleInput->setPlaceholderText("Title");
        metaLayout->addWidget(new QLabel("Title:", card), 0);
        metaLayout->addWidget(titleInput, 1);
      }
      if (p.info->needsCategory) {
        categoryInput = new QLineEdit(card);
        categoryInput->setPlaceholderText("Category / Game");
        metaLayout->addWidget(new QLabel("Category:", card), 0);
        metaLayout->addWidget(categoryInput, 1);
      }
      if (p.info->needsDescription) {
        descriptionInput = new QLineEdit(card);
        descriptionInput->setPlaceholderText("Description");
        metaLayout->addWidget(new QLabel("Description:", card), 0);
        metaLayout->addWidget(descriptionInput, 1);
      }
    }

    // Extra action notice
    QLabel* actionLabel = nullptr;
    if (p.info && p.info->needsExtraAction) {
      actionLabel = new QLabel(card);
      actionLabel->setText(QString("NOTE: %1").arg(p.info->extraActionText));
      actionLabel->setWordWrap(true);
      actionLabel->setStyleSheet("font-size: 10px; color: #ffaa00; padding: 2px 0;");
    }

    // Status
    auto* platStatus = new QLabel("Inactive", card);

    // Assemble card
    cardLayout->addWidget(infoLabel);
    cardLayout->addWidget(toggle);
    cardLayout->addLayout(urlKeyLayout);
    if (metaPanel) cardLayout->addWidget(metaPanel);
    if (actionLabel) cardLayout->addWidget(actionLabel);
    cardLayout->addWidget(platStatus);

    grid->addWidget(card);

    PlatformCard pc;
    pc.container = card;
    pc.toggle = toggle;
    pc.rtmpInput = rtmpInput;
    pc.keyInput = keyInput;
    pc.bitrateInput = bitrateInput;
    pc.rtmpsToggle = rtmpsToggle;
    pc.statusLabel = platStatus;
    pc.infoLabel = infoLabel;
    pc.metadataPanel = metaPanel;
    pc.titleInput = titleInput;
    pc.categoryInput = categoryInput;
    pc.descriptionInput = descriptionInput;
    platformCards_.push_back(pc);

    // Connect toggle
    connect(toggle, &QCheckBox::toggled, this, [this, id = p.id](bool checked) {
      multistream_.setPlatformEnabled(id, checked);
    });

    // Connect field changes
    connect(rtmpInput, &QLineEdit::textChanged, this, [this, id = p.id]() {
      updatePlatformConfig(id);
    });
    connect(keyInput, &QLineEdit::textChanged, this, [this, id = p.id]() {
      updatePlatformConfig(id);
    });
    connect(bitrateInput, QOverload<int>::of(&QSpinBox::valueChanged), this, [this, id = p.id]() {
      updatePlatformConfig(id);
    });
    connect(rtmpsToggle, &QCheckBox::toggled, this, [this, id = p.id]() {
      updatePlatformConfig(id);
    });

    // Connect metadata changes
    if (titleInput) {
      connect(titleInput, &QLineEdit::textChanged, this, [this, id = p.id]() {
        for (int i = 0; i < (int)platformCards_.size() && i < (int)multistream_.platforms().size(); ++i) {
          if (multistream_.platforms()[i].id == id) {
            multistream_.setPlatformMetadata(id,
              platformCards_[i].titleInput ? platformCards_[i].titleInput->text() : QString(),
              platformCards_[i].categoryInput ? platformCards_[i].categoryInput->text() : QString(),
              platformCards_[i].descriptionInput ? platformCards_[i].descriptionInput->text() : QString());
            break;
          }
        }
      });
    }
    if (categoryInput) {
      connect(categoryInput, &QLineEdit::textChanged, this, [this, id = p.id]() {
        for (int i = 0; i < (int)platformCards_.size() && i < (int)multistream_.platforms().size(); ++i) {
          if (multistream_.platforms()[i].id == id) {
            multistream_.setPlatformMetadata(id,
              platformCards_[i].titleInput ? platformCards_[i].titleInput->text() : QString(),
              platformCards_[i].categoryInput ? platformCards_[i].categoryInput->text() : QString(),
              platformCards_[i].descriptionInput ? platformCards_[i].descriptionInput->text() : QString());
            break;
          }
        }
      });
    }
    if (descriptionInput) {
      connect(descriptionInput, &QLineEdit::textChanged, this, [this, id = p.id]() {
        for (int i = 0; i < (int)platformCards_.size() && i < (int)multistream_.platforms().size(); ++i) {
          if (multistream_.platforms()[i].id == id) {
            multistream_.setPlatformMetadata(id,
              platformCards_[i].titleInput ? platformCards_[i].titleInput->text() : QString(),
              platformCards_[i].categoryInput ? platformCards_[i].categoryInput->text() : QString(),
              platformCards_[i].descriptionInput ? platformCards_[i].descriptionInput->text() : QString());
            break;
          }
        }
      });
    }
  }

  auto* scroll = new QScrollArea(tab);
  scroll->setWidgetResizable(true);
  scroll->setWidget(scrollContent);

  auto* layout = new QVBoxLayout(tab);
  layout->addLayout(controls);
  layout->addLayout(schedLayout);
  layout->addWidget(log_);
  layout->addWidget(scroll, 1);
  tab->setLayout(layout);
}

void PluginDock::updatePlatformConfig(const QString& id) {
  for (int i = 0; i < (int)platformCards_.size() && i < (int)multistream_.platforms().size(); ++i) {
    if (multistream_.platforms()[i].id == id) {
      multistream_.setPlatformConfig(id,
        platformCards_[i].rtmpInput->text(),
        platformCards_[i].keyInput->text(),
        platformCards_[i].bitrateInput->value(),
        platformCards_[i].rtmpsToggle ? platformCards_[i].rtmpsToggle->isChecked() : false);

      multistream_.setPlatformMetadata(id,
        platformCards_[i].titleInput ? platformCards_[i].titleInput->text() : QString(),
        platformCards_[i].categoryInput ? platformCards_[i].categoryInput->text() : QString(),
        platformCards_[i].descriptionInput ? platformCards_[i].descriptionInput->text() : QString());
      break;
    }
  }
}

void PluginDock::refreshAllPlatformUi() {
  for (int i = 0; i < (int)platformCards_.size() && i < (int)multistream_.platforms().size(); ++i) {
    const auto& p = multistream_.platforms()[i];
    if (p.active) {
      platformCards_[i].statusLabel->setText("LIVE");
      platformCards_[i].statusLabel->setStyleSheet("color: #00d4a6; font-weight: bold;");
      platformCards_[i].container->setStyleSheet("QGroupBox { border: 2px solid #00d4a6; }");
    } else {
      platformCards_[i].statusLabel->setText("Inactive");
      platformCards_[i].statusLabel->setStyleSheet({});
      platformCards_[i].container->setStyleSheet({});
    }
  }
}

} // namespace crypto_lunaticos
