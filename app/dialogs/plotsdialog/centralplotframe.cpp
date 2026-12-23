/*****************************************************************************
 * Copyright 2016 Haye Hinrichsen, Christoph Wick
 * Native Qt6 QPainter replacement (no Qwt dependency)
 *****************************************************************************/

#include "centralplotframe.h"

#include <QMouseEvent>
#include <QPainter>
#include <QPalette>
#include <QWheelEvent>
#include <algorithm>
#include <cmath>
#include <limits>

namespace {
constexpr int kLeftMargin = 72;
constexpr int kRightMargin = 20;
constexpr int kTopMargin = 18;
constexpr int kBottomMargin = 52;
} // namespace

CentralPlotFrame::CentralPlotFrame(int numberOfKeys, int keyOffset,
                                   QWidget *parent)
    : QWidget(parent), mNumberOfKeys(numberOfKeys), mKeyOffset(keyOffset) {
  setMinimumSize(420, 260);
  setMouseTracking(true);
  mViewRect = QRectF(mKeyOffset, -50.0, mNumberOfKeys, 100.0);
  mZoomStack.push_back(mViewRect);
  mZoomIndex = 0;
}

int CentralPlotFrame::addCurve(const QPolygonF &points, const QColor &color) {
  CurveData c;
  c.points = points;
  c.color = color;
  c.visible = false;
  mCurves.push_back(c);
  return mCurves.size() - 1;
}

void CentralPlotFrame::setCurvePoints(int index, const QPolygonF &points) {
  if (index >= 0 && index < mCurves.size()) {
    mCurves[index].points = points;
  }
}

void CentralPlotFrame::setCurveVisible(int index, bool visible) {
  if (index >= 0 && index < mCurves.size()) {
    mCurves[index].visible = visible;
  }
}

bool CentralPlotFrame::isCurveVisible(int index) const {
  if (index >= 0 && index < mCurves.size()) {
    return mCurves[index].visible;
  }
  return false;
}

void CentralPlotFrame::setLogY(bool logY) {
  if (mLogY != logY) {
    mLogY = logY;
    resetView();
  }
}

void CentralPlotFrame::setXAxisTitle(const QString &title) {
  mXAxisTitle = title;
  update();
}

void CentralPlotFrame::setYAxisTitle(const QString &title) {
  mYAxisTitle = title;
  update();
}

void CentralPlotFrame::replot() {
  if (mZoomIndex == 0) {
    mViewRect = computeAutoBounds();
    if (!mZoomStack.isEmpty()) {
      mZoomStack[0] = mViewRect;
    }
  }
  update();
}

QRect CentralPlotFrame::plotArea() const {
  return QRect(kLeftMargin, kTopMargin,
               std::max(10, width() - kLeftMargin - kRightMargin),
               std::max(10, height() - kTopMargin - kBottomMargin));
}

double CentralPlotFrame::currentTickDistanceInPixel() const {
  const QRect area = plotArea();
  if (mViewRect.width() <= 0.0) {
    return 4.0;
  }
  return std::max(2.0, area.width() / mViewRect.width());
}

QRectF CentralPlotFrame::computeAutoBounds() const {
  double xMin = static_cast<double>(mKeyOffset);
  double xMax = static_cast<double>(mKeyOffset + mNumberOfKeys);
  double yMin = std::numeric_limits<double>::max();
  double yMax = std::numeric_limits<double>::lowest();
  bool hasPoint = false;

  for (const auto &curve : mCurves) {
    if (!curve.visible) {
      continue;
    }
    for (const QPointF &pt : curve.points) {
      if (!std::isfinite(pt.y())) {
        continue;
      }
      if (mLogY && pt.y() <= 0.0) {
        continue;
      }
      yMin = std::min(yMin, pt.y());
      yMax = std::max(yMax, pt.y());
      hasPoint = true;
    }
  }

  if (!hasPoint) {
    if (mLogY) {
      yMin = 1e-5;
      yMax = 1e-1;
    } else {
      yMin = -50.0;
      yMax = 50.0;
    }
  } else if (mLogY) {
    double logMin = std::floor(std::log10(std::max(1e-7, yMin)));
    double logMax = std::ceil(std::log10(std::max(1e-6, yMax)));
    if (logMax <= logMin) {
      logMax = logMin + 1.0;
    }
    yMin = std::pow(10.0, logMin);
    yMax = std::pow(10.0, logMax);
  } else {
    double span = yMax - yMin;
    if (span < 10.0) {
      double mid = 0.5 * (yMin + yMax);
      yMin = mid - 10.0;
      yMax = mid + 10.0;
    } else {
      yMin -= span * 0.1;
      yMax += span * 0.1;
    }
  }

  return QRectF(xMin, yMin, xMax - xMin, yMax - yMin);
}

