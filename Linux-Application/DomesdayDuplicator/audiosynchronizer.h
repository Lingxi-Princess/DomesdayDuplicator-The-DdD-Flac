/************************************************************************
    audiosynchronizer.h

    Synchronised audio capture support for Domesday Duplicator Plus.
    This file is part of Domesday Duplicator and is licensed under GPLv3.
************************************************************************/
#pragma once

#include <QObject>
#include <QProcess>
#include <QString>
#include <QStringList>
#include <QList>
#include <QPair>
#include <QTimer>
#include <chrono>
#include "configuration.h"

// Owns one external FFmpeg or fmedia recording process and converts the
// audio settings into a command line suitable for Windows audio capture.
class AudioSynchronizer : public QObject
{
    Q_OBJECT
public:
    explicit AudioSynchronizer(QObject *parent = nullptr);
    ~AudioSynchronizer() override;

    // Paths and command construction (static so they are easy to unit test).
    static QString resolveExecutablePath(Configuration::AudioBackend backend, const QString &configuredPath);
    static QString audioFilePathForCapture(const QString &captureFilePath,
                                           Configuration::AudioContainer audioContainer = Configuration::AudioContainer::Flac);
    static QString bitDepthToFfmpegCodec(int bitDepth);
    static QString bitDepthToFmediaFormat(int bitDepth);
    static QStringList buildFfmpegArguments(const Configuration::AudioSyncSettings &settings,
                                             const QString &outputPath);
    static QStringList buildFmediaArguments(const Configuration::AudioSyncSettings &settings,
                                             const QString &outputPath, const QString &pipeName);
    static QStringList ffmpegDeviceListArguments();
    static QStringList fmediaDeviceListArguments();
    static QStringList parseFfmpegAudioDevices(const QByteArray &output);
    static QList<QPair<QString, QString>> parseFmediaCaptureDevices(const QByteArray &output);
    static int fmediaDeviceDefaultSampleRate(const QByteArray &output, const QString &deviceNumber);
    static QStringList buildFfmpegTranscodeArguments(const Configuration::AudioSyncSettings &settings,
                                                      const QString &inputPath, const QString &outputPath);
    static bool validateSettings(const Configuration::AudioSyncSettings &settings, QString *errorMessage = nullptr);

    // Start and ask the recorder to stop.  stop() does not wait: call
    // waitForFinished() from the normal capture-completion path.
    bool start(const Configuration::AudioSyncSettings &settings, const QString &outputPath,
               QString *errorMessage = nullptr);
    void stop();
    bool waitForFinished(int milliseconds = 2000);
    void kill();

    bool isRunning() const;
    bool wasStarted() const { return wasStarted_; }
    bool wasStopRequested() const { return stopRequested_; }
    bool wasForcedKilled() const { return forcedKilled_; }
    bool endedUnexpectedly() const { return unexpectedExit_; }
    const Configuration::AudioSyncSettings &settings() const { return settings_; }
    const QString &outputPath() const { return outputPath_; }
    const QString &executablePath() const { return executablePath_; }
    const QStringList &arguments() const { return arguments_; }
    QString commandForLogging() const;
    QString recentErrorOutput() const;
    bool usedPostProcessing() const { return postProcessRequired_; }
    bool postProcessSucceeded() const { return postProcessCompleted_; }
    bool postProcessFailed() const { return postProcessFailed_; }
    int captureSampleRate() const { return captureSampleRate_; }
    QStringList postProcessArguments() const { return postProcessArguments_; }
    bool completedSuccessfully() const;
    int exitCode() const { return exitCode_; }
    QProcess::ExitStatus exitStatus() const { return exitStatus_; }
    std::chrono::steady_clock::time_point startedAt() const { return startedAt_; }

signals:
    void started();
    void finished(int exitCode, QProcess::ExitStatus exitStatus, bool requested);
    void failedToStart(const QString &message);

private slots:
    void processReadyReadStandardError();
    void processReadyReadStandardOutput();
    void processErrorOccurred(QProcess::ProcessError error);
    void processFinished(int exitCode, QProcess::ExitStatus exitStatus);
    void stopWatchdogTimeout();

private:
    void sendFmediaCommand(const QString &command);
    void appendLogOutput(const QByteArray &data);
    QByteArray queryFmediaDeviceList(const QString &executable);
    bool runPostProcessing();

    std::unique_ptr<QProcess> process_;
    std::unique_ptr<QTimer> stopWatchdog_;
    Configuration::AudioSyncSettings settings_;
    QString outputPath_;
    QString executablePath_;
    QStringList arguments_;
    QStringList postProcessArguments_;
    QString intermediateOutputPath_;
    QString postProcessExecutablePath_;
    QString pipeName_;
    QString recentErrorOutput_;
    bool wasStarted_ = false;
    bool stopRequested_ = false;
    bool forcedKilled_ = false;
    bool unexpectedExit_ = false;
    bool finishingSignalled_ = false;
    bool postProcessRequired_ = false;
    bool postProcessCompleted_ = false;
    bool postProcessFailed_ = false;
    int captureSampleRate_ = 0;
    int exitCode_ = 0;
    QProcess::ExitStatus exitStatus_ = QProcess::CrashExit;
    std::chrono::steady_clock::time_point startedAt_{};
};
