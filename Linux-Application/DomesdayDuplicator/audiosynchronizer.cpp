/************************************************************************
    audiosynchronizer.cpp

    Synchronised audio capture support for Domesday Duplicator Plus.
    This file is part of Domesday Duplicator and is licensed under GPLv3.
************************************************************************/
#include "audiosynchronizer.h"

#include <QCoreApplication>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QSet>
#include <QStandardPaths>
#include <QThread>
#include <cmath>

namespace {

bool isFile(const QString &path)
{
    QFileInfo info(path);
    return info.exists() && info.isFile();
}

QString quoteArgument(const QString &argument)
{
    QString quoted = argument;
    quoted.replace('"', QStringLiteral("\\\""));
    return QStringLiteral("\"%1\"").arg(quoted);
}

unsigned long long audioInstanceCounter = 0;

} // namespace

AudioSynchronizer::AudioSynchronizer(QObject *parent) : QObject(parent)
{
    stopWatchdog_.reset(new QTimer(this));
    stopWatchdog_->setSingleShot(true);
    connect(stopWatchdog_.get(), &QTimer::timeout, this, &AudioSynchronizer::stopWatchdogTimeout);
}

AudioSynchronizer::~AudioSynchronizer()
{
    if (process_ && process_->state() != QProcess::NotRunning) {
        // Do not deliver a late finished() signal into a partially destroyed
        // main window.  Ask the recorder to exit cleanly, then force it if
        // necessary so no capture process is left behind.
        disconnect(process_.get(), nullptr, this, nullptr);
        if (!stopRequested_) {
            stopRequested_ = true;
            if (settings_.backend == Configuration::AudioBackend::Ffmpeg) {
                process_->write("q\n");
                process_->closeWriteChannel();
            } else if (!pipeName_.isEmpty()) {
                sendFmediaCommand(QStringLiteral("stop"));
                QThread::msleep(200);
                sendFmediaCommand(QStringLiteral("quit"));
            }
        }
        if (!process_->waitForFinished(2500)) {
            process_->kill();
            process_->waitForFinished(1000);
        }
    }
}

QString AudioSynchronizer::resolveExecutablePath(Configuration::AudioBackend backend, const QString &configuredPath)
{
    const QString executableName = backend == Configuration::AudioBackend::Ffmpeg ? QStringLiteral("ffmpeg.exe") : QStringLiteral("fmedia.exe");
    const QString configured = configuredPath.trimmed();
    const QString applicationDirectory = QCoreApplication::applicationDirPath();

    if (!configured.isEmpty()) {
        QFileInfo info(configured);
        if (info.isAbsolute()) {
            return isFile(info.absoluteFilePath()) ? QDir::cleanPath(info.absoluteFilePath()) : QString();
        }
        if (configured.contains('/') || configured.contains('\\')) {
            QFileInfo relativeInfo(QDir(applicationDirectory).filePath(configured));
            return isFile(relativeInfo.absoluteFilePath()) ? QDir::cleanPath(relativeInfo.absoluteFilePath()) : QString();
        }
        const QString fromPath = QStandardPaths::findExecutable(configured);
        return fromPath.isEmpty() ? QString() : fromPath;
    }

    QStringList candidates;
    if (backend == Configuration::AudioBackend::Ffmpeg) {
        candidates << QDir(applicationDirectory).filePath(QStringLiteral("ffmpeg/bin/ffmpeg.exe"))
                   << QDir(applicationDirectory).filePath(QStringLiteral("ffmpeg/ffmpeg.exe"))
                   << QDir(applicationDirectory).filePath(QStringLiteral("tools/ffmpeg.exe"))
                   << QDir(applicationDirectory).filePath(QStringLiteral("tools/ffmpeg/bin/ffmpeg.exe"))
                   << QDir(applicationDirectory).filePath(QStringLiteral("../ffmpeg/bin/ffmpeg.exe"))
                   << QDir(applicationDirectory).filePath(QStringLiteral("../ffmpeg-master-latest-win64-gpl-shared/bin/ffmpeg.exe"))
                   << QDir(applicationDirectory).filePath(QStringLiteral("../../ffmpeg-master-latest-win64-gpl-shared/bin/ffmpeg.exe"));
    } else {
        candidates << QDir(applicationDirectory).filePath(QStringLiteral("fmedia/fmedia.exe"))
                   << QDir(applicationDirectory).filePath(QStringLiteral("tools/fmedia/fmedia.exe"))
                   << QDir(applicationDirectory).filePath(QStringLiteral("../fmedia/fmedia.exe"))
                   << QDir(applicationDirectory).filePath(QStringLiteral("../../fmedia/fmedia.exe"));
    }
    for (const QString &candidate : candidates) {
        if (isFile(candidate))
            return QDir::cleanPath(QFileInfo(candidate).absoluteFilePath());
    }
    const QString fromPath = QStandardPaths::findExecutable(executableName);
    return fromPath.isEmpty() ? QString() : fromPath;
}