QPointF CentralPlotFrame::dataToScreen(const QPointF &dataPt,
                                       const QRect &area) const {
  double nx = (dataPt.x() - mViewRect.left()) / std::max(1e-9, mViewRect.width());
  double ny = 0.0;
  if (mLogY) {
    double lMin = std::log10(std::max(1e-9, mViewRect.top()));
    double lMax = std::log10(std::max(1e-8, mViewRect.bottom()));
    double lv = std::log10(std::max(1e-9, dataPt.y()));
    ny = (lv - lMin) / std::max(1e-9, lMax - lMin);
  } else {
    ny = (dataPt.y() - mViewRect.top()) / std::max(1e-9, mViewRect.height());
  }
  double sx = area.left() + nx * area.width();
  double sy = area.bottom() - ny * area.height();
  return QPointF(sx, sy);
}

QPointF CentralPlotFrame::screenToData(const QPointF &screenPt,
                                       const QRect &area) const {
  double nx = (screenPt.x() - area.left()) / std::max(1.0, double(area.width()));
  double ny = (area.bottom() - screenPt.y()) / std::max(1.0, double(area.height()));
  double dx = mViewRect.left() + nx * mViewRect.width();
  double dy = 0.0;
  if (mLogY) {
    double lMin = std::log10(std::max(1e-9, mViewRect.top()));
    double lMax = std::log10(std::max(1e-8, mViewRect.bottom()));
    dy = std::pow(10.0, lMin + ny * (lMax - lMin));
  } else {
    dy = mViewRect.top() + ny * mViewRect.height();
  }
  return QPointF(dx, dy);
}

void CentralPlotFrame::pushZoomRect(const QRectF &rect) {
  if (rect.width() <= 0.5 || rect.height() <= 0.0) {
    return;
  }
  mZoomStack.resize(mZoomIndex + 1);
  mZoomStack.push_back(rect);
  mZoomIndex = mZoomStack.size() - 1;
  mViewRect = rect;
  emit keyWidthChanged(currentTickDistanceInPixel());
  update();
}

QString CentralPlotFrame::keyNameForIndex(int keyIndex) const {
  static const char *kNames[12] = {"A",  "A#", "B",  "C",  "C#", "D",
                                   "D#", "E",  "F",  "F#", "G",  "G#"};
  int mod = ((keyIndex % 12) + 12) % 12;
  int octave = (keyIndex + 9) / 12;
  return QString("%1%2").arg(kNames[mod]).arg(octave);
}

