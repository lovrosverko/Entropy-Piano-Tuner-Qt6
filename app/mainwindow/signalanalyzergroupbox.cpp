/*****************************************************************************
 * Copyright 2016 Haye Hinrichsen, Christoph Wick
 *
 * This file is part of Entropy Piano Tuner.
 *
 * Entropy Piano Tuner is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by the
 * Free Software Foundation, either version 3 of the License, or (at your
 * option) any later version.
 *
 * Entropy Piano Tuner is distributed in the hope that it will be useful, but
 * WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY
 * or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along with
 * Entropy Piano Tuner. If not, see http://www.gnu.org/licenses/.
 *****************************************************************************/

#include "signalanalyzergroupbox.h"
#include <QHBoxLayout>
#include <QLabel>
#include <QVBoxLayout>
#include <cmath>

#include "recordingqualitybar.h"
#include "recordingstatusgraphicsview.h"

SignalAnalyzerGroupBox::SignalAnalyzerGroupBox(QWidget *parent)
    : DisplaySizeDependingGroupBox(parent, new QHBoxLayout,
                                   toFlag(MODE_IDLE) | toFlag(MODE_RECORDING) |
                                       toFlag(MODE_TUNING)) {
  setTitle(tr("Signal analyzer"));
  setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

  QHBoxLayout *mainLayout =
      qobject_cast<QHBoxLayout *>(mMainWidgetContainer->layout());
  mainLayout->setSpacing(0);

  RecordingQualityBar *qualityBar = new RecordingQualityBar(this);
  mainLayout->addWidget(qualityBar);

  RecordingStatusGraphicsView *statusView =
      new RecordingStatusGraphicsView(this);
  mainLayout->addWidget(statusView);

  QVBoxLayout *labelsLayout = new QVBoxLayout;
  mainLayout->addLayout(labelsLayout);
  labelsLayout->setContentsMargins(0, 0, 0, 0);

  labelsLayout->addStretch();

  mKeyLabel = new QLabel("-");
  mKeyLabel->setAlignment(Qt::AlignCenter);
  QFont keyLabelFont;
  keyLabelFont.setPointSize(38);
  keyLabelFont.setBold(true);
  mKeyLabel->setFont(keyLabelFont);
  mKeyLabel->setMinimumWidth(mKeyLabel->fontMetrics().horizontalAdvance("A#0") + 16);
  mKeyLabel->setStyleSheet("color: #f4f7fc;");
  labelsLayout->addWidget(mKeyLabel);

  // Enlarged high-contrast HUD for cents deviation (readable from 60-70 cm)
  mCentsHudLabel = new QLabel("--.- c");
  mCentsHudLabel->setAlignment(Qt::AlignCenter);
  QFont centsFont;
  centsFont.setPointSize(28);
  centsFont.setBold(true);
  mCentsHudLabel->setFont(centsFont);
  mCentsHudLabel->setMinimumWidth(mCentsHudLabel->fontMetrics().horizontalAdvance("-100.0 c") + 16);
  mCentsHudLabel->setStyleSheet(
      "color: #9aa6ba; background-color: #12151c; border: 1px solid #2e3646; "
      "border-radius: 6px; padding: 2px 8px;");
  labelsLayout->addWidget(mCentsHudLabel);

  labelsLayout->addSpacing(4);

  QHBoxLayout *frequencyLayout = new QHBoxLayout;
  labelsLayout->addLayout(frequencyLayout);

  QFont freqFont;
  freqFont.setPointSize(12);
  mFrequencyLabel = new QLabel("-");
  mFrequencyLabel->setFont(freqFont);
  mFrequencyLabel->setMinimumWidth(
      mFrequencyLabel->fontMetrics().horizontalAdvance("0000.0") + 8);
  mFrequencyLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
  frequencyLayout->addWidget(mFrequencyLabel);

  QLabel *hzLabel = new QLabel(tr("Hz"));
  hzLabel->setFont(freqFont);
  frequencyLayout->addWidget(hzLabel);
  hzLabel->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
  hzLabel->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);

  mAutoAdvanceCheckBox = new QCheckBox(tr("Auto-Advance (2s)"), this);
  mAutoAdvanceCheckBox->setToolTip(
      tr("Automatski prebacuje na sljedeći poluton nakon 2 sekunde stabilnog tona."));
  connect(mAutoAdvanceCheckBox, &QCheckBox::toggled, this,
          &SignalAnalyzerGroupBox::autoAdvanceToggled);
  labelsLayout->addWidget(mAutoAdvanceCheckBox, 0, Qt::AlignCenter);

  labelsLayout->addStretch();

  // set whats this texts
  mKeyLabel->setWhatsThis(tr("This label displays the current selected key."));
  mCentsHudLabel->setWhatsThis(
      tr("This HUD displays the numerical deviation in cents with color coding."));
  mFrequencyLabel->setWhatsThis(
      tr("This label shows the ground frequency of the selected key."));
  hzLabel->setWhatsThis(mFrequencyLabel->whatsThis());
}

void SignalAnalyzerGroupBox::setCentsDeviation(double cents, bool valid) {
  if (!valid || !std::isfinite(cents)) {
    mCentsHudLabel->setText("--.- c");
    mCentsHudLabel->setStyleSheet(
        "color: #9aa6ba; background-color: #12151c; border: 1px solid #2e3646; "
        "border-radius: 6px; padding: 2px 8px;");
    return;
  }

  const double absCents = std::abs(cents);
  QString colorHex;
  QString borderHex;
  if (absCents <= 1.5) {
    colorHex = "#2ecc71";  // Green: within +-1.5 cents
    borderHex = "#27ae60";
  } else if (absCents <= 5.0) {
    colorHex = "#f1c40f";  // Yellow: within +-5.0 cents
    borderHex = "#d4ac0d";
  } else {
    colorHex = "#ff5252";  // Red: outside +-5.0 cents
    borderHex = "#e74c3c";
  }

  const QString sign = (cents > 0.05) ? "+" : "";
  mCentsHudLabel->setText(QString("%1%2 c").arg(sign).arg(cents, 0, 'f', 1));
  mCentsHudLabel->setStyleSheet(
      QString("color: %1; background-color: #12151c; border: 2px solid %2; "
              "border-radius: 6px; padding: 2px 8px;")
          .arg(colorHex, borderHex));
}
