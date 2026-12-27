#include <QtTest/QtTest>
#include <QFile>
#include <QDir>
#include <QFileInfo>
#include <QTemporaryDir>
#include <QStandardPaths>
#include "audiosynchronizer.h"

class AudioSyncTests : public QObject
{
    Q_OBJECT
private slots:
    void bitDepthCodecs_data();
    void bitDepthCodecs();
    void ffmpegArgumentsRespectFormat();
    void ffmpegArgumentsForSixteenBitStereo();
    void ffmpegFlacArgumentsRespectDepth();
    void ffmpegTranscodeArguments();
    void fmediaArgumentsRespectFormat();
    void audioFilePathIsNextToCapture();
    void deviceListParsers();
    void fmediaDeviceDefaultRateParser();
    void validateRejectsBadSettings();
    void validateNeedsAnExecutableAndDevice();
    void flacCaptureConfigurationRoundTrip();
    void realAudioDeviceProbe();
};

void AudioSyncTests::bitDepthCodecs_data()
{
    QTest::addColumn<int>("bitDepth");
    QTest::addColumn<QString>("ffmpegCodec");
    QTest::addColumn<QString>("fmediaFormat");
    QTest::newRow("16-bit") << 16 << "pcm_s16le" << "int16";
    QTest::newRow("24-bit") << 24 << "pcm_s24le" << "int24";
    QTest::newRow("32-bit") << 32 << "pcm_s32le" << "int32";
}

void AudioSyncTests::bitDepthCodecs()
{
    QFETCH(int, bitDepth);
    QFETCH(QString, ffmpegCodec);
    QFETCH(QString, fmediaFormat);
    QCOMPARE(AudioSynchronizer::bitDepthToFfmpegCodec(bitDepth), ffmpegCodec);
    QCOMPARE(AudioSynchronizer::bitDepthToFmediaFormat(bitDepth), fmediaFormat);
    QVERIFY(AudioSynchronizer::bitDepthToFfmpegCodec(20).isEmpty());
    QVERIFY(AudioSynchronizer::bitDepthToFmediaFormat(20).isEmpty());
}

static int argumentIndex(const QStringList &arguments, const QString &prefix)
{
    for (int i = 0; i < arguments.size(); ++i)
        if (arguments.at(i) == prefix || arguments.at(i).startsWith(prefix + QLatin1Char('=')))
            return i;
    return -1;
}

void AudioSyncTests::ffmpegArgumentsRespectFormat()
{
    Configuration::AudioSyncSettings settings;
    settings.backend = Configuration::AudioBackend::Ffmpeg;
    settings.ffmpegDevice = QStringLiteral("Line In (USB Audio Device)");
    settings.sampleRate = 96000;
    settings.bitDepth = 24;
    settings.channels = 2;
    settings.audioContainer = Configuration::AudioContainer::Wav;

    const QString output = QStringLiteral("C:/captures/Disc 1_audio.wav");
    const QStringList args = AudioSynchronizer::buildFfmpegArguments(settings, output);
    QCOMPARE(args.at(argumentIndex(args, QStringLiteral("-f")) + 1), QStringLiteral("dshow"));
    QCOMPARE(args.at(argumentIndex(args, QStringLiteral("-i")) + 1), QStringLiteral("audio=Line In (USB Audio Device)"));
    QCOMPARE(args.at(argumentIndex(args, QStringLiteral("-ar")) + 1), QStringLiteral("96000"));
    QCOMPARE(args.at(argumentIndex(args, QStringLiteral("-ac")) + 1), QStringLiteral("2"));
    QCOMPARE(args.at(argumentIndex(args, QStringLiteral("-c:a")) + 1), QStringLiteral("pcm_s24le"));
    QVERIFY(args.contains(QStringLiteral("dshow")));
    QVERIFY(args.endsWith(QDir::toNativeSeparators(output)));
    QVERIFY(args.contains(QStringLiteral("-y")));
    QVERIFY(args.contains(QStringLiteral("wav")));
    // FFmpeg 8 treats thread_queue_size as a muxer option; putting it before
    // the dshow input makes capture fail. It must not be present.
    QVERIFY(!args.contains(QStringLiteral("-thread_queue_size")));
}

