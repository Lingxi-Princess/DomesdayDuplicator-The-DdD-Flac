/************************************************************************

    configuration.cpp

    Capture application for the Domesday Duplicator
    DomesdayDuplicator - LaserDisc RF sampler
    Copyright (C) 2018-2019 Simon Inns

    This file is part of Domesday Duplicator.

    Domesday Duplicator is free software: you can redistribute it and/or
    modify it under the terms of the GNU General Public License as
    published by the Free Software Foundation, either version 3 of the
    License, or (at your option) any later version.

    This program is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with this program.  If not, see <http://www.gnu.org/licenses/>.

    Email: simon.inns@gmail.com

************************************************************************/

#include "configuration.h"
#include <QLocale>

// This define should be incremented if the settings file format changes
#define SETTINGSVERSION 4

QString Configuration::getConfigurationFilePath()
{
    const QString configurationPath = QStandardPaths::writableLocation(QStandardPaths::ConfigLocation);
    return configurationPath + "/DomesdayDuplicator.ini";
}

QString Configuration::defaultLanguage()
{
    return QLocale::system().language() == QLocale::Chinese ? "zh_CN" : "en";
}

QString Configuration::getConfiguredLanguage()
{
    QSettings configuration(getConfigurationFilePath(), QSettings::IniFormat);
    const QString language = configuration.value("ui/language").toString();
    if (language == "en" || language == "zh_CN")
        return language;
    return defaultLanguage();
}

Configuration::Configuration(QObject *parent) : QObject(parent)
{
    // Open the application's configuration file
    configuration.reset(new QSettings(getConfigurationFilePath(), QSettings::IniFormat));

    // Read the configuration
    readConfiguration();

    // Are the configuration settings valid?
    if (settings.version != SETTINGSVERSION) {
        qDebug() << "Configuration::Configuration(): Configuration invalid or wrong version (" <<
                    settings.version << "!= " << SETTINGSVERSION <<").  Setting to default values";

        // Set default configuration
        setDefault();
        writeConfiguration();
    }
}

void Configuration::writeConfiguration()
{
    // Write the valid configuration flag
    configuration->setValue("version", settings.version);

    // Capture
    configuration->beginGroup("capture");
    configuration->setValue("captureDirectory", settings.capture.captureDirectory);
    configuration->setValue("captureFormat", convertCaptureFormatToInt(settings.capture.captureFormat));
    configuration->setValue("flacCompressionLevel", settings.capture.flacCompressionLevel);
    configuration->setValue("flacOutputFormat", settings.capture.flacOutputFormat);
    configuration->setValue("sampleRate", settings.capture.sampleRate);
    configuration->endGroup();

    // UI
    configuration->beginGroup("ui");
    configuration->setValue("perSideNotesEnabled", settings.ui.perSideNotesEnabled);
    configuration->setValue("perSideMintEnabled", settings.ui.perSideMintEnabled);
    configuration->setValue("amplitudeEnabled", settings.ui.amplitudeLabelEnabled);
    configuration->setValue("graphType", settings.ui.amplitudeChartEnabled ? 1 : 0);
    configuration->setValue("language", settings.ui.language);
    configuration->endGroup();

    // Synchronised audio capture
    configuration->beginGroup("audioSync");
    configuration->setValue("enabled", settings.audioSync.values.enabled);
    configuration->setValue("backend", settings.audioSync.values.backend == AudioBackend::Fmedia ? 1 : 0);
    configuration->setValue("audioFormat", settings.audioSync.values.audioContainer == AudioContainer::Wav ? 1 : 0);
    configuration->setValue("ffmpegPath", settings.audioSync.values.ffmpegPath);
    configuration->setValue("ffmpegDevice", settings.audioSync.values.ffmpegDevice);
    configuration->setValue("fmediaPath", settings.audioSync.values.fmediaPath);
    configuration->setValue("fmediaDevice", settings.audioSync.values.fmediaDevice);
    configuration->setValue("sampleRate", settings.audioSync.values.sampleRate);
    configuration->setValue("bitDepth", settings.audioSync.values.bitDepth);
    configuration->setValue("channels", settings.audioSync.values.channels);
    configuration->setValue("startOffsetSeconds", settings.audioSync.values.startOffsetSeconds);
    configuration->endGroup();

    // USB
    configuration->beginGroup("usb");
    configuration->setValue("vid", settings.usb.vid);
    configuration->setValue("pid", settings.usb.pid);
    configuration->setValue("preferredDevice", settings.usb.preferredDevice);
    configuration->setValue("diskBufferQueueSize", (quint64)settings.usb.diskBufferQueueSize);
    configuration->setValue("useSmallUsbTransferQueue", settings.usb.useSmallUsbTransferQueue);
    configuration->setValue("useSmallUsbTransfers", settings.usb.useSmallUsbTransfers);
    configuration->setValue("useWinUsb", settings.usb.useWinUsb);
    configuration->setValue("useAsyncFileIo", settings.usb.useAsyncFileIo);
    configuration->endGroup();

    // PIC
    configuration->beginGroup("pic");
    configuration->setValue("serialDevice", settings.pic.serialDevice);
    configuration->setValue("serialSpeed", convertSerialSpeedsToInt(settings.pic.serialSpeed));
    configuration->setValue("keyLock", settings.pic.keyLock);
    configuration->endGroup();

    // Windows
    configuration->beginGroup("windows");
    configuration->setValue("mainWindowGeometry", settings.windows.mainWindowGeometry);
    configuration->setValue("playerRemoteDialogGeometry", settings.windows.playerRemoteDialogGeometry);
    configuration->setValue("advancedNamingDialogGeometry", settings.windows.advancedNamingDialogGeometry);
    configuration->setValue("automaticCaptureDialogGeometry", settings.windows.automaticCaptureDialogGeometry);
    configuration->setValue("configurationDialogGeometry", settings.windows.configurationDialogGeometry);
    configuration->endGroup();

    // Sync the settings with disk
    configuration->sync();
}