QString AudioSynchronizer::audioFilePathForCapture(const QString &captureFilePath,
                                                    Configuration::AudioContainer audioContainer)
{
    QFileInfo captureInfo(captureFilePath);
    const QString extension = audioContainer == Configuration::AudioContainer::Wav ? QStringLiteral("wav") : QStringLiteral("flac");
    return captureInfo.dir().filePath(captureInfo.completeBaseName() + QStringLiteral("_audio.") + extension);
}

QString AudioSynchronizer::bitDepthToFfmpegCodec(int bitDepth)
{
    switch (bitDepth) {
    case 16: return QStringLiteral("pcm_s16le");
    case 24: return QStringLiteral("pcm_s24le");
    case 32: return QStringLiteral("pcm_s32le");
    default: return QString();
    }
}

QString AudioSynchronizer::bitDepthToFmediaFormat(int bitDepth)
{
    switch (bitDepth) {
    case 16: return QStringLiteral("int16");
    case 24: return QStringLiteral("int24");
    case 32: return QStringLiteral("int32");
    default: return QString();
    }
}

QStringList AudioSynchronizer::buildFfmpegArguments(const Configuration::AudioSyncSettings &settings, const QString &outputPath)
{
    QStringList arguments;
    arguments << QStringLiteral("-hide_banner")
              << QStringLiteral("-nostats")
              << QStringLiteral("-loglevel") << QStringLiteral("warning")
              << QStringLiteral("-y")
              << QStringLiteral("-f") << QStringLiteral("dshow")
              << QStringLiteral("-i") << (QStringLiteral("audio=") + settings.ffmpegDevice.trimmed())
              << QStringLiteral("-vn")
              << QStringLiteral("-ar") << QString::number(settings.sampleRate)
              << QStringLiteral("-ac") << QString::number(settings.channels);
    if (settings.audioContainer == Configuration::AudioContainer::Wav) {
        arguments << QStringLiteral("-c:a") << bitDepthToFfmpegCodec(settings.bitDepth)
                  << QStringLiteral("-f") << QStringLiteral("wav")
                  << QDir::toNativeSeparators(outputPath);
    } else {
        // FFmpeg's FLAC encoder accepts s16 or s32 sample buffers.  A 24-bit
        // target is stored in an s32 buffer and marked with
        // -bits_per_raw_sample so the resulting FLAC really is 24-bit.
        arguments << QStringLiteral("-c:a") << QStringLiteral("flac")
                  << QStringLiteral("-compression_level") << QStringLiteral("5")
                  << QStringLiteral("-sample_fmt") << (settings.bitDepth == 16 ? QStringLiteral("s16") : QStringLiteral("s32"));
        if (settings.bitDepth == 24)
            arguments << QStringLiteral("-bits_per_raw_sample") << QStringLiteral("24");
        arguments << QStringLiteral("-f") << QStringLiteral("flac")
                  << QDir::toNativeSeparators(outputPath);
    }
    return arguments;
}