void CentralPlotFrame::paintEvent(QPaintEvent *) {
  QPainter p(this);
  p.setRenderHint(QPainter::Antialiasing, true);

  const QPalette pal = palette();
  const QColor bgColor = pal.color(QPalette::Window);
  const QColor canvasColor = pal.color(QPalette::Base);
  const QColor textColor = pal.color(QPalette::Text);
  const bool isDark = canvasColor.lightness() < 128;
  const QColor majorGridColor = isDark ? QColor(90, 96, 108) : QColor(140, 140, 140);
  const QColor minorGridColor = isDark ? QColor(52, 56, 64) : QColor(220, 220, 220);
  const QColor zeroLineColor = isDark ? QColor(180, 190, 205) : QColor(40, 40, 40);

  p.fillRect(rect(), bgColor);
  const QRect area = plotArea();
  p.fillRect(area, canvasColor);

  // Grid & ticks
  p.save();
  p.setClipRect(area);

  // Vertical X grid (keys)
  int firstKey = static_cast<int>(std::floor(mViewRect.left()));
  int lastKey = static_cast<int>(std::ceil(mViewRect.right()));
  for (int k = firstKey; k <= lastKey; ++k) {
    double sx = dataToScreen(QPointF(k, mViewRect.top()), area).x();
    bool isOctaveC = (((k - 3) % 12 + 12) % 12) == 0;
    p.setPen(QPen(isOctaveC ? majorGridColor : minorGridColor, isOctaveC ? 1.2 : 0.7));
    p.drawLine(QPointF(sx, area.top()), QPointF(sx, area.bottom()));
  }

  // Horizontal Y grid
  QVector<double> yTicks;
  if (mLogY) {
    int eMin = static_cast<int>(std::floor(std::log10(std::max(1e-9, mViewRect.top()))));
    int eMax = static_cast<int>(std::ceil(std::log10(std::max(1e-8, mViewRect.bottom()))));
    for (int e = eMin; e <= eMax; ++e) {
      yTicks.push_back(std::pow(10.0, e));
    }
  } else {
    double span = std::max(1e-6, mViewRect.height());
    double rawStep = span / 6.0;
    double mag = std::pow(10.0, std::floor(std::log10(rawStep)));
    double step = mag;
    if (rawStep / mag > 5.0) step = 10.0 * mag;
    else if (rawStep / mag > 2.0) step = 5.0 * mag;
    else if (rawStep / mag > 1.0) step = 2.0 * mag;
    double firstY = std::ceil(mViewRect.top() / step) * step;
    for (double y = firstY; y <= mViewRect.bottom() + 1e-9; y += step) {
      yTicks.push_back(y);
    }
  }

  for (double y : yTicks) {
    double sy = dataToScreen(QPointF(mViewRect.left(), y), area).y();
    p.setPen(QPen(majorGridColor, 1.0, Qt::DotLine));
    p.drawLine(QPointF(area.left(), sy), QPointF(area.right(), sy));
  }

  // Zero line for linear cents
  if (!mLogY && mViewRect.top() <= 0.0 && mViewRect.bottom() >= 0.0) {
    double sy0 = dataToScreen(QPointF(mViewRect.left(), 0.0), area).y();
    p.setPen(QPen(zeroLineColor, 1.8));
    p.drawLine(QPointF(area.left(), sy0), QPointF(area.right(), sy0));
  }

  // Curves
  const double halfTick = std::max(1.5, currentTickDistanceInPixel() * 0.45);
  for (const auto &curve : mCurves) {
    if (!curve.visible) {
      continue;
    }
    p.setPen(QPen(curve.color, 2.4));
    for (const QPointF &pt : curve.points) {
      if (!std::isfinite(pt.y())) continue;
      if (mLogY && pt.y() <= 0.0) continue;
      QPointF s = dataToScreen(pt, area);
      p.drawLine(QPointF(s.x() - halfTick, s.y()),
                 QPointF(s.x() + halfTick, s.y()));
    }
  }

  // Selection zoom rectangle
  if (mDraggingZoom) {
    QRect sel = QRect(mDragStart, mDragCurrent).normalized();
    p.setPen(QPen(QColor(80, 170, 255), 1.5, Qt::DashLine));
    p.setBrush(QColor(80, 170, 255, 40));
    p.drawRect(sel);
  }

  p.restore();

  // Frame border
  p.setPen(QPen(majorGridColor, 1.2));
  p.drawRect(area);

  // X-axis tick labels
  p.setPen(textColor);
  QFont tickFont = font();
  tickFont.setPointSize(std::max(8, tickFont.pointSize() - 1));
  p.setFont(tickFont);
  for (int k = firstKey; k <= lastKey; ++k) {
    bool isOctaveC = (((k - 3) % 12 + 12) % 12) == 0;
    if (isOctaveC || k == 0) {
      double sx = dataToScreen(QPointF(k + 0.5, mViewRect.top()), area).x();
      if (sx >= area.left() && sx <= area.right()) {
        p.drawText(QRectF(sx - 20, area.bottom() + 4, 40, 18),
                   Qt::AlignCenter, keyNameForIndex(k));
      }
    }
  }

  // Y-axis tick labels
  for (double y : yTicks) {
    double sy = dataToScreen(QPointF(mViewRect.left(), y), area).y();
    if (sy >= area.top() - 8 && sy <= area.bottom() + 8) {
      QString label = mLogY ? QString::number(y, 'g', 2) : QString::number(y, 'f', 0);
      p.drawText(QRectF(4, sy - 9, kLeftMargin - 10, 18),
                 Qt::AlignRight | Qt::AlignVCenter, label);
    }
  }

  // Axis titles
  QFont titleFont = font();
  titleFont.setBold(true);
  p.setFont(titleFont);
  if (!mXAxisTitle.isEmpty()) {
    p.drawText(QRect(area.left(), height() - 24, area.width(), 20),
               Qt::AlignCenter, mXAxisTitle);
  }
  if (!mYAxisTitle.isEmpty()) {
    p.save();
    p.translate(16, area.center().y());
    p.rotate(-90);
    p.drawText(QRect(-area.height() / 2, -10, area.height(), 20),
               Qt::AlignCenter, mYAxisTitle);
    p.restore();
  }
}

void CentralPlotFrame::mousePressEvent(QMouseEvent *e) {
  if (e->button() == Qt::LeftButton && plotArea().contains(e->pos())) {
    mDragStart = e->pos();
    mDragCurrent = e->pos();
    if (e->modifiers() & Qt::ControlModifier) {
      mDraggingPan = true;
      mPanStartRect = mViewRect;
    } else {
      mDraggingZoom = true;
    }
  } else if (e->button() == Qt::RightButton) {
    zoomGoPrevious();
  }
}

