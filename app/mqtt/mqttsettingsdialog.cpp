#include "mqttsettingsdialog.h"

#include <QCheckBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QSpinBox>
#include <QVBoxLayout>

MqttSettingsDialog::MqttSettingsDialog(const MqttConfig &initial, QWidget *parent)
    : QDialog(parent) {
    setWindowTitle(tr("MQTT postavke (vlaga zraka)"));
    setMinimumWidth(420);

    auto *mainLayout = new QVBoxLayout(this);
    auto *form = new QFormLayout();

    mEnabledCheck = new QCheckBox(tr("Omogući automatsko očitanje vlage putem MQTT-a"), this);
    mEnabledCheck->setChecked(initial.enabled);
    mainLayout->addWidget(mEnabledCheck);

    mHostEdit = new QLineEdit(initial.host, this);
    mHostEdit->setPlaceholderText(QStringLiteral("192.168.1.10 ili homeassistant.local"));
    form->addRow(tr("Broker host:"), mHostEdit);

    mPortSpin = new QSpinBox(this);
    mPortSpin->setRange(1, 65535);
    mPortSpin->setValue(initial.port);
    form->addRow(tr("Port:"), mPortSpin);

    mUserEdit = new QLineEdit(initial.username, this);
    mUserEdit->setPlaceholderText(tr("(opcionalno)"));
    form->addRow(tr("Korisničko ime:"), mUserEdit);

    mPassEdit = new QLineEdit(initial.password, this);
    mPassEdit->setEchoMode(QLineEdit::Password);
    mPassEdit->setPlaceholderText(tr("(opcionalno)"));
    form->addRow(tr("Lozinka:"), mPassEdit);

    mTopicEdit = new QLineEdit(initial.topic, this);
    mTopicEdit->setPlaceholderText(QStringLiteral("zigbee2mqtt/senzor_dnevni/humidity"));
    form->addRow(tr("MQTT topic:"), mTopicEdit);

    mJsonKeyEdit = new QLineEdit(initial.jsonKey, this);
    mJsonKeyEdit->setPlaceholderText(QStringLiteral("humidity (ostavi prazno za čisti broj)"));
    form->addRow(tr("JSON ključ:"), mJsonKeyEdit);

    mainLayout->addLayout(form);

    auto *hint = new QLabel(
        tr("Konfiguracija se sprema u: %1").arg(MqttConfig::defaultConfigPath()), this);
    hint->setWordWrap(true);
    hint->setStyleSheet("color: #9aa6ba; font-size: 11px;");
    mainLayout->addWidget(hint);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    mainLayout->addWidget(buttons);
}

MqttConfig MqttSettingsDialog::config() const {
    MqttConfig cfg;
    cfg.enabled = mEnabledCheck->isChecked();
    cfg.host = mHostEdit->text().trimmed();
    cfg.port = mPortSpin->value();
    cfg.username = mUserEdit->text();
    cfg.password = mPassEdit->text();
    cfg.topic = mTopicEdit->text().trimmed();
    cfg.jsonKey = mJsonKeyEdit->text().trimmed();
    return cfg;
}
