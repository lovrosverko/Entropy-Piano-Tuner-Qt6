#include "audiointerfaceforqt.h"

#include <QMediaDevices>
#include <QSettings>

#include "core/audio/pcmdevice.h"

const int AudioInterfaceForQt::DEFAULT_BUFFER_SIZE_MS(100);

AudioInterfaceForQt::AudioInterfaceForQt(AudioMode mode, QObject *parent)
    : QObject(parent), mMode(mode),
      mSettingsPrefix(mode == AudioMode::Input ? "audio/input/"
                                               : "audio/output/"),
      mPCMDevice(this) {
  // default values, these can be changed
  mFormat.setSampleFormat(mode == AudioMode::Input ? QAudioFormat::Float
                                                   : QAudioFormat::Int16);
  mFormat.setSampleRate(mode == AudioMode::Input ? 48000 : 22050);
  mFormat.setChannelCount(mode == AudioMode::Input ? 1 : 2);
}

void AudioInterfaceForQt::reinitialize(int samplingRate, int channelCount,
                                       QAudioDevice deviceInfo,
                                       int bufferSizeMS) {
  exit();

  mDeviceInfo = deviceInfo;

  if (mMode == AudioMode::Input) {
    // Prefer native PipeWire/PulseAudio sample rate (48 kHz / 96 kHz) and
    // highest supported bit depth (Float / Int32 for 24-bit ADCs, fallback Int16).
    QAudioFormat preferred = deviceInfo.preferredFormat();
    int targetRate = samplingRate;
    if (preferred.isValid() && preferred.sampleRate() >= 44100 &&
        preferred.sampleRate() <= 96000) {
      if (samplingRate <= 0 || samplingRate == 44100 ||
          !deviceInfo.isFormatSupported(mFormat)) {
        targetRate = preferred.sampleRate();
      }
    }
    targetRate = std::clamp(targetRate,
                            std::max(22050, deviceInfo.minimumSampleRate()),
                            std::min(96000, std::max(48000, deviceInfo.maximumSampleRate())));

    const QList<QAudioFormat::SampleFormat> formatPriority = {
        QAudioFormat::Float, QAudioFormat::Int32, QAudioFormat::Int16};
    const QList<int> channelPriority = {channelCount > 0 ? channelCount : 1, 1,
                                        preferred.isValid() ? preferred.channelCount() : 2, 2};

    bool found = false;
    for (int ch : channelPriority) {
      if (ch <= 0) continue;
      for (auto sf : formatPriority) {
        QAudioFormat candidate;
        candidate.setSampleRate(targetRate);
        candidate.setChannelCount(ch);
        candidate.setSampleFormat(sf);
        if (deviceInfo.isFormatSupported(candidate)) {
          mFormat = candidate;
          found = true;
          break;
        }
      }
      if (found) break;
    }

    if (!found && preferred.isValid()) {
      LogW("Falling back to device preferred format: rate=%d, channels=%d, format=%d",
           preferred.sampleRate(), preferred.channelCount(),
           int(preferred.sampleFormat()));
      mFormat = preferred;
    }
    LogI("Selected input audio format: rate=%d Hz, channels=%d, sampleFormat=%d",
         mFormat.sampleRate(), mFormat.channelCount(), int(mFormat.sampleFormat()));
  } else {
    mFormat.setSampleRate(samplingRate);
    mFormat.setChannelCount(channelCount);
    mFormat.setSampleFormat(QAudioFormat::Int16);

    if (!deviceInfo.isFormatSupported(mFormat)) {
      QAudioFormat preferred = deviceInfo.preferredFormat();
      if (preferred.isValid() && preferred.sampleFormat() == QAudioFormat::Int16) {
        mFormat = preferred;
      }
    }
  }

  QAudio::Error err = createDevice(mFormat, deviceInfo, bufferSizeMS);
  if (err != QAudio::NoError) {
    LogE("Error creating audio device with error %d", err);
    return;
  }

  LogI("Initialized audio using device: %s", getDeviceName().c_str());

  QSettings s;
  s.setValue(mSettingsPrefix + "samplerate",
             QVariant::fromValue(mFormat.sampleRate()));
  s.setValue(mSettingsPrefix + "channels",
             QVariant::fromValue(mFormat.channelCount()));
  s.setValue(mSettingsPrefix + "devicename",
             QVariant::fromValue(mDeviceInfo.description()));
  s.setValue(mSettingsPrefix + "buffersize", QVariant::fromValue(bufferSizeMS));
}

void AudioInterfaceForQt::init() {
  QSettings s;

  // get device info
  mDeviceInfo = QAudioDevice(); // Null device
  QString deviceName = s.value(mSettingsPrefix + "devicename").toString();

  // Helper to find device
  auto findDevice = [&](const QList<QAudioDevice> &devices) {
    if (deviceName.isEmpty())
      return QAudioDevice();
    for (const auto &d : devices) {
      if (d.description() == deviceName)
        return d;
    }
    return QAudioDevice();
  };

  if (mMode == AudioMode::Input) {
    QList<QAudioDevice> devices = QMediaDevices::audioInputs();
    mDeviceInfo = findDevice(devices);
    if (mDeviceInfo.isNull())
      mDeviceInfo = QMediaDevices::defaultAudioInput();
  } else {
    QList<QAudioDevice> devices = QMediaDevices::audioOutputs();
    mDeviceInfo = findDevice(devices);
    if (mDeviceInfo.isNull())
      mDeviceInfo = QMediaDevices::defaultAudioOutput();
  }

  // get format (for input, prefer native device rate on first launch)
  int defaultRate = mFormat.sampleRate();
  if (mMode == AudioMode::Input && !mDeviceInfo.isNull()) {
    QAudioFormat pref = mDeviceInfo.preferredFormat();
    if (pref.isValid() && pref.sampleRate() >= 44100 && pref.sampleRate() <= 96000) {
      defaultRate = pref.sampleRate();
    }
  }
  mFormat.setSampleRate(s.value(mSettingsPrefix + "samplerate",
                                QVariant::fromValue(defaultRate))
                            .toInt());
  mFormat.setChannelCount(s.value(mSettingsPrefix + "channels",
                                  QVariant::fromValue(mFormat.channelCount()))
                              .toInt());

  // these settings are required
  if (mMode == AudioMode::Input) {
    mFormat.setChannelCount(1);
  }

  // buffer size
  int bufferSize = s.value(mSettingsPrefix + "buffersize",
                           QVariant::fromValue(DEFAULT_BUFFER_SIZE_MS))
                       .toInt();

  // initialize device
  reinitialize(mFormat.sampleRate(), mFormat.channelCount(), mDeviceInfo,
               bufferSize);
}

const std::string AudioInterfaceForQt::getDeviceName() const {
  return mDeviceInfo.description().toStdString();
}

int AudioInterfaceForQt::getSamplingRate() const {
  return mFormat.sampleRate();
}

int AudioInterfaceForQt::getChannelCount() const {
  return mFormat.channelCount();
}

PCMDevice *AudioInterfaceForQt::getDevice() const {
  return mPCMDevice.getDevice();
}

void AudioInterfaceForQt::setDevice(PCMDevice *device) {
  mPCMDevice.setDevice(device);
}

int AudioInterfaceForQt::getBufferSizeMS() const {
  QSettings s;
  return s
      .value(mSettingsPrefix + "buffersize",
             QVariant::fromValue(DEFAULT_BUFFER_SIZE_MS))
      .toInt();
}