// Used only after an fmedia 24-bit capture whose requested rate differs from
// the device's native rate.  fmedia's soxr path cannot produce 24-bit
// resampled output, so fmedia records at its native rate and FFmpeg performs
// the lossless format/rate conversion.  These arguments contain no input
// options (notably no thread_queue_size) so the FFmpeg 8 command line stays valid.
QStringList AudioSynchronizer::buildFfmpegTranscodeArguments(const Configuration::AudioSyncSettings &settings,
                                                              const QString &inputPath, const QString &outputPath)
{
    QStringList arguments;
    arguments << QStringLiteral("-hide_banner")
              << QStringLiteral("-nostats")
              << QStringLiteral("-loglevel") << QStringLiteral("warning")
              << QStringLiteral("-y")
              << QStringLiteral("-i") << QDir::toNativeSeparators(inputPath)
              << QStringLiteral("-vn")
              << QStringLiteral("-ar") << QString::number(settings.sampleRate)
              << QStringLiteral("-ac") << QString::number(settings.channels);
    if (settings.audioContainer == Configuration::AudioContainer::Wav) {
        arguments << QStringLiteral("-c:a") << bitDepthToFfmpegCodec(settings.bitDepth)
                  << QStringLiteral("-f") << QStringLiteral("wav");
    } else {
        arguments << QStringLiteral("-c:a") << QStringLiteral("flac")
                  << QStringLiteral("-compression_level") << QStringLiteral("5")
                  << QStringLiteral("-sample_fmt") << (settings.bitDepth == 16 ? QStringLiteral("s16") : QStringLiteral("s32"));
        if (settings.bitDepth == 24)
            arguments << QStringLiteral("-bits_per_raw_sample") << QStringLiteral("24");
        arguments << QStringLiteral("-f") << QStringLiteral("flac");
    }
    arguments << QDir::toNativeSeparators(outputPath);
    return arguments;
}

QStringList AudioSynchronizer::buildFmediaArguments(const Configuration::AudioSyncSettings &settings,
                                                      const QString &outputPath, const QString &pipeName)
{
    QStringList arguments;
    arguments << QStringLiteral("--notui")
              << QStringLiteral("--record")
              << QStringLiteral("--overwrite")
              << (QStringLiteral("--out=") + QDir::toNativeSeparators(outputPath))
              << (QStringLiteral("--format=") + bitDepthToFmediaFormat(settings.bitDepth))
              << (QStringLiteral("--rate=") + QString::number(settings.sampleRate))
              << (QStringLiteral("--channels=") + QString::number(settings.channels))
              << QStringLiteral("--globcmd=listen")
              << (QStringLiteral("--globcmd.pipe-name=") + pipeName);
    if (settings.audioContainer == Configuration::AudioContainer::Flac)
        arguments << QStringLiteral("--flac-compression=5");
    if (!settings.fmediaDevice.trimmed().isEmpty())
        arguments << (QStringLiteral("--dev-capture=") + settings.fmediaDevice.trimmed());
    return arguments;
}

QStringList AudioSynchronizer::ffmpegDeviceListArguments()
{
    return QStringList() << QStringLiteral("-hide_banner") << QStringLiteral("-list_devices")
                         << QStringLiteral("true") << QStringLiteral("-f") << QStringLiteral("dshow")
                         << QStringLiteral("-i") << QStringLiteral("dummy");
}

QStringList AudioSynchronizer::fmediaDeviceListArguments()
{
    return QStringList() << QStringLiteral("--notui") << QStringLiteral("--list-dev");
}