void CentralPlotFrame::mouseMoveEvent(QMouseEvent *e) {
  if (mDraggingZoom) {
    mDragCurrent = e->pos();
    update();
  } else if (mDraggingPan) {
    const QRect area = plotArea();
    QPointF p0 = screenToData(mDragStart, area);
    QPointF p1 = screenToData(e->pos(), area);
    QRectF r = mPanStartRect;
    r.translate(p0.x() - p1.x(), mLogY ? 0.0 : (p0.y() - p1.y()));
    mViewRect = r;
    update();
  }
}

void CentralPlotFrame::mouseReleaseEvent(QMouseEvent *e) {
  if (e->button() == Qt::LeftButton) {
    if (mDraggingZoom) {
      mDraggingZoom = false;
      QRect sel = QRect(mDragStart, e->pos()).normalized();
      if (sel.width() > 8 && sel.height() > 8) {
        const QRect area = plotArea();
        QPointF d1 = screenToData(sel.bottomLeft(), area);
        QPointF d2 = screenToData(sel.topRight(), area);
        QRectF newRect(std::min(d1.x(), d2.x()), std::min(d1.y(), d2.y()),
                       std::abs(d2.x() - d1.x()), std::abs(d2.y() - d1.y()));
        pushZoomRect(newRect);
      } else {
        update();
      }
    } else if (mDraggingPan) {
      mDraggingPan = false;
      pushZoomRect(mViewRect);
    }
  }
}

void CentralPlotFrame::wheelEvent(QWheelEvent *e) {
  const double factor = (e->angleDelta().y() > 0) ? 0.85 : 1.18;
  const QRect area = plotArea();
  QPointF center = screenToData(e->position(), area);
  double newW = std::clamp(mViewRect.width() * factor, 4.0, double(mNumberOfKeys * 2));
  double newX = center.x() - (center.x() - mViewRect.left()) * (newW / mViewRect.width());

  QRectF r;
  if (mLogY) {
    double lMin = std::log10(std::max(1e-9, mViewRect.top()));
    double lMax = std::log10(std::max(1e-8, mViewRect.bottom()));
    double lC = std::log10(std::max(1e-9, center.y()));
    double newSpan = (lMax - lMin) * factor;
    double nMin = lC - (lC - lMin) * factor;
    r = QRectF(newX, std::pow(10.0, nMin), newW,
               std::pow(10.0, nMin + newSpan) - std::pow(10.0, nMin));
  } else {
    double newH = std::clamp(mViewRect.height() * factor, 2.0, 2000.0);
    double newY = center.y() - (center.y() - mViewRect.top()) * (newH / mViewRect.height());
    r = QRectF(newX, newY, newW, newH);
  }
  pushZoomRect(r);
}

void CentralPlotFrame::resizeEvent(QResizeEvent *e) {
  QWidget::resizeEvent(e);
  emit keyWidthChanged(currentTickDistanceInPixel());
}

void CentralPlotFrame::resetView() {
  mViewRect = computeAutoBounds();
  mZoomStack.clear();
  mZoomStack.push_back(mViewRect);
  mZoomIndex = 0;
  emit keyWidthChanged(currentTickDistanceInPixel());
  update();
}

void CentralPlotFrame::zoomGoFirst() {
  if (!mZoomStack.isEmpty()) {
    mZoomIndex = 0;
    mViewRect = mZoomStack[mZoomIndex];
    emit keyWidthChanged(currentTickDistanceInPixel());
    update();
  }
}

void CentralPlotFrame::zoomGoLast() {
  if (!mZoomStack.isEmpty()) {
    mZoomIndex = mZoomStack.size() - 1;
    mViewRect = mZoomStack[mZoomIndex];
    emit keyWidthChanged(currentTickDistanceInPixel());
    update();
  }
}

void CentralPlotFrame::zoomGoNext() {
  if (mZoomIndex + 1 < mZoomStack.size()) {
    ++mZoomIndex;
    mViewRect = mZoomStack[mZoomIndex];
    emit keyWidthChanged(currentTickDistanceInPixel());
    update();
  }
}

void CentralPlotFrame::zoomGoPrevious() {
  if (mZoomIndex > 0) {
    --mZoomIndex;
    mViewRect = mZoomStack[mZoomIndex];
    emit keyWidthChanged(currentTickDistanceInPixel());
    update();
  }
}