void AudioSyncTests::ffmpegArgumentsForSixteenBitStereo()
{
    Configuration::AudioSyncSettings settings;
    settings.ffmpegDevice = QStringLiteral("Stereo Mix");
    settings.sampleRate = 44100;
    settings.bitDepth = 16;
    settings.channels = 2;
    settings.audioContainer = Configuration::AudioContainer::Wav;
    const QStringList args = AudioSynchronizer::buildFfmpegArguments(settings, QStringLiteral("C:/x_audio.wav"));
    QCOMPARE(args.at(argumentIndex(args, QStringLiteral("-ar")) + 1), QStringLiteral("44100"));
    QCOMPARE(args.at(argumentIndex(args, QStringLiteral("-c:a")) + 1), QStringLiteral("pcm_s16le"));
}

void AudioSyncTests::ffmpegFlacArgumentsRespectDepth()
{
    Configuration::AudioSyncSettings settings;
    settings.backend = Configuration::AudioBackend::Ffmpeg;
    settings.audioContainer = Configuration::AudioContainer::Flac;
    settings.ffmpegDevice = QStringLiteral("Stereo Mix");
    settings.sampleRate = 96000;
    settings.bitDepth = 24;
    settings.channels = 2;
    const QStringList args = AudioSynchronizer::buildFfmpegArguments(settings, QStringLiteral("C:/x_audio.flac"));
    QCOMPARE(args.at(argumentIndex(args, QStringLiteral("-c:a")) + 1), QStringLiteral("flac"));
    QCOMPARE(args.at(argumentIndex(args, QStringLiteral("-sample_fmt")) + 1), QStringLiteral("s32"));
    QCOMPARE(args.at(argumentIndex(args, QStringLiteral("-bits_per_raw_sample")) + 1), QStringLiteral("24"));
    QCOMPARE(args.at(args.lastIndexOf(QStringLiteral("-f")) + 1), QStringLiteral("flac"));
    QVERIFY(!args.contains(QStringLiteral("pcm_s24le")));

    settings.bitDepth = 16;
    const QStringList args16 = AudioSynchronizer::buildFfmpegArguments(settings, QStringLiteral("C:/x_audio.flac"));
    QCOMPARE(args16.at(argumentIndex(args16, QStringLiteral("-sample_fmt")) + 1), QStringLiteral("s16"));
    QVERIFY(!args16.contains(QStringLiteral("-bits_per_raw_sample")));
}

void AudioSyncTests::ffmpegTranscodeArguments()
{
    Configuration::AudioSyncSettings settings;
    settings.audioContainer = Configuration::AudioContainer::Flac;
    settings.sampleRate = 96000;
    settings.bitDepth = 24;
    settings.channels = 2;
    const QStringList args = AudioSynchronizer::buildFfmpegTranscodeArguments(
        settings, QStringLiteral("C:/captures/x.fmedia-native.flac"), QStringLiteral("C:/captures/x_audio.flac"));
    QCOMPARE(args.at(argumentIndex(args, QStringLiteral("-ar")) + 1), QStringLiteral("96000"));
    QCOMPARE(args.at(argumentIndex(args, QStringLiteral("-ac")) + 1), QStringLiteral("2"));
    QCOMPARE(args.at(argumentIndex(args, QStringLiteral("-i")) + 1), QDir::toNativeSeparators(QStringLiteral("C:/captures/x.fmedia-native.flac")));
    QCOMPARE(args.at(argumentIndex(args, QStringLiteral("-c:a")) + 1), QStringLiteral("flac"));
    QCOMPARE(args.at(args.lastIndexOf(QStringLiteral("-f")) + 1), QStringLiteral("flac"));
    QVERIFY(args.contains(QStringLiteral("-bits_per_raw_sample")));
    QVERIFY(!args.contains(QStringLiteral("-thread_queue_size")));
    QVERIFY(!args.contains(QStringLiteral("dshow")));
    QVERIFY(args.endsWith(QDir::toNativeSeparators(QStringLiteral("C:/captures/x_audio.flac"))));
}