QStringList AudioSynchronizer::parseFfmpegAudioDevices(const QByteArray &output)
{
    QStringList devices;
    QSet<QString> seen;
    const QString text = QString::fromUtf8(output);
    const QRegularExpression quotedName(QStringLiteral("^\\[[^\\]]+\\]\\s+\"(.+)\"\\s*$"));
    const QRegularExpression typedName(QStringLiteral("^\\[[^\\]]+\\]\\s+\"(.+)\"\\s+\\((audio|video)[^)]*\\)\\s*$"));
    auto appendDevice = [&devices, &seen](const QString &name) {
        const QString trimmed = name.trimmed();
        if (!trimmed.isEmpty() && !seen.contains(trimmed)) {
            seen.insert(trimmed);
            devices.append(trimmed);
        }
    };
    bool inAudioSection = false;
    for (const QString &rawLine : text.split('\n')) {
        const QString line = rawLine.trimmed();
        if (line.contains(QStringLiteral("DirectShow audio devices"), Qt::CaseInsensitive)) {
            inAudioSection = true;
            continue;
        }
        if (line.contains(QStringLiteral("DirectShow video devices"), Qt::CaseInsensitive)) {
            inAudioSection = false;
            continue;
        }
        if (line.startsWith(QStringLiteral("Could not enumerate"))) {
            inAudioSection = false;
            continue;
        }

        // Current FFmpeg (e.g. the bundled 2026 build) lists every DirectShow
        // device on one line with an explicit (audio)/(video) suffix:
        //   [in#0 @ ...] "Microphone (USB Audio Device)" (audio)
        const QRegularExpressionMatch typedMatch = typedName.match(line);
        if (typedMatch.hasMatch()) {
            if (typedMatch.captured(2).compare(QStringLiteral("audio"), Qt::CaseInsensitive) == 0)
                appendDevice(typedMatch.captured(1));
            continue;
        }

        // Older FFmpeg builds group audio devices beneath the "DirectShow
        // audio devices" heading and do not append a type suffix.
        if (inAudioSection) {
            const QRegularExpressionMatch quotedMatch = quotedName.match(line);
            if (quotedMatch.hasMatch()) {
                const QString name = quotedMatch.captured(1);
                if (name != QStringLiteral("Alternative name"))
                    appendDevice(name);
            }
        }
    }
    return devices;
}

QList<QPair<QString, QString>> AudioSynchronizer::parseFmediaCaptureDevices(const QByteArray &output)
{
    QList<QPair<QString, QString>> devices;
    const QString text = QString::fromUtf8(output);
    const QRegularExpression devicePattern(QStringLiteral("^device\\s*#(\\d+)\\s*:\\s*(.+)$"));
    bool inCaptureSection = false;
    for (const QString &rawLine : text.split('\n')) {
        const QString line = rawLine.trimmed();
        if (line.compare(QStringLiteral("Capture:"), Qt::CaseInsensitive) == 0) {
            inCaptureSection = true;
            continue;
        }
        if (inCaptureSection && (line.compare(QStringLiteral("Playback/Loopback:"), Qt::CaseInsensitive) == 0
                                 || line.compare(QStringLiteral("Playback:"), Qt::CaseInsensitive) == 0)) {
            break;
        }
        if (!inCaptureSection)
            continue;
        const QRegularExpressionMatch match = devicePattern.match(line);
        if (match.hasMatch())
            devices.append(qMakePair(match.captured(1), match.captured(2).trimmed()));
    }
    return devices;
}

