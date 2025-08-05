#ifndef SETTINGSDIALOG_HPP
#define SETTINGSDIALOG_HPP

#include "git/Repository/Repository.hpp"
#include "ui_SettingsDialog.h"

class SettingsDialog : public QDialog {
    Q_OBJECT

   public:
    explicit SettingsDialog(git::Repository *repo = nullptr, QWidget *parent = nullptr);

    static constexpr int colCount = 2;

   private slots:
    void applySettings();
    void addRemote();
    void deleteRemote();

   private:
    Ui::SettingsDialog _ui;
    git::Repository *_repo;

    void setupLocalTab() const;
    void setupGlobalTab() const;
    void setupTable(const git::RepositoryConfig *config) const;
    void formatRow(int row, const std::string &firstCol, const std::string &secondCol) const;
};

#endif  // SETTINGSDIALOG_HPP
