/*****************************************************************************
 * Copyright 2016 Haye Hinrichsen, Christoph Wick
 * Native Qt6 QPainter replacement (no Qwt dependency)
 *****************************************************************************/

#ifndef PLOTSDIALOG_H
#define PLOTSDIALOG_H

#include <QDialog>
#include <QToolButton>
#include <array>

#include "prerequisites.h"

#include "centralplotframe.h"
#include "core/piano/piano.h"

class PlotToolButton;

class PlotsDialog : public QDialog
{
    Q_OBJECT
public:
    enum Curves {
        CURVE_INHARMONICITY = 0,
        CURVE_RECORDED,
        CURVE_COMPUTED,
        CURVE_TUNED,

        CURVE_COUNT
    };

    PlotsDialog(const Piano &piano, QWidget *parent);
    virtual ~PlotsDialog();

private:
    int getKeyOffset();
    void prepareCurve(Curves curve);

private slots:
    void plotToolButtonToggled(bool);

private:
    CentralPlotFrame *mPlot;
    std::array<int, CURVE_COUNT> mCurveIds;
    std::array<PlotToolButton *, CURVE_COUNT> mPlotToolButtons;

    const Piano &mPiano;
    const Keyboard &mKeyboard;
};

class PlotToolButton : public QToolButton {
    Q_OBJECT
public:
    PlotToolButton(PlotsDialog::Curves curve) :
        mCurve(curve) {
    }
    const PlotsDialog::Curves &getCurve() const {return mCurve;}
private:
    const PlotsDialog::Curves mCurve;
};
#endif // PLOTSDIALOG_H
