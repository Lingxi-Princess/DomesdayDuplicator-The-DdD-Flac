/************************************************************************
    audiosyncdialog.cpp

    Synchronised audio capture settings dialog for Domesday Duplicator Plus.
    This file is part of Domesday Duplicator and is licensed under GPLv3.
************************************************************************/
#include "audiosyncdialog.h"
#include "audiosynchronizer.h"
#include "ui_audiosyncdialog.h"

#include <QAbstractButton>
#include <QApplication>
#include <QComboBox>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QIntValidator>
#include <QLineEdit>
#include <QMessageBox>
#include <QProcess>
#include <QPushButton>
#include <QScopeGuard>
#include <QStandardPaths>

AudioSyncDialog::AudioSyncDialog(QWidget *parent) :
    QDialog(parent)
{
    ui.reset(new Ui::AudioSyncDialog());
    ui->setupUi(this);

    // Backend selector
    ui->backendComboBox->clear();
    ui->backendComboBox->addItem(QStringLiteral("FFmpeg"), static_cast<int>(Configuration::AudioBackend::Ffmpeg));
    ui->backendComboBox->addItem(QStringLiteral("fmedia"), static_cast<int>(Configuration::AudioBackend::Fmedia));

    // Common recording format
    ui->audioFormatComboBox->clear();
    ui->audioFormatComboBox->addItem(tr("FLAC (lossless compressed)"), static_cast<int>(Configuration::AudioContainer::Flac));
    ui->audioFormatComboBox->addItem(tr("WAV PCM (uncompressed)"), static_cast<int>(Configuration::AudioContainer::Wav));

    ui->sampleRateComboBox->clear();
    ui->sampleRateComboBox->addItems(QStringList() << "44100" << "48000" << "88200" << "96000" << "176400" << "192000" << "384000");
    ui->sampleRateComboBox->lineEdit()->setValidator(new QIntValidator(8000, 384000, this));
    ui->sampleRateComboBox->lineEdit()->setAlignment(Qt::AlignRight);

    ui->bitDepthComboBox->clear();
    ui->bitDepthComboBox->addItem(tr("16-bit PCM"), 16);
    ui->bitDepthComboBox->addItem(tr("24-bit PCM"), 24);
    ui->bitDepthComboBox->addItem(tr("32-bit PCM"), 32);

    ui->channelsComboBox->clear();
    ui->channelsComboBox->addItem(tr("Stereo (2 channels)"), 2);
    ui->channelsComboBox->addItem(tr("Mono (1 channel)"), 1);

    ui->fmediaDeviceComboBox->clear();
    ui->fmediaDeviceComboBox->addItem(tr("Default capture device"), QString());

    connect(ui->backendComboBox, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &AudioSyncDialog::updateControlStates);
    connect(ui->offsetSpinBox, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &AudioSyncDialog::updateOffsetSummary);
    connect(ui->buttonBox, &QDialogButtonBox::accepted, this, &AudioSyncDialog::acceptSettings);
    connect(ui->buttonBox, &QDialogButtonBox::rejected, this, &QDialog::reject);

    updateControlStates();
    updateOffsetSummary();
}

AudioSyncDialog::~AudioSyncDialog()
{
}

Configuration::AudioSyncSettings AudioSyncDialog::settingsFromUi() const
{
    Configuration::AudioSyncSettings settings;
    settings.enabled = ui->enabledCheckBox->isChecked();
    settings.backend = static_cast<Configuration::AudioBackend>(ui->backendComboBox->currentData().toInt());
    settings.audioContainer = static_cast<Configuration::AudioContainer>(ui->audioFormatComboBox->currentData().toInt());
    settings.ffmpegPath = ui->ffmpegPathLineEdit->text().trimmed();
    settings.ffmpegDevice = ui->ffmpegDeviceComboBox->currentText().trimmed();
    settings.fmediaPath = ui->fmediaPathLineEdit->text().trimmed();
    settings.fmediaDevice = ui->fmediaDeviceComboBox->currentData().toString();
    settings.sampleRate = ui->sampleRateComboBox->currentText().trimmed().toInt();
    settings.bitDepth = ui->bitDepthComboBox->currentData().toInt();
    settings.channels = ui->channelsComboBox->currentData().toInt();
    settings.startOffsetSeconds = ui->offsetSpinBox->value();
    return settings;
}

