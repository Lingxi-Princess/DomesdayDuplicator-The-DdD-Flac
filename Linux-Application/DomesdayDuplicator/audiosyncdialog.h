/************************************************************************
    audiosyncdialog.h

    Synchronised audio capture settings dialog for Domesday Duplicator Plus.
    This file is part of Domesday Duplicator and is licensed under GPLv3.
************************************************************************/
#pragma once

#include <QDialog>
#include <memory>
#include "configuration.h"

class QAbstractButton;
class QLineEdit;

namespace Ui {
class AudioSyncDialog;
}

class AudioSyncDialog : public QDialog
{
    Q_OBJECT

public:
    explicit AudioSyncDialog(QWidget *parent = nullptr);
    ~AudioSyncDialog() override;

    void loadConfiguration(const Configuration &configuration);
    void saveConfiguration(Configuration &configuration);
    bool validateCurrentSettings(QString *errorMessage = nullptr) const;
    void setEmbeddedMode(bool embedded);

signals:
    void configurationChanged();

private slots:
    void updateControlStates();
    void updateOffsetSummary();
    void acceptSettings();
    void on_buttonBox_clicked(QAbstractButton *button);
    void on_ffmpegPathBrowseButton_clicked();
    void on_fmediaPathBrowseButton_clicked();
    void on_ffmpegDevicesPushButton_clicked();
    void on_fmediaDevicesPushButton_clicked();
    void on_offsetResetPushButton_clicked();

private:
    Configuration::AudioSyncSettings settingsFromUi() const;
    void setUiFromSettings(const Configuration::AudioSyncSettings &settings);
    void populateFmediaDevices(const QList<QPair<QString, QString>> &devices, const QString &selected);
    void browseForExecutable(QLineEdit *lineEdit, const QString &title);

    std::unique_ptr<Ui::AudioSyncDialog> ui;
};
