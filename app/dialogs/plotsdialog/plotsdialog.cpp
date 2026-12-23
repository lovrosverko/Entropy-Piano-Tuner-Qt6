/*****************************************************************************
 * Copyright 2016 Haye Hinrichsen, Christoph Wick
 * Native Qt6 QPainter replacement (no Qwt dependency)
 *****************************************************************************/

#include "plotsdialog.h"
#include "core/system/eptexception.h"
#include "displaysize.h"
#include "qtconfig.h"
#include <QDialogButtonBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QSettings>
#include <QToolBar>
#include <QToolButton>
#include <QVBoxLayout>
#include <cmath>

PlotsDialog::PlotsDialog(const Piano &piano, QWidget *parent)
    : QDialog(parent, Qt::Window), mPiano(piano),
      mKeyboard(piano.getKeyboard()) {
  std::fill(mCurveIds.begin(), mCurveIds.end(), -1);
  const bool vNav(
      DisplaySizeDefines::getSingleton()->showPlotNavigationVertical());

  CentralPlotFrame *plot =
      new CentralPlotFrame(mKeyboard.getNumberOfKeys(), getKeyOffset(), this);

  QVBoxLayout *mainLayout = new QVBoxLayout;
  mainLayout->setContentsMargins(0, 0, 0, 0);
  setLayout(mainLayout);

  QLayout *plotLayout = mainLayout;

  QToolBar *toolBar = new QToolBar;
  int iconSize = DisplaySizeDefines::getSingleton()->getMediumIconSize();
  toolBar->setIconSize(QSize(iconSize, iconSize));
  mainLayout->addWidget(toolBar);

  QHBoxLayout *barLayout = new QHBoxLayout;
  barLayout->setContentsMargins(0, 0, 0, 0);
  mainLayout->addLayout(barLayout);

  QToolBar *navBar = toolBar;
  if (vNav) {
    navBar = new QToolBar;
    navBar->setIconSize(QSize(iconSize, iconSize));
    navBar->setOrientation(Qt::Vertical);

    QHBoxLayout *vTbExtraLayout = new QHBoxLayout;
    vTbExtraLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->addLayout(vTbExtraLayout);
    vTbExtraLayout->addWidget(navBar);

    plotLayout = vTbExtraLayout;
  }

  auto makeColorIcon = [](QColor c) {
    int size = DisplaySizeDefines::getSingleton()->getSmallIconSize() / 2;
    QPixmap p(size, size);
    p.fill(c);
    return QIcon(p);
  };

  auto makeToolButton = [&toolBar, &makeColorIcon,
                         this](QColor c, QString title, Curves curve) {
    PlotToolButton *b = new PlotToolButton(curve);
    toolBar->addWidget(b);
    b->setFocusPolicy(Qt::NoFocus);
    b->setCheckable(true);
    b->setIcon(makeColorIcon(c));
    b->setText(title);
    b->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    QObject::connect(b, SIGNAL(toggled(bool)), this,
                     SLOT(plotToolButtonToggled(bool)));

    this->mPlotToolButtons[curve] = b;
    return b;
  };

  navBar->addAction(QIcon(":/media/icons/view-fullscreen.png"),
                    tr("Reset view"), plot, SLOT(resetView()));
  navBar->addAction(QIcon(":/media/icons/go-first.png"), tr("Go first"), plot,
                    SLOT(zoomGoFirst()));
  navBar->addAction(QIcon(":/media/icons/go-previous.png"), tr("Go previous"),
                    plot, SLOT(zoomGoPrevious()));
  navBar->addAction(QIcon(":/media/icons/go-next.png"), tr("Go next"), plot,
                    SLOT(zoomGoNext()));
  navBar->addAction(QIcon(":/media/icons/go-last.png"), tr("Go last"), plot,
                    SLOT(zoomGoLast()));

  if (!vNav) {
    toolBar->addSeparator();
  }
  if (DisplaySizeDefines::getSingleton()->abbrevPlotLabels()) {
    makeToolButton(QColor(60, 190, 110), tr("Inh."), CURVE_INHARMONICITY);
    makeToolButton(QColor(255, 95, 95), tr("Rec."), CURVE_RECORDED);
    makeToolButton(QColor(80, 170, 255), tr("Comp."), CURVE_COMPUTED);
    makeToolButton(QColor(110, 235, 130), tr("Tun."), CURVE_TUNED);
  } else {
    makeToolButton(QColor(60, 190, 110), tr("Inharmonicity"), CURVE_INHARMONICITY);
    makeToolButton(QColor(255, 95, 95), tr("Recorded"), CURVE_RECORDED);
    makeToolButton(QColor(80, 170, 255), tr("Computed"), CURVE_COMPUTED);
    makeToolButton(QColor(110, 235, 130), tr("Tuned"), CURVE_TUNED);
  }

  toolBar->addSeparator();

  QDialogButtonBox *buttonBox = new QDialogButtonBox(QDialogButtonBox::Close);
  toolBar->addWidget(buttonBox);
  QObject::connect(buttonBox, SIGNAL(rejected()), this, SLOT(reject()));

  mPlot = plot;
  plot->setXAxisTitle(tr("Key index"));
  plotLayout->addWidget(plot);

  for (int i = 0; i < CURVE_COUNT; i++) {
    prepareCurve(static_cast<Curves>(i));
  }

  // show last shown charts
  QSettings s;
  for (int i = 0; i < CURVE_COUNT; i++) {
    bool defaultShown = i == CURVE_RECORDED || i == CURVE_COMPUTED;
    mPlotToolButtons[i]->setChecked(
        s.value(QString("plots/curve%1").arg(i), defaultShown).toBool());
  }

#if CONFIG_DIALOG_SIZE == 1
  restoreGeometry(s.value("plots/geometry").toByteArray());
  setWindowState(
      static_cast<Qt::WindowState>(s.value("plots/windowState").toInt()));
#else
  SHOW_DIALOG(this);
#endif

  mPlot->resetView();
}

