#include "qtpcmdevice.h"
#include "audioplayerforqt.h"
#include "core/audio/recorder/audiorecorder.h"
#include <algorithm>
#include <cstdint>
#include <limits>

QtPCMDevice::QtPCMDevice(AudioInterfaceForQt *audioInterface)
    : mAudioInterface(audioInterface) {
    EptAssert(audioInterface, "A valid audio interface is required");
}

bool QtPCMDevice::open(OpenMode mode) {
    if (mDevice) {
        mDevice->open(mAudioInterface);
    }
    return QIODevice::open(mode);
}

void QtPCMDevice::close() {
    if (mDevice) {
        mDevice->close();
    }

    QIODevice::close();
}

void QtPCMDevice::setDevice(PCMDevice *device) {
    if (isOpen() && mDevice) {
        mDevice->close();
    }
    mDevice = device;
    if (isOpen() && mDevice) {
        mDevice->open(mAudioInterface);
    }
}

qint64 QtPCMDevice::readData(char *data, qint64 maxSize) {
    if (mDevice) {
        return mDevice->read(data, maxSize);
    }

    std::fill(data, data + maxSize, 0);
    return maxSize;
}

qint64 QtPCMDevice::writeData(const char *data, qint64 maxSize) {
    if (!mDevice || maxSize <= 0) {
        return 0;
    }

    auto *recorder = dynamic_cast<AudioRecorder *>(mDevice);
    if (!recorder) {
        return mDevice->write(data, maxSize);
    }

    const QAudioFormat &fmt = mAudioInterface->getFormat();
    const int channels = std::max(1, fmt.channelCount());
    const int bytesPerSample = fmt.bytesPerSample();
    const int bytesPerFrame = bytesPerSample * channels;
    if (bytesPerFrame <= 0) {
        return 0;
    }

    const qint64 frameCount = maxSize / bytesPerFrame;
    if (frameCount <= 0) {
        return 0;
    }

    // Fast path for mono Int16
    if (channels == 1 && fmt.sampleFormat() == QAudioFormat::Int16) {
        return mDevice->write(data, frameCount * bytesPerFrame);
    }

    // High-resolution conversion (Float / Int32 for 24-bit ADCs / Int16 / UInt8)
    // with automatic mono downmix if the hardware requires multi-channel capture.
    AudioRecorder::PacketType packet(static_cast<size_t>(frameCount), 0.0);
    const double invCh = 1.0 / static_cast<double>(channels);

    switch (fmt.sampleFormat()) {
    case QAudioFormat::Float: {
        const float *src = reinterpret_cast<const float *>(data);
        for (qint64 i = 0; i < frameCount; ++i) {
            double sum = 0.0;
            for (int c = 0; c < channels; ++c) {
                sum += static_cast<double>(src[i * channels + c]);
            }
            packet[static_cast<size_t>(i)] = std::clamp(sum * invCh, -1.0, 1.0);
        }
        break;
    }
    case QAudioFormat::Int32: {
        const int32_t *src = reinterpret_cast<const int32_t *>(data);
        constexpr double invMax = 1.0 / static_cast<double>(std::numeric_limits<int32_t>::max());
        for (qint64 i = 0; i < frameCount; ++i) {
            double sum = 0.0;
            for (int c = 0; c < channels; ++c) {
                sum += static_cast<double>(src[i * channels + c]) * invMax;
            }
            packet[static_cast<size_t>(i)] = std::clamp(sum * invCh, -1.0, 1.0);
        }
        break;
    }
    case QAudioFormat::Int16: {
        const int16_t *src = reinterpret_cast<const int16_t *>(data);
        constexpr double invMax = 1.0 / static_cast<double>(std::numeric_limits<int16_t>::max());
        for (qint64 i = 0; i < frameCount; ++i) {
            double sum = 0.0;
            for (int c = 0; c < channels; ++c) {
                sum += static_cast<double>(src[i * channels + c]) * invMax;
            }
            packet[static_cast<size_t>(i)] = std::clamp(sum * invCh, -1.0, 1.0);
        }
        break;
    }
    case QAudioFormat::UInt8: {
        const uint8_t *src = reinterpret_cast<const uint8_t *>(data);
        for (qint64 i = 0; i < frameCount; ++i) {
            double sum = 0.0;
            for (int c = 0; c < channels; ++c) {
                sum += (static_cast<double>(src[i * channels + c]) - 128.0) / 128.0;
            }
            packet[static_cast<size_t>(i)] = std::clamp(sum * invCh, -1.0, 1.0);
        }
        break;
    }
    default:
        return mDevice->write(data, maxSize);
    }

    recorder->pushRawData(packet);
    return frameCount * bytesPerFrame;
}
