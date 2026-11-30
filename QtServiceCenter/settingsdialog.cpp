#include "settingsdialog.h"
#include "ui_settingsdialog.h"
#include "language.h"
#include <QMessageBox>
#include <QSignalBlocker>
// Выбор языка применяется сразу, только после успешного сохранения.
SettingsDialog::SettingsDialog(QWidget *parent):QDialog(parent),ui(new Ui::SettingsDialog){
 ui->setupUi(this);
 ui->languageCombo->addItem(QStringLiteral("Русский"),QStringLiteral("ru"));
 ui->languageCombo->addItem(QStringLiteral("English"),QStringLiteral("en"));
 ui->languageCombo->setCurrentIndex(ui->languageCombo->findData(Language::current()));
 connect(ui->languageCombo,&QComboBox::currentIndexChanged,this,[this](int index){
  if(!Language::set(ui->languageCombo->itemData(index).toString())){
   const QSignalBlocker blocker(ui->languageCombo);
   ui->languageCombo->setCurrentIndex(ui->languageCombo->findData(Language::current()));
   QMessageBox::warning(this,tr("Settings"),tr("Could not change or save the language."));
  }
  ui->retranslateUi(this);
 });
}
SettingsDialog::~SettingsDialog(){delete ui;}