void AudioSyncTests::fmediaArgumentsRespectFormat()
{
    Configuration::AudioSyncSettings settings;
    settings.backend = Configuration::AudioBackend::Fmedia;
    settings.sampleRate = 96000;
    settings.bitDepth = 24;
    settings.channels = 2;
    settings.fmediaDevice = QStringLiteral("2");
    const QStringList args = AudioSynchronizer::buildFmediaArguments(settings, QStringLiteral("C:/captures/rec.audio.wav"), QStringLiteral("DdD-pipe"));
    QVERIFY(args.contains(QStringLiteral("--notui")));
    QVERIFY(args.contains(QStringLiteral("--record")));
    QVERIFY(args.contains(QStringLiteral("--overwrite")));
    QVERIFY(args.contains(QStringLiteral("--out=") + QDir::toNativeSeparators(QStringLiteral("C:/captures/rec.audio.wav"))));
    QVERIFY(args.contains(QStringLiteral("--format=int24")));
    QVERIFY(args.contains(QStringLiteral("--rate=96000")));
    QVERIFY(args.contains(QStringLiteral("--channels=2")));
    QVERIFY(args.contains(QStringLiteral("--globcmd=listen")));
    QVERIFY(args.contains(QStringLiteral("--globcmd.pipe-name=DdD-pipe")));
    QVERIFY(args.contains(QStringLiteral("--dev-capture=2")));
    QVERIFY(args.contains(QStringLiteral("--flac-compression=5")));

    settings.fmediaDevice.clear();
    const QStringList defaultArgs = AudioSynchronizer::buildFmediaArguments(settings, QStringLiteral("C:/rec.audio.wav"), QStringLiteral("p"));
    QVERIFY(!defaultArgs.join(' ').contains(QStringLiteral("--dev-capture=")));
}

void AudioSyncTests::audioFilePathIsNextToCapture()
{
    QCOMPARE(AudioSynchronizer::audioFilePathForCapture(QStringLiteral("C:/captures/Disc_side1.lds"),
                                                        Configuration::AudioContainer::Flac),
             QStringLiteral("C:/captures/Disc_side1_audio.flac"));
    QCOMPARE(AudioSynchronizer::audioFilePathForCapture(QStringLiteral("C:/captures/My.Disc_2025.raw"),
                                                        Configuration::AudioContainer::Wav),
             QStringLiteral("C:/captures/My.Disc_2025_audio.wav"));
    QVERIFY(AudioSynchronizer::audioFilePathForCapture(QStringLiteral("C:/captures/x.lds")).endsWith(QStringLiteral("_audio.flac")));
}

void AudioSyncTests::deviceListParsers()
{
    const QByteArray ffmpegOutput(
        "[dshow @ 0001] \"DirectShow video devices (some may be both video and audio devices)\"\n"
        "[dshow @ 0001]  \"Integrated Camera\"\n"
        "[dshow @ 0001] \"DirectShow audio devices\"\n"
        "[dshow @ 0001]  \"Microphone (Realtek(R) Audio)\"\n"
        "[dshow @ 0001]     Alternative name \"@device_cm_{telephone}\"\n"
        "[dshow @ 0001]  \"Stereo Mix (Realtek(R) Audio)\"\n");
    const QStringList ffmpegDevices = AudioSynchronizer::parseFfmpegAudioDevices(ffmpegOutput);
    QCOMPARE(ffmpegDevices, QStringList() << QStringLiteral("Microphone (Realtek(R) Audio)")
                                           << QStringLiteral("Stereo Mix (Realtek(R) Audio)"));

    const QByteArray fmediaOutput(
        "fmedia v1.23 (win-x64)\n"
        "Playback/Loopback:\n"
        "device #1: Digital Audio (S/PDIF) - Default\n"
        "Capture:\n"
        "device #1: Microphone (USB Audio Device)\n"
        "device #2: Line In (USB Audio Device)\n");
    const auto fmediaDevices = AudioSynchronizer::parseFmediaCaptureDevices(fmediaOutput);
    QCOMPARE(fmediaDevices.size(), 2);
    QCOMPARE(fmediaDevices.at(0).first, QStringLiteral("1"));
    QCOMPARE(fmediaDevices.at(0).second, QStringLiteral("Microphone (USB Audio Device)"));
    QCOMPARE(fmediaDevices.at(1).first, QStringLiteral("2"));
    QCOMPARE(fmediaDevices.at(1).second, QStringLiteral("Line In (USB Audio Device)"));

    QVERIFY(AudioSynchronizer::parseFfmpegAudioDevices("no devices").isEmpty());
    QVERIFY(AudioSynchronizer::parseFmediaCaptureDevices("Capture:\n").isEmpty());

    // FFmpeg 8 (bundled 2026 build) emits one typed line per device instead
    // of the old "DirectShow audio devices" section.
    const QByteArray ffmpegTypedOutput(
        "[in#0 @ 000001cc68952500] \"Dazzle DVC100 Video Device\" (video)\n"
        "[in#0 @ 000001cc68952500]   Alternative name \"@device_pnp_video\"\n"
        "[in#0 @ 000001cc68952500] \"Microphone (USB Audio Device)\" (audio)\n"
        "[in#0 @ 000001cc68952500]   Alternative name \"@device_cm_mic\"\n"
        "[in#0 @ 000001cc68952500] \"Line In (High Definition Audio Device)\" (audio)\n"
        "[in#0 @ 000001cc68952500] \"Line (Dazzle DVC100 Audio Device)\" (audio)\n");
    const QStringList typedDevices = AudioSynchronizer::parseFfmpegAudioDevices(ffmpegTypedOutput);
    QCOMPARE(typedDevices, QStringList() << QStringLiteral("Microphone (USB Audio Device)")
                                          << QStringLiteral("Line In (High Definition Audio Device)")
                                          << QStringLiteral("Line (Dazzle DVC100 Audio Device)"));
}