int AudioSynchronizer::fmediaDeviceDefaultSampleRate(const QByteArray &output, const QString &deviceNumber)
{
    const QString text = QString::fromUtf8(output);
    const QRegularExpression devicePattern(QStringLiteral("^device\\s*#(\\d+)\\s*:\\s*(.+)$"));
    const QRegularExpression formatPattern(QStringLiteral("Default Format:\\s*(\\d+)\\s*channel.*?(\\d+)\\s*Hz"), QRegularExpression::CaseInsensitiveOption);
    const QString wanted = deviceNumber.trimmed();
    bool inCaptureSection = false;
    bool currentIsTarget = false;
    for (const QString &rawLine : text.split('\n')) {
        const QString line = rawLine.trimmed();
        if (line.compare(QStringLiteral("Capture:"), Qt::CaseInsensitive) == 0) {
            inCaptureSection = true;
            currentIsTarget = false;
            continue;
        }
        if (inCaptureSection && (line.compare(QStringLiteral("Playback/Loopback:"), Qt::CaseInsensitive) == 0
                                 || line.compare(QStringLiteral("Playback:"), Qt::CaseInsensitive) == 0)) {
            break;
        }
        if (!inCaptureSection)
            continue;
        const QRegularExpressionMatch deviceMatch = devicePattern.match(line);
        if (deviceMatch.hasMatch()) {
            const bool isDefault = line.endsWith(QStringLiteral(" - Default"), Qt::CaseInsensitive);
            currentIsTarget = wanted.isEmpty() ? isDefault : (deviceMatch.captured(1) == wanted);
            continue;
        }
        if (currentIsTarget) {
            const QRegularExpressionMatch formatMatch = formatPattern.match(line);
            if (formatMatch.hasMatch())
                return formatMatch.captured(2).toInt();
        }
    }
    return -1;
}

QByteArray AudioSynchronizer::queryFmediaDeviceList(const QString &executable)
{
    QProcess process;
    process.start(executable, fmediaDeviceListArguments());
    if (!process.waitForStarted(1500) || !process.waitForFinished(3000)) {
        process.kill();
        process.waitForFinished(500);
        return QByteArray();
    }
    return process.readAllStandardOutput() + process.readAllStandardError();
}

bool AudioSynchronizer::runPostProcessing()
{
    if (!postProcessRequired_ || postProcessCompleted_)
        return true;
    if (postProcessExecutablePath_.isEmpty()) {
        postProcessFailed_ = true;
        recentErrorOutput_ += tr("FFmpeg executable was not found for fmedia post-processing.");
        return false;
    }
    QProcess transcode;
    transcode.start(postProcessExecutablePath_, postProcessArguments_);
    if (!transcode.waitForStarted(3000) || !transcode.waitForFinished(60000)) {
        transcode.kill();
        transcode.waitForFinished(1000);
        postProcessFailed_ = true;
        recentErrorOutput_ += tr("FFmpeg post-processing did not finish.") + QStringLiteral(" ") + transcode.errorString();
        return false;
    }
    if (transcode.exitStatus() != QProcess::NormalExit || transcode.exitCode() != 0) {
        postProcessFailed_ = true;
        recentErrorOutput_ += QString::fromUtf8(transcode.readAllStandardError()).right(4000);
        return false;
    }
    postProcessCompleted_ = true;
    if (!intermediateOutputPath_.isEmpty())
        QFile::remove(intermediateOutputPath_);
    qDebug() << "AudioSynchronizer::runPostProcessing(): fmedia native-rate recording transcoded to" << outputPath_ << postProcessArguments_;
    return true;
}

