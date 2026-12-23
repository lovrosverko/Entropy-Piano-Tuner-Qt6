#ifndef MQTTSETTINGSDIALOG_H
#define MQTTSETTINGSDIALOG_H

#include "mqtthumidityclient.h"
#include <QDialog>

class QCheckBox;
class QLineEdit;
class QSpinBox;

class MqttSettingsDialog : public QDialog {
    Q_OBJECT
public:
    explicit MqttSettingsDialog(const MqttConfig &initial, QWidget *parent = nullptr);
    MqttConfig config() const;

private:
    QCheckBox *mEnabledCheck;
    QLineEdit *mHostEdit;
    QSpinBox *mPortSpin;
    QLineEdit *mUserEdit;
    QLineEdit *mPassEdit;
    QLineEdit *mTopicEdit;
    QLineEdit *mJsonKeyEdit;
};

#endif // MQTTSETTINGSDIALOG_H
