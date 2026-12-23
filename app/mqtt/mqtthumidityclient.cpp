#include "mqtthumidityclient.h"

#include <QDir>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QMetaObject>
#include <QSettings>
#include <QStandardPaths>
#include <cmath>
#include <mosquitto.h>

namespace {
struct MosquittoLibGuard {
    MosquittoLibGuard() { mosquitto_lib_init(); }
    ~MosquittoLibGuard() { mosquitto_lib_cleanup(); }
};
void ensureMosquittoInit() {
    static MosquittoLibGuard guard;
    (void)guard;
}
} // namespace

QString MqttConfig::defaultConfigPath() {
    const QString cfgDir = QDir::home().filePath(QStringLiteral(".config/entropy-piano-tuner"));
    return QDir(cfgDir).filePath(QStringLiteral("mqtt.conf"));
}

MqttConfig MqttConfig::load(const QString &path) {
    MqttConfig cfg;
    QSettings s(path, QSettings::IniFormat);
    s.beginGroup(QStringLiteral("MQTT"));
    cfg.enabled = s.value(QStringLiteral("enabled"), false).toBool();
    cfg.host = s.value(QStringLiteral("host"), QStringLiteral("127.0.0.1")).toString().trimmed();
    cfg.port = s.value(QStringLiteral("port"), 1883).toInt();
    cfg.username = s.value(QStringLiteral("username"), QString()).toString();
    cfg.password = s.value(QStringLiteral("password"), QString()).toString();
    cfg.topic = s.value(QStringLiteral("topic"), QStringLiteral("senzori/pianino/vlaga")).toString().trimmed();
    cfg.jsonKey = s.value(QStringLiteral("json_key"), QStringLiteral("humidity")).toString().trimmed();
    s.endGroup();
    if (cfg.port <= 0 || cfg.port > 65535) {
        cfg.port = 1883;
    }
    return cfg;
}

bool MqttConfig::save(const QString &path) const {
    QFileInfo fi(path);
    QDir().mkpath(fi.absolutePath());
    QSettings s(path, QSettings::IniFormat);
    s.beginGroup(QStringLiteral("MQTT"));
    s.setValue(QStringLiteral("enabled"), enabled);
    s.setValue(QStringLiteral("host"), host);
    s.setValue(QStringLiteral("port"), port);
    s.setValue(QStringLiteral("username"), username);
    s.setValue(QStringLiteral("password"), password);
    s.setValue(QStringLiteral("topic"), topic);
    s.setValue(QStringLiteral("json_key"), jsonKey);
    s.endGroup();
    s.sync();
    return s.status() == QSettings::NoError;
}

MqttHumidityClient::MqttHumidityClient(QObject *parent) : QObject(parent) {
    ensureMosquittoInit();
}

MqttHumidityClient::~MqttHumidityClient() {
    stop();
}

void MqttHumidityClient::configureAndStart(const MqttConfig &config) {
    stop();

    std::lock_guard<std::mutex> lock(mMutex);
    mConfig = config;
    mConnected.store(false);
    mHasHumidity.store(false);

    if (!mConfig.enabled || mConfig.host.isEmpty() || mConfig.topic.isEmpty()) {
        QMetaObject::invokeMethod(this, [this]() {
            emit connectionChanged(false);
        }, Qt::QueuedConnection);
        return;
    }

    mMosq = mosquitto_new(nullptr, true, this);
    if (!mMosq) {
        return;
    }

    if (!mConfig.username.isEmpty()) {
        const QByteArray userUtf8 = mConfig.username.toUtf8();
        const QByteArray passUtf8 = mConfig.password.toUtf8();
        mosquitto_username_pw_set(mMosq, userUtf8.constData(),
                                  mConfig.password.isEmpty() ? nullptr : passUtf8.constData());
    }

    mosquitto_connect_callback_set(mMosq, &MqttHumidityClient::onConnectCallback);
    mosquitto_disconnect_callback_set(mMosq, &MqttHumidityClient::onDisconnectCallback);
    mosquitto_message_callback_set(mMosq, &MqttHumidityClient::onMessageCallback);
    mosquitto_reconnect_delay_set(mMosq, 2, 30, true);

    // Start network loop in background thread first, then connect asynchronously
    // so an unreachable broker never blocks the UI or audio thread.
    if (mosquitto_loop_start(mMosq) == MOSQ_ERR_SUCCESS) {
        const QByteArray hostUtf8 = mConfig.host.toUtf8();
        mosquitto_connect_async(mMosq, hostUtf8.constData(), mConfig.port, 30);
    } else {
        mosquitto_destroy(mMosq);
        mMosq = nullptr;
    }
}