bool AudioSynchronizer::validateSettings(const Configuration::AudioSyncSettings &settings, QString *errorMessage)
{
    auto fail = [errorMessage](const QString &message) {
        if (errorMessage) *errorMessage = message;
        return false;
    };

    if (settings.sampleRate < 8000 || settings.sampleRate > 384000)
        return fail(tr("Sample rate must be between 8000 and 384000 Hz."));
    if (bitDepthToFfmpegCodec(settings.bitDepth).isEmpty())
        return fail(tr("Unsupported audio bit depth."));
    if (settings.audioContainer == Configuration::AudioContainer::Flac && settings.bitDepth == 32)
        return fail(tr("32-bit FLAC is not supported by the FFmpeg FLAC encoder. Choose 24-bit FLAC, or choose WAV PCM for 32-bit audio."));
    if (settings.channels != 1 && settings.channels != 2)
        return fail(tr("Only mono and stereo audio capture are supported."));
    if (!std::isfinite(settings.startOffsetSeconds) || settings.startOffsetSeconds < -3600.0 || settings.startOffsetSeconds > 3600.0)
        return fail(tr("Audio start offset must be between -3600 and +3600 seconds."));

    if (settings.backend == Configuration::AudioBackend::Ffmpeg) {
        if (settings.ffmpegDevice.trimmed().isEmpty())
            return fail(tr("Choose a DirectShow audio input device for FFmpeg."));
        if (resolveExecutablePath(settings.backend, settings.ffmpegPath).isEmpty())
            return fail(tr("FFmpeg executable was not found. Set its path in Audio synchronization."));
    } else {
        if (resolveExecutablePath(settings.backend, settings.fmediaPath).isEmpty())
            return fail(tr("fmedia executable was not found. Set its path in Audio synchronization."));
        if (!settings.fmediaDevice.trimmed().isEmpty()) {
            bool ok = false;
            const int deviceNumber = settings.fmediaDevice.trimmed().toInt(&ok);
            if (!ok || deviceNumber < 0)
                return fail(tr("fmedia capture device must be a non-negative device number, or empty for the default device."));
        }
    }
    return true;
}

bool AudioSynchronizer::start(const Configuration::AudioSyncSettings &settings, const QString &outputPath, QString *errorMessage)
{
    if (process_ && process_->state() != QProcess::NotRunning) {
        if (errorMessage) *errorMessage = tr("An audio recorder is already running.");
        return false;
    }
    if (!validateSettings(settings, errorMessage))
        return false;
    if (outputPath.trimmed().isEmpty()) {
        if (errorMessage) *errorMessage = tr("Audio output path is empty.");
        return false;
    }

    const QString resolvedExecutable = resolveExecutablePath(settings.backend, settings.backend == Configuration::AudioBackend::Ffmpeg ? settings.ffmpegPath : settings.fmediaPath);
    settings_ = settings;
    outputPath_ = QDir::cleanPath(outputPath);
    executablePath_ = resolvedExecutable;
    pipeName_ = QStringLiteral("DdD-AudioSync-%1-%2").arg(QCoreApplication::applicationPid()).arg(++audioInstanceCounter);
    captureSampleRate_ = settings.sampleRate;
    postProcessRequired_ = false;
    postProcessCompleted_ = false;
    postProcessFailed_ = false;
    postProcessArguments_.clear();
    intermediateOutputPath_.clear();
    postProcessExecutablePath_.clear();

    if (settings.backend == Configuration::AudioBackend::Ffmpeg) {
        arguments_ = buildFfmpegArguments(settings, outputPath_);
    } else {
        Configuration::AudioSyncSettings captureSettings = settings;
        if (settings.bitDepth == 24) {
            // fmedia's soxr conversion path rejects output to 24-bit PCM.  When
            // 24-bit is requested at a rate different from the capture
            // device's native rate, record at the native rate first and then
            // let FFmpeg perform the lossless rate conversion.
            const QByteArray deviceList = queryFmediaDeviceList(executablePath_);
            const int nativeRate = fmediaDeviceDefaultSampleRate(deviceList, settings.fmediaDevice);
            if (nativeRate > 0 && nativeRate != settings.sampleRate) {
                QString ffmpegPath = resolveExecutablePath(Configuration::AudioBackend::Ffmpeg, settings.ffmpegPath);
                if (ffmpegPath.isEmpty())
                    ffmpegPath = resolveExecutablePath(Configuration::AudioBackend::Ffmpeg, QString());
                if (!ffmpegPath.isEmpty()) {
                    captureSettings.sampleRate = nativeRate;
                    captureSampleRate_ = nativeRate;
                    const QFileInfo outputInfo(outputPath_);
                    intermediateOutputPath_ = outputInfo.dir().filePath(outputInfo.completeBaseName() + QStringLiteral(".fmedia-native.") + outputInfo.suffix());
                    postProcessExecutablePath_ = ffmpegPath;
                    postProcessArguments_ = buildFfmpegTranscodeArguments(settings, intermediateOutputPath_, outputPath_);
                    postProcessRequired_ = true;
                    qDebug() << "AudioSynchronizer::start(): fmedia 24-bit capture at native" << nativeRate
                             << "Hz will be transcoded to" << settings.sampleRate << "Hz with" << ffmpegPath;
                }
            }
        }
        arguments_ = buildFmediaArguments(captureSettings, postProcessRequired_ ? intermediateOutputPath_ : outputPath_, pipeName_);
    }

    wasStarted_ = false;
    stopRequested_ = false;
    forcedKilled_ = false;
    unexpectedExit_ = false;
    finishingSignalled_ = false;
    exitCode_ = 0;
    exitStatus_ = QProcess::CrashExit;
    recentErrorOutput_.clear();
    stopWatchdog_->stop();

    process_.reset(new QProcess(this));
    process_->setProgram(executablePath_);
    process_->setArguments(arguments_);
    process_->setProcessChannelMode(QProcess::SeparateChannels);
    connect(process_.get(), &QProcess::readyReadStandardError, this, &AudioSynchronizer::processReadyReadStandardError);
    connect(process_.get(), &QProcess::readyReadStandardOutput, this, &AudioSynchronizer::processReadyReadStandardOutput);
    connect(process_.get(), &QProcess::errorOccurred, this, &AudioSynchronizer::processErrorOccurred);
    connect(process_.get(), QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, &AudioSynchronizer::processFinished);
    process_->start();
    if (!process_->waitForStarted(3000)) {
        const QString message = tr("Could not start %1: %2").arg(QFileInfo(executablePath_).fileName(), process_->errorString());
        recentErrorOutput_ = message;
        process_.reset();
        if (errorMessage) *errorMessage = message;
        emit failedToStart(message);
        return false;
    }
    startedAt_ = std::chrono::steady_clock::now();
    wasStarted_ = true;
    qDebug() << "AudioSynchronizer::start(): Started" << executablePath_ << arguments_;
    emit started();
    return true;
}

