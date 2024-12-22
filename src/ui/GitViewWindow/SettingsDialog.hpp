#ifndef SETTINGSDIALOG_HPP
#define SETTINGSDIALOG_HPP

#include <qdatetime.h>
#include <QTabWidget>
#include <QWidget>
#include <QDialog>
#include "ui_SettingsDialog.h"
#include "git/Repository/Repository.hpp"

class SettingsDialog : public QDialog {
    Q_OBJECT

public:
    explicit SettingsDialog(git::Repository *repo = nullptr, QWidget *parent = nullptr);

    Ui::SettingsDialog getUi() const;

private:
    Ui::SettingsDialog ui;
    git::Repository *_repo;
    void setupLocalTab();
    void setupGlobalTab();
};

#endif  // SETTINGSDIALOG_HPP