void MqttHumidityClient::stop() {
    std::lock_guard<std::mutex> lock(mMutex);
    if (mMosq) {
        mosquitto_disconnect(mMosq);
        mosquitto_loop_stop(mMosq, true);
        mosquitto_destroy(mMosq);
        mMosq = nullptr;
    }
    mConnected.store(false);
}

bool MqttHumidityClient::parseHumidityPayload(const QByteArray &payload,
                                              const QString &jsonKey,
                                              double *outValue) {
    if (!outValue) return false;
    const QByteArray trimmed = payload.trimmed();
    if (trimmed.isEmpty()) return false;

    // 1. Direct numeric value (e.g. "35.4")
    bool ok = false;
    double val = QString::fromUtf8(trimmed).toDouble(&ok);
    if (ok && std::isfinite(val)) {
        *outValue = val;
        return true;
    }

    // 2. JSON object payload (e.g. {"humidity": 35.4, "temperature": 21.2})
    QJsonParseError err{};
    const QJsonDocument doc = QJsonDocument::fromJson(trimmed, &err);
    if (err.error != QJsonParseError::NoError || !doc.isObject()) {
        return false;
    }

    const QString keyPath = jsonKey.isEmpty() ? QStringLiteral("humidity") : jsonKey;
    const QStringList parts = keyPath.split(QLatin1Char('.'), Qt::SkipEmptyParts);
    QJsonValue current = doc.object();
    for (const QString &part : parts) {
        if (!current.isObject()) return false;
        current = current.toObject().value(part);
        if (current.isUndefined() || current.isNull()) return false;
    }

    if (current.isDouble()) {
        val = current.toDouble();
        if (std::isfinite(val)) {
            *outValue = val;
            return true;
        }
    } else if (current.isString()) {
        val = current.toString().trimmed().toDouble(&ok);
        if (ok && std::isfinite(val)) {
            *outValue = val;
            return true;
        }
    }
    return false;
}

void MqttHumidityClient::onConnectCallback(struct mosquitto *mosq, void *userdata, int rc) {
    auto *self = static_cast<MqttHumidityClient *>(userdata);
    if (!self) return;
    if (rc == 0) {
        self->mConnected.store(true);
        const QByteArray topicUtf8 = self->mConfig.topic.toUtf8();
        mosquitto_subscribe(mosq, nullptr, topicUtf8.constData(), 0);
        QMetaObject::invokeMethod(self, [self]() {
            emit self->connectionChanged(true);
        }, Qt::QueuedConnection);
    } else {
        self->mConnected.store(false);
        QMetaObject::invokeMethod(self, [self]() {
            emit self->connectionChanged(false);
        }, Qt::QueuedConnection);
    }
}

void MqttHumidityClient::onDisconnectCallback(struct mosquitto *, void *userdata, int) {
    auto *self = static_cast<MqttHumidityClient *>(userdata);
    if (!self) return;
    self->mConnected.store(false);
    QMetaObject::invokeMethod(self, [self]() {
        emit self->connectionChanged(false);
    }, Qt::QueuedConnection);
}

void MqttHumidityClient::onMessageCallback(struct mosquitto *, void *userdata,
                                           const struct mosquitto_message *message) {
    auto *self = static_cast<MqttHumidityClient *>(userdata);
    if (!self || !message || !message->payload || message->payloadlen <= 0) return;
    QByteArray payload(static_cast<const char *>(message->payload), message->payloadlen);
    self->handleMessagePayload(payload);
}

void MqttHumidityClient::handleMessagePayload(const QByteArray &payload) {
    double rh = 0.0;
    if (parseHumidityPayload(payload, mConfig.jsonKey, &rh)) {
        mLastHumidity.store(rh);
        mHasHumidity.store(true);
        QMetaObject::invokeMethod(this, [this, rh]() {
            emit humidityUpdated(rh);
        }, Qt::QueuedConnection);
    }
}
