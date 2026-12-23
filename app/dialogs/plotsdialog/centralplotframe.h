/*****************************************************************************
 * Copyright 2016 Haye Hinrichsen, Christoph Wick
 * Native Qt6 QPainter replacement (no Qwt dependency)
 *****************************************************************************/

#ifndef CENTRALPLOTFRAME_H
#define CENTRALPLOTFRAME_H

#include <QColor>
#include <QPoint>
#include <QPolygonF>
#include <QRectF>
#include <QStack>
#include <QString>
#include <QVector>
#include <QWidget>

#include "prerequisites.h"

class CentralPlotFrame : public QWidget {
  Q_OBJECT
public:
  struct CurveData {
    QPolygonF points;
    QColor color;
    bool visible = false;
  };

  CentralPlotFrame(int numberOfKeys, int keyOffset, QWidget *parent = nullptr);

  int addCurve(const QPolygonF &points, const QColor &color);
  void setCurvePoints(int index, const QPolygonF &points);
  void setCurveVisible(int index, bool visible);
  bool isCurveVisible(int index) const;

  void setLogY(bool logY);
  void setXAxisTitle(const QString &title);
  void setYAxisTitle(const QString &title);
  void replot();

  double currentTickDistanceInPixel() const;

protected:
  void paintEvent(QPaintEvent *e) override;
  void mousePressEvent(QMouseEvent *e) override;
  void mouseMoveEvent(QMouseEvent *e) override;
  void mouseReleaseEvent(QMouseEvent *e) override;
  void wheelEvent(QWheelEvent *e) override;
  void resizeEvent(QResizeEvent *e) override;

signals:
  void keyWidthChanged(double width);

public slots:
  void resetView();
  void zoomGoNext();
  void zoomGoPrevious();
  void zoomGoLast();
  void zoomGoFirst();

private:
  QRect plotArea() const;
  QRectF computeAutoBounds() const;
  QPointF dataToScreen(const QPointF &dataPt, const QRect &area) const;
  QPointF screenToData(const QPointF &screenPt, const QRect &area) const;
  void pushZoomRect(const QRectF &rect);
  QString keyNameForIndex(int keyIndex) const;

  const int mNumberOfKeys;
  const int mKeyOffset;
  bool mLogY = false;
  QString mXAxisTitle;
  QString mYAxisTitle;

  QVector<CurveData> mCurves;
  QRectF mViewRect;
  QVector<QRectF> mZoomStack;
  int mZoomIndex = 0;

  bool mDraggingZoom = false;
  bool mDraggingPan = false;
  QPoint mDragStart;
  QPoint mDragCurrent;
  QRectF mPanStartRect;
};

#endif // CENTRALPLOTFRAME_H