void AudioSynchronizer::stop()
{
    if (!process_ || process_->state() == QProcess::NotRunning || stopRequested_)
        return;
    stopRequested_ = true;

    if (settings_.backend == Configuration::AudioBackend::Ffmpeg) {
        // FFmpeg's interactive quit key lets it flush and finalise the WAV header.
        if (process_->state() == QProcess::Running) {
            process_->write("q\n");
            process_->waitForBytesWritten(200);
        }
        process_->closeWriteChannel();
    } else {
        // fmedia uses a local named pipe for its global commands.  'stop'
        // finalises the recording and 'quit' releases the process.
        sendFmediaCommand(QStringLiteral("stop"));
        QThread::msleep(200);
        sendFmediaCommand(QStringLiteral("quit"));
    }
    stopWatchdog_->start(5000);
    qDebug() << "AudioSynchronizer::stop(): Requested graceful stop of" << executablePath_;
}

bool AudioSynchronizer::waitForFinished(int milliseconds)
{
    if (!process_)
        return true;
    if (process_->state() != QProcess::NotRunning) {
        if (!process_->waitForFinished(milliseconds)) {
            stopWatchdog_->stop();
            forcedKilled_ = true;
            qWarning() << "AudioSynchronizer::waitForFinished(): Audio recorder did not exit in time; forcing termination";
            process_->kill();
            process_->waitForFinished(1000);
            return false;
        }
        stopWatchdog_->stop();
    }
    if (exitStatus_ == QProcess::NormalExit && exitCode_ == 0) {
        if (postProcessRequired_ && !postProcessCompleted_ && !postProcessFailed_)
            runPostProcessing();
        return !postProcessFailed_ && (!postProcessRequired_ || postProcessCompleted_);
    }
    return false;
}

