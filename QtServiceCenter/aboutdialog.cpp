#include "aboutdialog.h"
#include "ui_aboutdialog.h"
#include <QDialogButtonBox>
// Диалог сведений о программе.
AboutDialog::AboutDialog(QWidget *parent):QDialog(parent),ui(new Ui::AboutDialog){ui->setupUi(this);connect(ui->buttons,&QDialogButtonBox::rejected,this,&QDialog::reject);}
AboutDialog::~AboutDialog(){delete ui;}