void Configuration::readConfiguration()
{
    qDebug() << "Configuration::readConfiguration(): Reading configuration from" << configuration->fileName();

    // Read the valid configuration flag
    settings.version = configuration->value("version").toInt();

    // Capture
    configuration->beginGroup("capture");
    settings.capture.captureDirectory = configuration->value("captureDirectory").toString();
    settings.capture.captureFormat = convertIntToCaptureFormat(configuration->value("captureFormat").toInt());
    settings.capture.flacCompressionLevel = configuration->value("flacCompressionLevel", 5).toInt();
    if (settings.capture.flacCompressionLevel < 0 || settings.capture.flacCompressionLevel > 8)
        settings.capture.flacCompressionLevel = 5;
    settings.capture.flacOutputFormat = configuration->value("flacOutputFormat", 0).toInt() == 1 ? 1 : 0;
    settings.capture.sampleRate = configuration->value("sampleRate", 40000).toInt();
    if (settings.capture.sampleRate < 1000 || settings.capture.sampleRate > 48000)
        settings.capture.sampleRate = 40000;
    configuration->endGroup();

    // UI
    configuration->beginGroup("ui");
    settings.ui.perSideNotesEnabled = configuration->value("perSideNotesEnabled").toBool();
    settings.ui.perSideMintEnabled = configuration->value("perSideMintEnabled").toBool();
    settings.ui.amplitudeLabelEnabled = configuration->value("amplitudeEnabled").toBool();
    settings.ui.amplitudeChartEnabled = configuration->value("graphType").toInt() > 0;
    settings.ui.language = configuration->value("language").toString();
    if (settings.ui.language != "en" && settings.ui.language != "zh_CN")
        settings.ui.language = defaultLanguage();
    configuration->endGroup();

    // Synchronised audio capture.  Start with sane defaults so settings files
    // written by versions before audio sync was added remain usable.
    settings.audioSync.values = AudioSyncSettings();
    configuration->beginGroup("audioSync");
    if (configuration->contains("enabled"))
        settings.audioSync.values.enabled = configuration->value("enabled").toBool();
    settings.audioSync.values.backend = configuration->value("backend", 0).toInt() == 1 ? AudioBackend::Fmedia : AudioBackend::Ffmpeg;
    settings.audioSync.values.audioContainer = configuration->value("audioFormat", 0).toInt() == 1 ? AudioContainer::Wav : AudioContainer::Flac;
    settings.audioSync.values.ffmpegPath = configuration->value("ffmpegPath").toString();
    settings.audioSync.values.ffmpegDevice = configuration->value("ffmpegDevice").toString();
    settings.audioSync.values.fmediaPath = configuration->value("fmediaPath").toString();
    settings.audioSync.values.fmediaDevice = configuration->value("fmediaDevice").toString();
    const int sampleRate = configuration->value("sampleRate", 48000).toInt();
    if (sampleRate >= 8000 && sampleRate <= 384000)
        settings.audioSync.values.sampleRate = sampleRate;
    const int bitDepth = configuration->value("bitDepth", 16).toInt();
    if (bitDepth == 16 || bitDepth == 24 || bitDepth == 32)
        settings.audioSync.values.bitDepth = bitDepth;
    const int channels = configuration->value("channels", 2).toInt();
    if (channels == 1 || channels == 2)
        settings.audioSync.values.channels = channels;
    settings.audioSync.values.startOffsetSeconds = configuration->value("startOffsetSeconds", 0.0).toDouble();
    configuration->endGroup();

    // USB
    configuration->beginGroup("usb");
    settings.usb.vid = static_cast<quint16>(configuration->value("vid").toUInt());
    settings.usb.pid = static_cast<quint16>(configuration->value("pid").toUInt());
    settings.usb.preferredDevice = configuration->value("preferredDevice").toString();
    settings.usb.diskBufferQueueSize = (size_t)configuration->value("diskBufferQueueSize").toULongLong();
    settings.usb.useSmallUsbTransferQueue = configuration->value("useSmallUsbTransferQueue").toBool();
    settings.usb.useSmallUsbTransfers = configuration->value("useSmallUsbTransfers").toBool();
    settings.usb.useWinUsb = configuration->value("useWinUsb").toBool();
    settings.usb.useAsyncFileIo = configuration->value("useAsyncFileIo").toBool();
    configuration->endGroup();

    // PIC
    configuration->beginGroup("pic");
    settings.pic.serialDevice = configuration->value("serialDevice").toString();
    settings.pic.serialSpeed = convertIntToSerialSpeeds(configuration->value("serialSpeed").toInt());
    settings.pic.keyLock = configuration->value("keyLock").toBool();
    configuration->endGroup();

    // Windows
    configuration->beginGroup("windows");
    settings.windows.mainWindowGeometry = configuration->value("mainWindowGeometry").toByteArray();
    settings.windows.playerRemoteDialogGeometry = configuration->value("playerRemoteDialogGeometry").toByteArray();
    settings.windows.advancedNamingDialogGeometry = configuration->value("advancedNamingDialogGeometry").toByteArray();
    settings.windows.automaticCaptureDialogGeometry = configuration->value("automaticCaptureDialogGeometry").toByteArray();
    settings.windows.configurationDialogGeometry = configuration->value("configurationDialogGeometry").toByteArray();
    configuration->endGroup();
}