void AudioSyncDialog::setUiFromSettings(const Configuration::AudioSyncSettings &settings)
{
    ui->enabledCheckBox->setChecked(settings.enabled);
    const int backendIndex = ui->backendComboBox->findData(static_cast<int>(settings.backend));
    ui->backendComboBox->setCurrentIndex(backendIndex >= 0 ? backendIndex : 0);

    const int formatIndex = ui->audioFormatComboBox->findData(static_cast<int>(settings.audioContainer));
    ui->audioFormatComboBox->setCurrentIndex(formatIndex >= 0 ? formatIndex : 0);

    ui->ffmpegPathLineEdit->setText(settings.ffmpegPath);
    ui->ffmpegDeviceComboBox->setCurrentText(settings.ffmpegDevice);
    ui->fmediaPathLineEdit->setText(settings.fmediaPath);

    // Keep a previously configured fmedia device number selectable even when
    // devices have not been detected in this session.
    const QString selectedFmediaDevice = settings.fmediaDevice.trimmed();
    if (!selectedFmediaDevice.isEmpty() && ui->fmediaDeviceComboBox->findData(selectedFmediaDevice) < 0)
        ui->fmediaDeviceComboBox->addItem(tr("Device #%1").arg(selectedFmediaDevice), selectedFmediaDevice);
    int fmediaIndex = ui->fmediaDeviceComboBox->findData(selectedFmediaDevice);
    if (fmediaIndex < 0) fmediaIndex = 0;
    ui->fmediaDeviceComboBox->setCurrentIndex(fmediaIndex);

    ui->sampleRateComboBox->setCurrentText(QString::number(settings.sampleRate));
    int index = ui->bitDepthComboBox->findData(settings.bitDepth);
    ui->bitDepthComboBox->setCurrentIndex(index >= 0 ? index : 0);
    index = ui->channelsComboBox->findData(settings.channels);
    ui->channelsComboBox->setCurrentIndex(index >= 0 ? index : 0);
    ui->offsetSpinBox->setValue(settings.startOffsetSeconds);

    updateControlStates();
    updateOffsetSummary();
}

void AudioSyncDialog::loadConfiguration(const Configuration &configuration)
{
    // Start from the saved values, then keep any detected fmedia device names
    // while selecting the configured device.
    ui->fmediaDeviceComboBox->clear();
    ui->fmediaDeviceComboBox->addItem(tr("Default capture device"), QString());
    ui->ffmpegDeviceComboBox->clear();
    ui->ffmpegDeviceComboBox->setCurrentText(QString());
    setUiFromSettings(configuration.getAudioSyncSettings());
}

void AudioSyncDialog::saveConfiguration(Configuration &configuration)
{
    configuration.setAudioSyncSettings(settingsFromUi());
}

bool AudioSyncDialog::validateCurrentSettings(QString *errorMessage) const
{
    const Configuration::AudioSyncSettings settings = settingsFromUi();
    if (!settings.enabled) {
        if (errorMessage) errorMessage->clear();
        return true;
    }
    return AudioSynchronizer::validateSettings(settings, errorMessage);
}

void AudioSyncDialog::setEmbeddedMode(bool embedded)
{
    // Used as the Audio page in Preferences: hide the dialogue-level button
    // box because Preferences has its own Save / Cancel buttons.
    ui->buttonBox->setVisible(!embedded);
    if (embedded) {
        setWindowFlags(Qt::Widget);
        setModal(false);
    }
}

void AudioSyncDialog::updateControlStates()
{
    const int index = ui->backendComboBox->currentIndex();
    if (index >= 0)
        ui->backendStackedWidget->setCurrentIndex(index);
}

void AudioSyncDialog::updateOffsetSummary()
{
    const double offset = ui->offsetSpinBox->value();
    if (qAbs(offset) < 0.0005) {
        ui->offsetSummaryLabel->setText(tr("Audio starts with RF capture."));
    } else if (offset < 0.0) {
        ui->offsetSummaryLabel->setText(tr("Audio starts %1 s before RF capture.").arg(QString::number(-offset, 'f', 3)));
    } else {
        ui->offsetSummaryLabel->setText(tr("Audio starts %1 s after RF capture.").arg(QString::number(offset, 'f', 3)));
    }
}

void AudioSyncDialog::acceptSettings()
{
    QString errorMessage;
    if (!validateCurrentSettings(&errorMessage)) {
        QMessageBox::warning(this, tr("Audio synchronization"), errorMessage);
        return;
    }
    emit configurationChanged();
    accept();
}

void AudioSyncDialog::on_buttonBox_clicked(QAbstractButton *button)
{
    if (button == ui->buttonBox->button(QDialogButtonBox::RestoreDefaults)) {
        // Reset only the audio synchronization settings; leave language and
        // every other application preference untouched.
        Configuration::AudioSyncSettings defaults;
        setUiFromSettings(defaults);
    }
}

void AudioSyncDialog::on_offsetResetPushButton_clicked()
{
    ui->offsetSpinBox->setValue(0.0);
}

void AudioSyncDialog::browseForExecutable(QLineEdit *lineEdit, const QString &title)
{
    QString initialDirectory;
    const QString resolved = AudioSynchronizer::resolveExecutablePath(Configuration::AudioBackend::Ffmpeg, lineEdit->text());
    if (!resolved.isEmpty())
        initialDirectory = QFileInfo(resolved).absolutePath();
    else
        initialDirectory = QCoreApplication::applicationDirPath();

    const QString path = QFileDialog::getOpenFileName(this, title, initialDirectory,
                                                       tr("Executables (*.exe);;All files (*)"));
    if (!path.isEmpty())
        lineEdit->setText(QDir::toNativeSeparators(path));
}