void AudioSynchronizer::kill()
{
    stopWatchdog_->stop();
    stopRequested_ = true;
    forcedKilled_ = true;
    if (process_ && process_->state() != QProcess::NotRunning) {
        process_->kill();
        process_->waitForFinished(1000);
    }
}

bool AudioSynchronizer::isRunning() const
{
    return process_ && process_->state() != QProcess::NotRunning;
}

bool AudioSynchronizer::completedSuccessfully() const
{
    if (!wasStarted_ || forcedKilled_ || postProcessFailed_)
        return false;
    if (exitStatus_ != QProcess::NormalExit || exitCode_ != 0)
        return false;
    return !postProcessRequired_ || postProcessCompleted_;
}

QString AudioSynchronizer::commandForLogging() const
{
    QString command = quoteArgument(QDir::toNativeSeparators(executablePath_));
    for (const QString &argument : arguments_)
        command += QStringLiteral(" ") + quoteArgument(argument);
    return command;
}

QString AudioSynchronizer::recentErrorOutput() const
{
    return recentErrorOutput_.trimmed();
}

void AudioSynchronizer::appendLogOutput(const QByteArray &data)
{
    const QString text = QString::fromUtf8(data);
    if (!text.trimmed().isEmpty())
        qDebug().noquote() << "AudioSynchronizer output:" << text.trimmed();
    recentErrorOutput_ += text;
    if (recentErrorOutput_.size() > 16000)
        recentErrorOutput_ = recentErrorOutput_.right(16000);
}

void AudioSynchronizer::processReadyReadStandardError()
{
    if (process_)
        appendLogOutput(process_->readAllStandardError());
}

void AudioSynchronizer::processReadyReadStandardOutput()
{
    if (process_)
        appendLogOutput(process_->readAllStandardOutput());
}

void AudioSynchronizer::processErrorOccurred(QProcess::ProcessError error)
{
    if (error == QProcess::FailedToStart) {
        qWarning() << "AudioSynchronizer: failed to start:" << (process_ ? process_->errorString() : QString());
    }
}

void AudioSynchronizer::processFinished(int exitCode, QProcess::ExitStatus exitStatus)
{
    if (finishingSignalled_)
        return;
    finishingSignalled_ = true;
    stopWatchdog_->stop();
    exitCode_ = exitCode;
    exitStatus_ = exitStatus;
    unexpectedExit_ = !stopRequested_;
    if (exitStatus == QProcess::NormalExit && exitCode == 0 && postProcessRequired_ && !postProcessCompleted_)
        runPostProcessing();
    qDebug() << "AudioSynchronizer::processFinished(): exitCode" << exitCode << "exitStatus" << exitStatus
             << "requested" << stopRequested_;
    emit finished(exitCode, exitStatus, stopRequested_);
}

void AudioSynchronizer::stopWatchdogTimeout()
{
    if (!isRunning())
        return;
    qWarning() << "AudioSynchronizer: recorder failed to stop gracefully; forcing termination";
    forcedKilled_ = true;
    process_->kill();
}

void AudioSynchronizer::sendFmediaCommand(const QString &command)
{
    QProcess commandProcess;
    commandProcess.start(executablePath_, QStringList() << QStringLiteral("--notui")
                                                         << (QStringLiteral("--globcmd=") + command)
                                                         << (QStringLiteral("--globcmd.pipe-name=") + pipeName_));
    if (!commandProcess.waitForStarted(1500)) {
        qWarning() << "AudioSynchronizer: could not launch fmedia global command:" << command << commandProcess.errorString();
        return;
    }
    if (!commandProcess.waitForFinished(1500)) {
        qWarning() << "AudioSynchronizer: fmedia global command timed out:" << command;
        commandProcess.kill();
        commandProcess.waitForFinished(500);
        return;
    }
    if (commandProcess.exitCode() != 0)
        qWarning() << "AudioSynchronizer: fmedia global command failed:" << command << commandProcess.exitCode()
                   << QString::fromUtf8(commandProcess.readAllStandardError());
}