void Configuration::setDefault()
{
    // Set up the default values
    settings.version = SETTINGSVERSION;

    // Capture
    settings.capture.captureDirectory = QDir::homePath();
    settings.capture.captureFormat = CaptureFormat::tenBitPacked;
    settings.capture.flacCompressionLevel = 5;
    settings.capture.flacOutputFormat = 0;
    settings.capture.sampleRate = 40000;

    // UI
    settings.ui.perSideNotesEnabled = false;
    settings.ui.perSideMintEnabled = false;
    settings.ui.amplitudeLabelEnabled = false;
    settings.ui.amplitudeChartEnabled = false;
    settings.ui.language = defaultLanguage();

    // Audio synchronisation
    settings.audioSync.values = AudioSyncSettings();

    // USB
    settings.usb.vid = 0x1D50;
    settings.usb.pid = 0x603B;
    settings.usb.preferredDevice = "";
    settings.usb.diskBufferQueueSize = 2ULL * 1024ULL * 1024ULL * 1024ULL;
    settings.usb.useSmallUsbTransferQueue = false;
    settings.usb.useSmallUsbTransfers = true;
#ifdef _WIN32
    settings.usb.useWinUsb = true;
    settings.usb.useAsyncFileIo = true;
#else
    settings.usb.useWinUsb = false;
    settings.usb.useAsyncFileIo = false;
#endif

    // PIC
    settings.pic.serialDevice = tr("");
    settings.pic.serialSpeed = SerialSpeeds::autoDetect;
    settings.pic.keyLock = false;

    // Windows
    settings.windows.mainWindowGeometry = QByteArray();
    settings.windows.playerRemoteDialogGeometry = QByteArray();
    settings.windows.advancedNamingDialogGeometry = QByteArray();
    settings.windows.automaticCaptureDialogGeometry = QByteArray();
    settings.windows.configurationDialogGeometry = QByteArray();
}

// Functions to convert enums to and from integer values --------------------------------------------------------------

// Enum conversion from CaptureFormat to int
qint32 Configuration::convertCaptureFormatToInt(CaptureFormat captureFormat)
{
    if (captureFormat == CaptureFormat::tenBitPacked) return 0;
    if (captureFormat == CaptureFormat::sixteenBitSigned) return 1;
    if (captureFormat == CaptureFormat::tenBitCdPacked) return 2;
    if (captureFormat == CaptureFormat::flacDirect) return 3;
    if (captureFormat == CaptureFormat::flacDirect16bit) return 4;
    if (captureFormat == CaptureFormat::sixteenBitSignedHalf) return 5;
    if (captureFormat == CaptureFormat::sixteenBitSignedQuarter) return 6;

    // Default to 0
    return 0;
}