void AudioSyncTests::fmediaDeviceDefaultRateParser()
{
    const QByteArray listing(
        "fmedia v1.23 (win-x64)\n"
        "Playback/Loopback:\n"
        "device #1: Speaker (USB Audio Device) - Default\n"
        " Default Format: 2 channel, 48000 Hz\n"
        "Capture:\n"
        "device #1: Line In (High Definition Audio Device)\n"
        " Default Format: 2 channel, 192000 Hz\n"
        "device #2: Microphone (USB Audio Device) - Default\n"
        " Default Format: 1 channel, 48000 Hz\n"
        "device #3: Line (Dazzle DVC100 Audio Device)\n"
        " Default Format: 2 channel, 48000 Hz\n");
    QCOMPARE(AudioSynchronizer::fmediaDeviceDefaultSampleRate(listing, QStringLiteral("1")), 192000);
    QCOMPARE(AudioSynchronizer::fmediaDeviceDefaultSampleRate(listing, QStringLiteral("2")), 48000);
    QCOMPARE(AudioSynchronizer::fmediaDeviceDefaultSampleRate(listing, QStringLiteral("3")), 48000);
    QCOMPARE(AudioSynchronizer::fmediaDeviceDefaultSampleRate(listing, QString()), 48000);
    QCOMPARE(AudioSynchronizer::fmediaDeviceDefaultSampleRate(listing, QStringLiteral("99")), -1);
    QCOMPARE(AudioSynchronizer::fmediaDeviceDefaultSampleRate(QByteArray(), QStringLiteral("1")), -1);
}

void AudioSyncTests::validateRejectsBadSettings()
{
    QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());
    QFile fakeExe(tempDir.filePath(QStringLiteral("ffmpeg.exe")));
    QVERIFY(fakeExe.open(QIODevice::WriteOnly));
    fakeExe.close();

    Configuration::AudioSyncSettings settings;
    settings.ffmpegPath = fakeExe.fileName();
    settings.ffmpegDevice = QStringLiteral("Stereo Mix");
    settings.sampleRate = 48000;
    settings.bitDepth = 24;
    settings.channels = 2;
    QString error;
    QVERIFY2(AudioSynchronizer::validateSettings(settings, &error), qPrintable(error));

    settings.sampleRate = 7999;
    QVERIFY(!AudioSynchronizer::validateSettings(settings, &error));
    settings.sampleRate = 48000;
    settings.bitDepth = 20;
    QVERIFY(!AudioSynchronizer::validateSettings(settings, &error));
    settings.bitDepth = 16;
    settings.channels = 3;
    QVERIFY(!AudioSynchronizer::validateSettings(settings, &error));
    settings.channels = 1;
    settings.startOffsetSeconds = 3601.0;
    QVERIFY(!AudioSynchronizer::validateSettings(settings, &error));
    settings.startOffsetSeconds = -3600.0;
    QVERIFY(AudioSynchronizer::validateSettings(settings, &error));
}

