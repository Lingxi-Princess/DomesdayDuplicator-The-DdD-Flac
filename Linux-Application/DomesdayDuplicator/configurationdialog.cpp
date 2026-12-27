/************************************************************************

    configurationdialog.cpp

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

#include "configurationdialog.h"
#include "ui_configurationdialog.h"
#include "audiosyncdialog.h"
#include <QMessageBox>
#include <QVBoxLayout>

ConfigurationDialog::ConfigurationDialog(QWidget *parent) :
    QDialog(parent)
{
    ui.reset(new Ui::ConfigurationDialog());
    ui->setupUi(this);

    // Embed the synchronized audio capture settings as an Audio page in
    // Preferences (the same location as the earlier DdD-Plus 2.2 interface).
    QWidget *audioPage = new QWidget(ui->tabWidget);
    QVBoxLayout *audioPageLayout = new QVBoxLayout(audioPage);
    audioPageLayout->setContentsMargins(0, 0, 0, 0);
    audioSyncDialog.reset(new AudioSyncDialog(audioPage));
    audioSyncDialog->setEmbeddedMode(true);
    audioPageLayout->addWidget(audioSyncDialog.get());
    ui->tabWidget->insertTab(3, audioPage, tr("Audio"));

    // The embedded audio page has more controls than the original compact
    // Preferences dialogue, so give the window enough room for every field.
    setMinimumSize(720, 650);
    resize(720, 650);

    // Build the captureFormatComboBox
    ui->captureFormatComboBox->clear();
    ui->captureFormatComboBox->addItem(tr("16-bit Signed Scaled (.raw, s16 uncompressed)"), Configuration::CaptureFormat::sixteenBitSigned);
    ui->captureFormatComboBox->addItem(tr("10-bit Packed Unsigned (.lds)"), Configuration::CaptureFormat::tenBitPacked);
    ui->captureFormatComboBox->addItem(tr("10-bit Packed Unsigned (4:1 decimation for CD) (.cds)"), Configuration::CaptureFormat::tenBitCdPacked);
    ui->captureFormatComboBox->addItem(tr("8-bit FLAC (on-the-fly compressed RF)"), Configuration::CaptureFormat::flacDirect);
    ui->captureFormatComboBox->addItem(tr("16-bit FLAC (on-the-fly compressed RF)"), Configuration::CaptureFormat::flacDirect16bit);
    ui->captureFormatComboBox->addItem(tr("16-bit Signed Scaled, 20 MSPS (1/2 rate downsampled)"), Configuration::CaptureFormat::sixteenBitSignedHalf);
    ui->captureFormatComboBox->addItem(tr("16-bit Signed Scaled, 10 MSPS (1/4 rate downsampled)"), Configuration::CaptureFormat::sixteenBitSignedQuarter);

    // FLAC output suffix selector: both .flac and .ldf are plain FLAC compression,
    // only the file suffix (and therefore the decoder convention) differs.
    ui->flacOutputFormatComboBox->clear();
    ui->flacOutputFormatComboBox->addItem(QStringLiteral(".flac"), 0);
    ui->flacOutputFormatComboBox->addItem(QStringLiteral(".ldf"), 1);

    // FLAC compression level selector (0 = fastest, 8 = best compression)
    ui->flacCompressionLevelComboBox->clear();
    ui->flacCompressionLevelComboBox->addItem(tr("0 - Fast (largest files)"), 0);
    ui->flacCompressionLevelComboBox->addItem(tr("1 - Fast"), 1);
    ui->flacCompressionLevelComboBox->addItem(tr("2 - Fast"), 2);
    ui->flacCompressionLevelComboBox->addItem(tr("3 - Fast"), 3);
    ui->flacCompressionLevelComboBox->addItem(tr("4 - Fast"), 4);
    ui->flacCompressionLevelComboBox->addItem(tr("5 - Default (balanced)"), 5);
    ui->flacCompressionLevelComboBox->addItem(tr("6 - High"), 6);
    ui->flacCompressionLevelComboBox->addItem(tr("7 - High"), 7);
    ui->flacCompressionLevelComboBox->addItem(tr("8 - Best (smallest files, slowest)"), 8);

    // Build the diskBufferQueueSizeComboBox
    ui->diskBufferQueueSizeComboBox->clear();
    ui->diskBufferQueueSizeComboBox->addItem(QStringLiteral("64MB"), QVariant::fromValue<qulonglong>(64ULL * 1024ULL * 1024ULL));
    ui->diskBufferQueueSizeComboBox->addItem(QStringLiteral("128MB"), QVariant::fromValue<qulonglong>(128ULL * 1024ULL * 1024ULL));
    ui->diskBufferQueueSizeComboBox->addItem(QStringLiteral("256MB"), QVariant::fromValue<qulonglong>(256ULL * 1024ULL * 1024ULL));
    ui->diskBufferQueueSizeComboBox->addItem(QStringLiteral("512MB"), QVariant::fromValue<qulonglong>(512ULL * 1024ULL * 1024ULL));
    ui->diskBufferQueueSizeComboBox->addItem(QStringLiteral("1GB"), QVariant::fromValue<qulonglong>(1024ULL * 1024ULL * 1024ULL));
    ui->diskBufferQueueSizeComboBox->addItem(QStringLiteral("2GB"), QVariant::fromValue<qulonglong>(2048ULL * 1024ULL * 1024ULL));

    // Build the serialSpeedComboBox
    ui->serialSpeedComboBox->clear();
    ui->serialSpeedComboBox->addItem(tr("Auto"), Configuration::SerialSpeeds::autoDetect);
    ui->serialSpeedComboBox->addItem("9600", Configuration::SerialSpeeds::bps9600);
    ui->serialSpeedComboBox->addItem("4800", Configuration::SerialSpeeds::bps4800);
    ui->serialSpeedComboBox->addItem("2400", Configuration::SerialSpeeds::bps2400);
    ui->serialSpeedComboBox->addItem("1200", Configuration::SerialSpeeds::bps1200);

    // Build the interface language selector. The language is loaded at start-up
    // so switching it takes effect after the application is restarted.
    ui->languageComboBox->clear();
    ui->languageComboBox->addItem(QStringLiteral("English"), QStringLiteral("en"));
    ui->languageComboBox->addItem(QStringLiteral("简体中文"), QStringLiteral("zh_CN"));

    // Show / hide the FLAC sample-rate and compression controls depending on
    // the selected capture format.
    connect(ui->captureFormatComboBox, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &ConfigurationDialog::onCaptureFormatChanged);
    onCaptureFormatChanged(ui->captureFormatComboBox->currentIndex());

    // If we're running on Linux, disable Windows-specific options.
#ifndef _WIN32
    ui->useWinUsb->setChecked(false);
    ui->useWinUsb->setEnabled(false);
    ui->useAsyncFileIo->setChecked(false);
    ui->useAsyncFileIo->setEnabled(false);
#endif
}

ConfigurationDialog::~ConfigurationDialog()
{
}

void ConfigurationDialog::updateDeviceList(const std::vector<std::string>& deviceList)
{
    // Build the captureFormatComboBox
    ui->preferredDeviceComboBox->clear();
    for (const auto& devicePath : deviceList)
    {
        ui->preferredDeviceComboBox->addItem(devicePath.c_str(), devicePath.c_str());
    }
}

// Load the configuration settings into the UI widgets
void ConfigurationDialog::loadConfiguration(const Configuration& configuration)
{
    // Read the configuration and set up the widgets

    // Capture
    ui->captureDirectoryLineEdit->setText(configuration.getCaptureDirectory());
    ui->captureFormatComboBox->setCurrentIndex(ui->captureFormatComboBox->findData(static_cast<unsigned int>(configuration.getCaptureFormat())));
    onCaptureFormatChanged(ui->captureFormatComboBox->currentIndex());
    if (ui->sampleRateComboBox->count() > 0) {
        const int sampleRateIndex = ui->sampleRateComboBox->findData(configuration.getSampleRate());
        if (sampleRateIndex >= 0)
            ui->sampleRateComboBox->setCurrentIndex(sampleRateIndex);
    }
    ui->flacCompressionLevelComboBox->setCurrentIndex(ui->flacCompressionLevelComboBox->findData(configuration.getFlacCompressionLevel()));
    ui->flacOutputFormatComboBox->setCurrentIndex(configuration.getFlacOutputFormat());

    // USB
    ui->vendorIdLineEdit->setText(QString::number(configuration.getUsbVid()));
    ui->productIdLineEdit->setText(QString::number(configuration.getUsbPid()));
    ui->preferredDeviceComboBox->setCurrentText(configuration.getUsbPreferredDevice());
    int bufferSizeIndex = ui->diskBufferQueueSizeComboBox->findData((qulonglong)configuration.getDiskBufferQueueSize());
    if (bufferSizeIndex < 0)
        bufferSizeIndex = ui->diskBufferQueueSizeComboBox->count() - 1; // e.g. an old 4GB setting -> cap at 2GB
    ui->diskBufferQueueSizeComboBox->setCurrentIndex(bufferSizeIndex);
    ui->useSmallUsbTransferQueue->setChecked(configuration.getUseSmallUsbTransferQueue());
    ui->useSmallUsbTransfers->setChecked(configuration.getUseSmallUsbTransfers());
#ifdef _WIN32
    ui->useWinUsb->setChecked(configuration.getUseWinUsb());
    ui->useAsyncFileIo->setChecked(configuration.getUseAsyncFileIo());
#endif

    // Player Integration

    // Build the serialDeviceComboBox
    ui->serialDeviceComboBox->clear();
    const auto infos = QSerialPortInfo::availablePorts();

    // Add additional "None" option to allow de-selection of COM port
    ui->serialDeviceComboBox->addItem(QString(tr("None")), QString(tr("None")));

    bool configuredSerialDevicePresent = false;
    for (const QSerialPortInfo &info : infos) {
        ui->serialDeviceComboBox->addItem(info.portName(), info.portName());

        // Is this the currently configured serial device?
        if (info.portName() == configuration.getSerialDevice())
                configuredSerialDevicePresent = true;
    }

    // Select the currently configured device (or default to 'none' if the device is not set)
    if (!configuredSerialDevicePresent) {
        // No device is present in the configuration or the configured device is no longer available - set to none
        ui->serialDeviceComboBox->setCurrentIndex(0);
    } else {
        // Set to the configured device
        int index = ui->serialDeviceComboBox->findData(configuration.getSerialDevice());
        ui->serialDeviceComboBox->setCurrentIndex(index);
    }

    // Select the currently configured serial speed
    ui->serialSpeedComboBox->setCurrentIndex(ui->serialSpeedComboBox->findData(static_cast<unsigned int>(configuration.getSerialSpeed())));

    // Keylock flag
    ui->keyLockCheckBox->setChecked(configuration.getKeyLock());

    // Advanced naming
    ui->perSideNotesCheckBox->setChecked(configuration.getPerSideNotesEnabled());
    ui->perSideMintCheckBox->setChecked(configuration.getPerSideMintEnabled());

    // Amplitude
    ui->amplitudeLabelCheckBox->setChecked(configuration.getAmplitudeLabelEnabled());
    ui->amplitudeChartCheckBox->setChecked(configuration.getAmplitudeChartEnabled());

    // Audio synchronization page
    audioSyncDialog->loadConfiguration(configuration);

    // Interface language
    ui->languageComboBox->setCurrentIndex(ui->languageComboBox->findData(configuration.getLanguage()));
}

// Save the configuration settings from the UI widgets
void ConfigurationDialog::saveConfiguration(Configuration& configuration)
{
    qDebug() << "ConfigurationDialog::saveConfiguration(): Saving configuration";

    // Capture
    configuration.setCaptureDirectory(ui->captureDirectoryLineEdit->text());
    configuration.setCaptureFormat(static_cast<Configuration::CaptureFormat>(ui->captureFormatComboBox->itemData(ui->captureFormatComboBox->currentIndex()).toInt()));
    configuration.setFlacCompressionLevel(ui->flacCompressionLevelComboBox->itemData(ui->flacCompressionLevelComboBox->currentIndex()).toInt());
    configuration.setFlacOutputFormat(ui->flacOutputFormatComboBox->currentIndex());
    if (ui->sampleRateComboBox->count() > 0)
        configuration.setSampleRate(ui->sampleRateComboBox->currentData().toInt());

    // USB
    configuration.setUsbVid(static_cast<quint16>(ui->vendorIdLineEdit->text().toInt()));
    configuration.setUsbPid(static_cast<quint16>(ui->productIdLineEdit->text().toInt()));
    configuration.setUsbPreferredDevice(ui->preferredDeviceComboBox->currentText());
    configuration.setDiskBufferQueueSize((size_t)ui->diskBufferQueueSizeComboBox->itemData(ui->diskBufferQueueSizeComboBox->currentIndex()).toULongLong());
    configuration.setUseSmallUsbTransferQueue(ui->useSmallUsbTransferQueue->isChecked());
    configuration.setUseSmallUsbTransfers(ui->useSmallUsbTransfers->isChecked());
    configuration.setUseWinUsb(ui->useWinUsb->isChecked());
    configuration.setUseAsyncFileIo(ui->useAsyncFileIo->isChecked());

    // Player integration - serial device
    configuration.setSerialDevice(ui->serialDeviceComboBox->currentText());

    // Player integration - Serial speed
    configuration.setSerialSpeed(static_cast<Configuration::SerialSpeeds>(ui->serialSpeedComboBox->itemData(ui->serialSpeedComboBox->currentIndex()).toInt()));

    // KeyLock
    configuration.setKeyLock(ui->keyLockCheckBox->isChecked());

    // Advanced naming
    configuration.setPerSideNotesEnabled(ui->perSideNotesCheckBox->isChecked());
    configuration.setPerSideMintEnabled(ui->perSideMintCheckBox->isChecked());

    // Amplitude
    configuration.setAmplitudeLabelEnabled(ui->amplitudeLabelCheckBox->isChecked());
    configuration.setAmplitudeChartEnabled(ui->amplitudeChartCheckBox->isChecked());

    // Audio synchronization page
    audioSyncDialog->saveConfiguration(configuration);

    // Interface language
    configuration.setLanguage(ui->languageComboBox->currentData().toString());

    // Save the configuration to disk
    configuration.writeConfiguration();
}

// Browse for capture directory button clicked
void ConfigurationDialog::on_captureDirectoryPushButton_clicked()
{
    QString captureDirectoryPath;

    captureDirectoryPath = QFileDialog::getExistingDirectory(this, tr("Select capture directory"), ui->captureDirectoryLineEdit->text());

    if (captureDirectoryPath.isEmpty()) {
        qDebug() << "ConfigurationDialog::on_captureDirectoryPushButton_clicked(): QFileDialog::getExistingDirectory returned empty directory path";
    } else {
        ui->captureDirectoryLineEdit->setText(captureDirectoryPath);
    }
}

// Save configuration clicked
void ConfigurationDialog::on_buttonBox_accepted()
{
    qDebug() << "ConfigurationDialog::on_buttonBox_accepted(): Configuration changed";

    // Validate the embedded Audio page before allowing Preferences to close.
    QString errorMessage;
    if (!audioSyncDialog->validateCurrentSettings(&errorMessage)) {
        QMessageBox::warning(this, tr("Audio"), errorMessage);
        return;
    }

    // Emit a configuration changed signal
    emit configurationChanged();
}

// Cancel configuration clicked
void ConfigurationDialog::on_buttonBox_rejected()
{
    qDebug() << "ConfigurationDialog::on_buttonBox_rejected(): Ignoring configuration changes";
}

// Any button clicked
void ConfigurationDialog::on_buttonBox_clicked(QAbstractButton *button)
{
    // Check for restore defaults button
    if (button == ui->buttonBox->button(QDialogButtonBox::RestoreDefaults)) {
        qDebug() << "ConfigurationDialog::on_buttonBox_clicked(): Restore defaults clicked";

        Configuration defaultConfig(this);
        defaultConfig.setDefault();
        loadConfiguration(defaultConfig);
    }
}

// Update the FLAC controls (sample rate list, suffix and compression level)
// for the newly selected capture format.
void ConfigurationDialog::onCaptureFormatChanged(int index)
{
    const Configuration::CaptureFormat format = static_cast<Configuration::CaptureFormat>(
        ui->captureFormatComboBox->itemData(index).toInt());
    const bool is8BitFlac = (format == Configuration::CaptureFormat::flacDirect);
    const bool is16BitFlac = (format == Configuration::CaptureFormat::flacDirect16bit);
    const bool isFlac = is8BitFlac || is16BitFlac;

    ui->flacCompressionLabel->setVisible(isFlac);
    ui->flacCompressionLevelComboBox->setVisible(isFlac);
    ui->flacOutputFormatLabel->setVisible(isFlac);
    ui->flacOutputFormatComboBox->setVisible(isFlac);
    ui->flacInfoLabel->setVisible(isFlac);
    ui->sampleRateLabel->setVisible(isFlac);
    ui->sampleRateComboBox->setVisible(isFlac);

    if (!isFlac)
        return;

    const int previousRate = ui->sampleRateComboBox->currentData().toInt();
    ui->sampleRateComboBox->blockSignals(true);
    ui->sampleRateComboBox->clear();
    if (is8BitFlac) {
        ui->sampleRateComboBox->addItem(tr("40 MSPS"), 40000);
        ui->sampleRateComboBox->addItem(tr("28 MSPS"), 28000);
        ui->sampleRateComboBox->addItem(tr("24 MSPS (S-VHS/Video8)"), 24000);
        ui->sampleRateComboBox->addItem(tr("20 MSPS (VHS PAL)"), 20000);
        ui->sampleRateComboBox->addItem(tr("18 MSPS"), 18000);
        ui->sampleRateComboBox->addItem(tr("16 MSPS"), 16000);
        ui->sampleRateComboBox->addItem(tr("10 MSPS"), 10000);
    } else {
        ui->sampleRateComboBox->addItem(tr("40 MSPS"), 40000);
        ui->sampleRateComboBox->addItem(tr("20 MSPS (VHS PAL)"), 20000);
        ui->sampleRateComboBox->addItem(tr("10 MSPS"), 10000);
    }
    const int rateIndex = ui->sampleRateComboBox->findData(previousRate);
    ui->sampleRateComboBox->setCurrentIndex(rateIndex >= 0 ? rateIndex : 0);
    ui->sampleRateComboBox->blockSignals(false);
}
