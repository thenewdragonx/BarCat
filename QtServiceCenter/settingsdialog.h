#pragma once
#include <QDialog>
namespace Ui { class SettingsDialog; }
class SettingsDialog : public QDialog {
 Q_OBJECT
 Ui::SettingsDialog *ui;
public:
 explicit SettingsDialog(QWidget *parent=nullptr);
 ~SettingsDialog() override;
};
