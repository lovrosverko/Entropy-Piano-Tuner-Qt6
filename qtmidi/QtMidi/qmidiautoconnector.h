#ifndef QMIDIAUTOCONNECTOR_H
#define QMIDIAUTOCONNECTOR_H

#include <QList>
#include <QMetaType>
#include <QObject>
#include <QString>

namespace QMidi {
enum Mode {
    MidiInput = 0,
    MidiOutput = 1
};
}

class QMidiMessage {
public:
    QMidiMessage() = default;
    quint8 byte0() const { return 0; }
    quint8 byte1() const { return 0; }
    quint8 byte2() const { return 0; }
    quint8 command() const { return 0; }
    double timestamp() const { return 0.0; }
};

class QMidiDeviceInfo {
public:
    QMidiDeviceInfo() = default;
    bool isNull() const { return true; }
    QString deviceName() const { return QString(); }
    bool operator==(const QMidiDeviceInfo &) const { return true; }
    static QList<QMidiDeviceInfo> availableDevices(QMidi::Mode) { return {}; }
};

Q_DECLARE_METATYPE(QMidiDeviceInfo)

class QMidiInput : public QObject {
    Q_OBJECT
public:
    explicit QMidiInput(QObject *parent = nullptr) : QObject(parent) {}
    QMidiDeviceInfo deviceInfo() const { return QMidiDeviceInfo(); }
signals:
    void notify(const QMidiMessage &message);
};

class QMidiAutoConnector : public QObject {
    Q_OBJECT
public:
    explicit QMidiAutoConnector(QObject *parent = nullptr) : QObject(parent) {}
    bool isAutoConnectEnabled(QMidi::Mode) const { return false; }
    void setAutoConnect(QMidi::Mode, bool) {}
    void disconnectFromAll(QMidi::Mode) {}
    void connectWith(const QMidiDeviceInfo &, QMidi::Mode) {}
    template <typename T>
    QList<const T *> devices() const { return {}; }
    template <typename T>
    const T *device() const { return nullptr; }
public slots:
    void setAutoConnectToInput(bool enabled) { emit autoConnectToInputChanged(enabled); }
signals:
    void inputDeviceCreated(const QMidiInput *input);
    void autoConnectToInputChanged(bool enabled);
};

#endif // QMIDIAUTOCONNECTOR_H