// Enum conversion from int to CaptureFormat
Configuration::CaptureFormat Configuration::convertIntToCaptureFormat(qint32 captureInt)
{
    if (captureInt == 0) return CaptureFormat::tenBitPacked;
    if (captureInt == 1) return CaptureFormat::sixteenBitSigned;
    if (captureInt == 2) return CaptureFormat::tenBitCdPacked;
    if (captureInt == 3) return CaptureFormat::flacDirect;
    if (captureInt == 4) return CaptureFormat::flacDirect16bit;
    if (captureInt == 5) return CaptureFormat::sixteenBitSignedHalf;
    if (captureInt == 6) return CaptureFormat::sixteenBitSignedQuarter;

    // Default to 10 bit packed
    return CaptureFormat::tenBitPacked;
}

// Enum conversion from serial speed to int
qint32 Configuration::convertSerialSpeedsToInt(SerialSpeeds serialSpeeds)
{
    if (serialSpeeds == SerialSpeeds::bps1200) return 0;
    if (serialSpeeds == SerialSpeeds::bps2400) return 1;
    if (serialSpeeds == SerialSpeeds::bps4800) return 2;
    if (serialSpeeds == SerialSpeeds::bps9600) return 3;
    if (serialSpeeds == SerialSpeeds::autoDetect) return 4;

    // Default to auto detect
    return 4;
}

// Enum conversion from int to serial speed
Configuration::SerialSpeeds Configuration::convertIntToSerialSpeeds(qint32 serialInt)
{
    if (serialInt == 0) return SerialSpeeds::bps1200;
    if (serialInt == 1) return SerialSpeeds::bps2400;
    if (serialInt == 2) return SerialSpeeds::bps4800;
    if (serialInt == 3) return SerialSpeeds::bps9600;
    if (serialInt == 4) return SerialSpeeds::autoDetect;

    // Default to auto detect
    return SerialSpeeds::autoDetect;
}

// Functions to get and set configuration values ----------------------------------------------------------------------

// Capture settings
void Configuration::setCaptureDirectory(QString captureDirectory)
{
    settings.capture.captureDirectory = captureDirectory;
}

QString Configuration::getCaptureDirectory() const
{
    return settings.capture.captureDirectory;
}

void Configuration::setCaptureFormat(CaptureFormat captureFormat)
{
    settings.capture.captureFormat = captureFormat;
}

Configuration::CaptureFormat Configuration::getCaptureFormat() const
{
    return settings.capture.captureFormat;
}

void Configuration::setFlacCompressionLevel(int level)
{
    if (level < 0 || level > 8)
        level = 5;
    settings.capture.flacCompressionLevel = level;
}

int Configuration::getFlacCompressionLevel() const
{
    return settings.capture.flacCompressionLevel;
}

void Configuration::setFlacOutputFormat(int format)
{
    settings.capture.flacOutputFormat = (format == 1) ? 1 : 0;
}

int Configuration::getFlacOutputFormat() const
{
    return settings.capture.flacOutputFormat;
}

void Configuration::setSampleRate(int sampleRate)
{
    if (sampleRate < 1000 || sampleRate > 48000)
        sampleRate = 40000;
    settings.capture.sampleRate = sampleRate;
}

int Configuration::getSampleRate() const
{
    return settings.capture.sampleRate;
}

// USB settings
void Configuration::setUsbVid(quint16 vid)
{
    settings.usb.vid = vid;
}

quint16 Configuration::getUsbVid() const
{
    return settings.usb.vid;
}

void Configuration::setUsbPid(quint16 pid)
{
    settings.usb.pid = pid;
}

quint16 Configuration::getUsbPid() const
{
    return settings.usb.pid;
}

void Configuration::setUsbPreferredDevice(QString preferredDevice)
{
    settings.usb.preferredDevice = preferredDevice;
}

QString Configuration::getUsbPreferredDevice() const
{
    return settings.usb.preferredDevice;
}

void Configuration::setDiskBufferQueueSize(size_t state)
{
    settings.usb.diskBufferQueueSize = state;
}

size_t Configuration::getDiskBufferQueueSize() const
{
    return settings.usb.diskBufferQueueSize;
}

void Configuration::setUseSmallUsbTransferQueue(bool state)
{
    settings.usb.useSmallUsbTransferQueue = state;
}