void AudioSyncTests::validateNeedsAnExecutableAndDevice()
{
    Configuration::AudioSyncSettings settings;
    settings.enabled = true;
    settings.backend = Configuration::AudioBackend::Ffmpeg;
    settings.ffmpegDevice = QStringLiteral("Stereo Mix");
    settings.ffmpegPath = QStringLiteral("Z:/definitely/missing/ffmpeg.exe");
    QString error;
    QVERIFY(!AudioSynchronizer::validateSettings(settings, &error));
    QVERIFY(!error.isEmpty());

    settings.ffmpegPath.clear();
    settings.ffmpegDevice.clear();
    QVERIFY(!AudioSynchronizer::validateSettings(settings, &error));
    QVERIFY(!error.isEmpty());

    settings.backend = Configuration::AudioBackend::Fmedia;
    settings.fmediaPath = QStringLiteral("Z:/definitely/missing/fmedia.exe");
    settings.fmediaDevice = QStringLiteral("-1");
    QVERIFY(!AudioSynchronizer::validateSettings(settings, &error));
}

// Verifies that the new FLAC capture settings (capture format, compression
// level, .flac/.ldf suffix choice and sample rate) survive a write/read cycle.
void AudioSyncTests::flacCaptureConfigurationRoundTrip()
{
    const bool oldTestMode = QStandardPaths::isTestModeEnabled();
    QStandardPaths::setTestModeEnabled(true);
    const QString configPath = Configuration::getConfigurationFilePath();
    QFile::remove(configPath);

    {
        Configuration config;
        config.setCaptureFormat(Configuration::CaptureFormat::flacDirect16bit);
        config.setFlacCompressionLevel(7);
        config.setFlacOutputFormat(1);
        config.setSampleRate(20000);
        config.writeConfiguration();
    }
    {
        Configuration config;
        QCOMPARE(config.getCaptureFormat(), Configuration::CaptureFormat::flacDirect16bit);
        QCOMPARE(config.getFlacCompressionLevel(), 7);
        QCOMPARE(config.getFlacOutputFormat(), 1);
        QCOMPARE(config.getSampleRate(), 20000);
    }

    // Every capture format must survive the int conversion round trip.
    for (Configuration::CaptureFormat format : {
             Configuration::CaptureFormat::tenBitPacked,
             Configuration::CaptureFormat::sixteenBitSigned,
             Configuration::CaptureFormat::tenBitCdPacked,
             Configuration::CaptureFormat::flacDirect,
             Configuration::CaptureFormat::flacDirect16bit,
             Configuration::CaptureFormat::sixteenBitSignedHalf,
             Configuration::CaptureFormat::sixteenBitSignedQuarter }) {
        Configuration config;
        config.setCaptureFormat(format);
        config.writeConfiguration();
        Configuration reread;
        const QString label = QString::number(static_cast<int>(format));
        QVERIFY2(reread.getCaptureFormat() == format, qPrintable(label));
    }

    QFile::remove(configPath);
    QStandardPaths::setTestModeEnabled(oldTestMode);
}