void AudioSyncDialog::on_ffmpegPathBrowseButton_clicked()
{
    browseForExecutable(ui->ffmpegPathLineEdit, tr("Select the FFmpeg executable"));
}

void AudioSyncDialog::on_fmediaPathBrowseButton_clicked()
{
    const QString current = ui->fmediaPathLineEdit->text();
    QString initialDirectory;
    const QString resolved = AudioSynchronizer::resolveExecutablePath(Configuration::AudioBackend::Fmedia, current);
    if (!resolved.isEmpty())
        initialDirectory = QFileInfo(resolved).absolutePath();
    else
        initialDirectory = QCoreApplication::applicationDirPath();
    const QString path = QFileDialog::getOpenFileName(this, tr("Select the fmedia executable"), initialDirectory,
                                                       tr("Executables (*.exe);;All files (*)"));
    if (!path.isEmpty())
        ui->fmediaPathLineEdit->setText(QDir::toNativeSeparators(path));
}

void AudioSyncDialog::on_ffmpegDevicesPushButton_clicked()
{
    const QString executable = AudioSynchronizer::resolveExecutablePath(Configuration::AudioBackend::Ffmpeg,
                                                                         ui->ffmpegPathLineEdit->text());
    if (executable.isEmpty()) {
        QMessageBox::warning(this, tr("Audio synchronization"),
                             tr("FFmpeg executable was not found. Set its path before detecting devices."));
        return;
    }

    QApplication::setOverrideCursor(Qt::WaitCursor);
    auto cursorGuard = qScopeGuard([]() { QApplication::restoreOverrideCursor(); });
    QProcess process;
    process.start(executable, AudioSynchronizer::ffmpegDeviceListArguments());
    if (!process.waitForStarted(2000) || !process.waitForFinished(6000)) {
        process.kill();
        process.waitForFinished(500);
        QMessageBox::warning(this, tr("Audio synchronization"),
                             tr("FFmpeg did not finish enumerating audio devices.\n%1").arg(process.errorString()));
        return;
    }

    QByteArray output = process.readAllStandardOutput() + process.readAllStandardError();
    const QStringList devices = AudioSynchronizer::parseFfmpegAudioDevices(output);
    if (devices.isEmpty()) {
        QMessageBox::information(this, tr("Detect devices"),
                                 tr("No DirectShow audio input devices were reported by FFmpeg. Check that an audio input is connected and its driver is installed."));
        return;
    }

    const QString currentDevice = ui->ffmpegDeviceComboBox->currentText();
    ui->ffmpegDeviceComboBox->clear();
    ui->ffmpegDeviceComboBox->addItems(devices);
    if (!currentDevice.isEmpty())
        ui->ffmpegDeviceComboBox->setCurrentText(currentDevice);
    else
        ui->ffmpegDeviceComboBox->setCurrentIndex(0);
}

void AudioSyncDialog::populateFmediaDevices(const QList<QPair<QString, QString>> &devices, const QString &selected)
{
    ui->fmediaDeviceComboBox->clear();
    ui->fmediaDeviceComboBox->addItem(tr("Default capture device"), QString());
    for (const auto &device : devices)
        ui->fmediaDeviceComboBox->addItem(tr("Device #%1: %2").arg(device.first, device.second), device.first);
    int index = ui->fmediaDeviceComboBox->findData(selected);
    if (index < 0) index = 0;
    ui->fmediaDeviceComboBox->setCurrentIndex(index);
}

void AudioSyncDialog::on_fmediaDevicesPushButton_clicked()
{
    const QString currentDevice = ui->fmediaDeviceComboBox->currentData().toString();
    const QString executable = AudioSynchronizer::resolveExecutablePath(Configuration::AudioBackend::Fmedia,
                                                                         ui->fmediaPathLineEdit->text());
    if (executable.isEmpty()) {
        QMessageBox::warning(this, tr("Audio synchronization"),
                             tr("fmedia executable was not found. Set its path before detecting devices."));
        return;
    }

    QApplication::setOverrideCursor(Qt::WaitCursor);
    auto cursorGuard = qScopeGuard([]() { QApplication::restoreOverrideCursor(); });
    QProcess process;
    process.start(executable, AudioSynchronizer::fmediaDeviceListArguments());
    if (!process.waitForStarted(2000) || !process.waitForFinished(6000)) {
        process.kill();
        process.waitForFinished(500);
        QMessageBox::warning(this, tr("Audio synchronization"),
                             tr("fmedia did not finish enumerating audio devices.\n%1").arg(process.errorString()));
        return;
    }

    const QByteArray output = process.readAllStandardOutput() + process.readAllStandardError();
    const auto devices = AudioSynchronizer::parseFmediaCaptureDevices(output);
    if (devices.isEmpty()) {
        QMessageBox::information(this, tr("Detect devices"),
                                 tr("fmedia did not report any audio capture devices. Check that an audio input is connected and its driver is installed."));
        return;
    }
    populateFmediaDevices(devices, currentDevice);
}