PlotsDialog::~PlotsDialog() {
  QSettings s;
  for (int i = 0; i < CURVE_COUNT; ++i) {
    s.setValue(QString("plots/curve%1").arg(i),
               mPlot->isCurveVisible(mCurveIds[i]));
  }

#if CONFIG_DIALOG_SIZE == 1
  s.setValue("plots/geometry", saveGeometry());
  s.setValue("plots/windowState", (int)windowState());
#endif
}

int PlotsDialog::getKeyOffset() { return 48 - mKeyboard.getKeyNumberOfA4(); }

void PlotsDialog::prepareCurve(Curves curve) {
  auto cents = [](double ratio) { return 1200.0 * std::log(ratio) / std::log(2.0); };
  QPolygonF points;
  QColor color = Qt::white;

  if (curve == CURVE_INHARMONICITY) {
    color = QColor(60, 190, 110);
    for (int i = 0; i < mKeyboard.getNumberOfKeys(); ++i) {
      if (mKeyboard[i].getMeasuredInharmonicity() > 0) {
        points << QPointF(i + 0.5 + getKeyOffset(),
                          mKeyboard[i].getMeasuredInharmonicity());
      }
    }
  } else if (curve == CURVE_RECORDED) {
    color = QColor(255, 95, 95);
    int keyA4 = mPiano.getKeyboard().getKeyNumberOfA4();
    double fA4 = mPiano.getKey(keyA4).getRecordedFrequency();
    for (int i = 0; i < mKeyboard.getNumberOfKeys(); ++i) {
      double fRec = mKeyboard[i].getRecordedFrequency();
      if (fRec > 0 && fA4 > 0) {
        points << QPointF(i + 0.5 + getKeyOffset(),
                          cents(fRec / mPiano.getEqualTempFrequency(i, 0, fA4)));
      }
    }
  } else if (curve == CURVE_COMPUTED) {
    color = QColor(80, 170, 255);
    for (int i = 0; i < mKeyboard.getNumberOfKeys(); ++i) {
      double fComp = mKeyboard[i].getComputedFrequency();
      if (fComp > 0) {
        points << QPointF(i + 0.5 + getKeyOffset(),
                          cents(fComp / mPiano.getDefiningTempFrequency(i, 0, 440)));
      }
    }
  } else if (curve == CURVE_TUNED) {
    color = QColor(110, 235, 130);
    for (int i = 0; i < mKeyboard.getNumberOfKeys(); ++i) {
      double fTuned = mKeyboard[i].getTunedFrequency();
      if (fTuned > 0) {
        points << QPointF(i + 0.5 + getKeyOffset(),
                          cents(fTuned / mPiano.getEqualTempFrequency(i)));
      }
    }
  }

  mCurveIds[curve] = mPlot->addCurve(points, color);
}

void PlotsDialog::plotToolButtonToggled(bool b) {
  const PlotToolButton *tb = qobject_cast<const PlotToolButton *>(sender());
  EptAssert(tb, "ToolButton has to be PlotToolButton type");

  const Curves curve = tb->getCurve();
  mPlot->setCurveVisible(mCurveIds[curve], b);

  if (b) {
    if (curve == CURVE_INHARMONICITY) {
      mPlotToolButtons[CURVE_RECORDED]->setChecked(false);
      mPlotToolButtons[CURVE_COMPUTED]->setChecked(false);
      mPlotToolButtons[CURVE_TUNED]->setChecked(false);
      mPlot->setYAxisTitle(tr("Inharmonicity"));
      mPlot->setLogY(true);
    } else {
      mPlotToolButtons[CURVE_INHARMONICITY]->setChecked(false);
      mPlot->setYAxisTitle(tr("Frequency deviation [cent]"));
      mPlot->setLogY(false);
    }
  }
  mPlot->replot();
}