bool Configuration::getUseSmallUsbTransferQueue() const
{
    return settings.usb.useSmallUsbTransferQueue;
}

void Configuration::setUseSmallUsbTransfers(bool state)
{
    settings.usb.useSmallUsbTransfers = state;
}

bool Configuration::getUseSmallUsbTransfers() const
{
    return settings.usb.useSmallUsbTransfers;
}

void Configuration::setUseWinUsb(bool state)
{
    settings.usb.useWinUsb = state;
}

bool Configuration::getUseWinUsb() const
{
    return settings.usb.useWinUsb;
}

void Configuration::setUseAsyncFileIo(bool state)
{
    settings.usb.useAsyncFileIo = state;
}

bool Configuration::getUseAsyncFileIo() const
{
    return settings.usb.useAsyncFileIo;
}

// PIC settings
void Configuration::setSerialSpeed(SerialSpeeds serialSpeed)
{
    settings.pic.serialSpeed = serialSpeed;
}

Configuration::SerialSpeeds Configuration::getSerialSpeed() const
{
    return settings.pic.serialSpeed;
}

void Configuration::setSerialDevice(QString serialDevice)
{
    settings.pic.serialDevice = serialDevice;
}

QString Configuration::getSerialDevice() const
{
    return settings.pic.serialDevice;
}

void Configuration::setKeyLock(bool keyLock)
{
    settings.pic.keyLock = keyLock;
}

bool Configuration::getKeyLock() const
{
    return settings.pic.keyLock;
}

// UI settings
void Configuration::setPerSideNotesEnabled(bool enabled)
{
    settings.ui.perSideNotesEnabled = enabled;
}

bool Configuration::getPerSideNotesEnabled() const
{
    return settings.ui.perSideNotesEnabled;
}

void Configuration::setPerSideMintEnabled(bool enabled)
{
    settings.ui.perSideMintEnabled = enabled;
}

bool Configuration::getPerSideMintEnabled() const
{
    return settings.ui.perSideMintEnabled;
}

void Configuration::setAmplitudeLabelEnabled(bool enabled)
{
    settings.ui.amplitudeLabelEnabled = enabled;
}

bool Configuration::getAmplitudeLabelEnabled() const
{
    return settings.ui.amplitudeLabelEnabled;
}

void Configuration::setAmplitudeChartEnabled(bool enabled)
{
    settings.ui.amplitudeChartEnabled = enabled;
}

bool Configuration::getAmplitudeChartEnabled() const
{
    return settings.ui.amplitudeChartEnabled;
}

void Configuration::setAudioSyncSettings(const AudioSyncSettings &audioSync)
{
    settings.audioSync.values = audioSync;
}

Configuration::AudioSyncSettings Configuration::getAudioSyncSettings() const
{
    return settings.audioSync.values;
}

void Configuration::setLanguage(const QString &language)
{
    settings.ui.language = (language == "zh_CN") ? "zh_CN" : "en";
}

QString Configuration::getLanguage() const
{
    return settings.ui.language;
}

// Windows
void Configuration::setMainWindowGeometry(QByteArray mainWindowGeometry)
{
    settings.windows.mainWindowGeometry = mainWindowGeometry;
}

QByteArray Configuration::getMainWindowGeometry() const
{
    return settings.windows.mainWindowGeometry;
}

void Configuration::setPlayerRemoteDialogGeometry(QByteArray playerRemoteDialogGeometry)
{
    settings.windows.playerRemoteDialogGeometry = playerRemoteDialogGeometry;
}

QByteArray Configuration::getPlayerRemoteDialogGeometry() const
{
    return settings.windows.playerRemoteDialogGeometry;
}

void Configuration::setAdvancedNamingDialogGeometry(QByteArray advancedNamingDialogGeometry)
{
    settings.windows.advancedNamingDialogGeometry = advancedNamingDialogGeometry;
}

QByteArray Configuration::getAdvancedNamingDialogGeometry() const
{
    return settings.windows.advancedNamingDialogGeometry;
}

void Configuration::setAutomaticCaptureDialogGeometry(QByteArray automaticCaptureDialogGeometry)
{
    settings.windows.automaticCaptureDialogGeometry = automaticCaptureDialogGeometry;
}

QByteArray Configuration::getAutomaticCaptureDialogGeometry() const
{
    return settings.windows.automaticCaptureDialogGeometry;
}

void Configuration::setConfigurationDialogGeometry(QByteArray configurationDialogGeometry)
{
    settings.windows.configurationDialogGeometry = configurationDialogGeometry;
}

QByteArray Configuration::getConfigurationDialogGeometry() const
{
    return settings.windows.configurationDialogGeometry;
}