// Opt-in hardware probe. It is skipped in normal CTest runs; set the four
// DSH_AUDIO_TEST_* variables to exercise the real bundled tools and devices.
void AudioSyncTests::realAudioDeviceProbe()
{
    const QString ffmpeg = qEnvironmentVariable("DSH_AUDIO_TEST_FFMPEG");
    const QString fmedia = qEnvironmentVariable("DSH_AUDIO_TEST_FMEDIA");
    const QString fmediaDevice = qEnvironmentVariable("DSH_AUDIO_TEST_FMEDIA_DEVICE");
    const QString ffmpegDevice = qEnvironmentVariable("DSH_AUDIO_TEST_FFMPEG_DEVICE");
    if (ffmpeg.isEmpty() || fmedia.isEmpty() || fmediaDevice.isEmpty() || ffmpegDevice.isEmpty())
        QSKIP("Set DSH_AUDIO_TEST_* to run the real capture probe");

    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString ffprobe = QFileInfo(ffmpeg).dir().filePath(QStringLiteral("ffprobe.exe"));
    auto probeFile = [&](const QString &path) {
        QProcess probe;
        probe.start(ffprobe, QStringList() << "-v" << "error" << "-select_streams" << "a:0"
                                         << "-show_entries" << "stream=codec_name,sample_rate,channels,bits_per_raw_sample"
                                         << "-of" << "default=nw=1" << path);
        if (!probe.waitForFinished(10000)) {
            probe.kill();
            return QString();
        }
        return QString::fromUtf8(probe.readAllStandardOutput());
    };

    QProcess listProcess;
    listProcess.start(ffmpeg, AudioSynchronizer::ffmpegDeviceListArguments());
    QVERIFY(listProcess.waitForFinished(5000));
    const QStringList parsed = AudioSynchronizer::parseFfmpegAudioDevices(
        listProcess.readAllStandardOutput() + listProcess.readAllStandardError());
    QVERIFY2(parsed.contains(ffmpegDevice), qPrintable(QStringLiteral("FFmpeg parser saw: ") + parsed.join(QStringLiteral(" | "))));

    Configuration::AudioSyncSettings settings;
    settings.enabled = true;
    settings.backend = Configuration::AudioBackend::Fmedia;
    settings.audioContainer = Configuration::AudioContainer::Flac;
    settings.ffmpegPath = ffmpeg;
    settings.fmediaPath = fmedia;
    settings.fmediaDevice = fmediaDevice;
    settings.sampleRate = 96000;
    settings.bitDepth = 24;
    settings.channels = 2;
    settings.startOffsetSeconds = 0.0;

    AudioSynchronizer fmediaSync;
    const QString fmediaOut = dir.filePath(QStringLiteral("fmedia_probe.flac"));
    QString error;
    QVERIFY2(fmediaSync.start(settings, fmediaOut, &error), qPrintable(error));
    QTest::qWait(1200);
    fmediaSync.stop();
    QVERIFY2(fmediaSync.waitForFinished(15000), qPrintable(fmediaSync.recentErrorOutput()));
    QVERIFY(fmediaSync.completedSuccessfully());
    QVERIFY(fmediaSync.usedPostProcessing());
    QVERIFY(QFileInfo::exists(fmediaOut));
    const QString fmediaProbe = probeFile(fmediaOut);
    QVERIFY2(fmediaProbe.contains(QStringLiteral("sample_rate=96000")), qPrintable(fmediaProbe));
    QVERIFY2(fmediaProbe.contains(QStringLiteral("channels=2")), qPrintable(fmediaProbe));
    QVERIFY2(fmediaProbe.contains(QStringLiteral("bits_per_raw_sample=24")), qPrintable(fmediaProbe));
    QVERIFY2(fmediaProbe.contains(QStringLiteral("codec_name=flac")), qPrintable(fmediaProbe));

    settings.backend = Configuration::AudioBackend::Ffmpeg;
    settings.ffmpegDevice = ffmpegDevice;
    settings.fmediaDevice.clear();
    AudioSynchronizer ffmpegSync;
    const QString ffmpegOut = dir.filePath(QStringLiteral("ffmpeg_probe.flac"));
    QVERIFY2(ffmpegSync.start(settings, ffmpegOut, &error), qPrintable(error));
    QTest::qWait(1200);
    ffmpegSync.stop();
    QVERIFY2(ffmpegSync.waitForFinished(15000), qPrintable(ffmpegSync.recentErrorOutput()));
    QVERIFY(ffmpegSync.completedSuccessfully());
    QVERIFY(!ffmpegSync.usedPostProcessing());
    QVERIFY(QFileInfo::exists(ffmpegOut));
    const QString ffmpegProbe = probeFile(ffmpegOut);
    QVERIFY2(ffmpegProbe.contains(QStringLiteral("sample_rate=96000")), qPrintable(ffmpegProbe));
    QVERIFY2(ffmpegProbe.contains(QStringLiteral("bits_per_raw_sample=24")), qPrintable(ffmpegProbe));
}

QTEST_MAIN(AudioSyncTests)
#include "audiosync_tests.moc"
