#ifndef MQTTHUMIDITYCLIENT_H
#define MQTTHUMIDITYCLIENT_H

#include <QByteArray>
#include <QObject>
#include <QString>
#include <atomic>
#include <mutex>

struct mosquitto;

struct MqttConfig {
    bool enabled = false;
    QString host = QStringLiteral("127.0.0.1");
    int port = 1883;
    QString username;
    QString password;
    QString topic = QStringLiteral("senzori/pianino/vlaga");
    QString jsonKey = QStringLiteral("humidity");

    static QString defaultConfigPath();
    static MqttConfig load(const QString &path = defaultConfigPath());
    bool save(const QString &path = defaultConfigPath()) const;
};

class MqttHumidityClient : public QObject {
    Q_OBJECT
public:
    explicit MqttHumidityClient(QObject *parent = nullptr);
    ~MqttHumidityClient() override;

    void configureAndStart(const MqttConfig &config);
    void stop();

    const MqttConfig &config() const { return mConfig; }
    bool hasHumidity() const { return mHasHumidity.load(); }
    double lastHumidity() const { return mLastHumidity.load(); }
    bool isConnected() const { return mConnected.load(); }

    static bool parseHumidityPayload(const QByteArray &payload,
                                     const QString &jsonKey,
                                     double *outValue);

signals:
    void humidityUpdated(double humidityPercent);
    void connectionChanged(bool connected);

private:
    static void onConnectCallback(struct mosquitto *mosq, void *userdata, int rc);
    static void onDisconnectCallback(struct mosquitto *mosq, void *userdata, int rc);
    static void onMessageCallback(struct mosquitto *mosq, void *userdata,
                                  const struct mosquitto_message *message);

    void handleMessagePayload(const QByteArray &payload);

    MqttConfig mConfig;
    struct mosquitto *mMosq = nullptr;
    std::mutex mMutex;
    std::atomic<bool> mConnected{false};
    std::atomic<bool> mHasHumidity{false};
    std::atomic<double> mLastHumidity{0.0};
};

#endif // MQTTHUMIDITYCLIENT_H
