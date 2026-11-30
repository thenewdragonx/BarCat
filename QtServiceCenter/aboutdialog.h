#pragma once
#include <QDialog>
namespace Ui { class AboutDialog; }
class AboutDialog : public QDialog { Q_OBJECT
 Ui::AboutDialog *ui;
public: explicit AboutDialog(QWidget *parent=nullptr); ~AboutDialog() override;
};
