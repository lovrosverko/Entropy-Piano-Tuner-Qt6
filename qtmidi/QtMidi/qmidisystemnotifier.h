#ifndef QMIDISYSTEMNOTIFIER_H
#define QMIDISYSTEMNOTIFIER_H

#include "qmidiautoconnector.h"

class QMidiSystemNotifier : public QObject {
    Q_OBJECT
public:
    explicit QMidiSystemNotifier(QObject *parent = nullptr) : QObject(parent) {}
signals:
    void inputDeviceAttached(const QMidiDeviceInfo &info);
    void inputDeviceDetached(const QMidiDeviceInfo &info);
    void inputDeviceCreated(const QMidiInput *input);
};

#endif // QMIDISYSTEMNOTIFIER_H
