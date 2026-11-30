#include <QCoreApplication>
#include "tableprinter.h"
#include <QTableWidget>
#include <QTextDocument>
#include <QPdfWriter>
#include <QPageLayout>
#include <QPageSize>
#include <QFileDialog>
#include <QMessageBox>
#include <QDate>
#include <QLocale>
#ifdef SC_PRINT
#include <QPrinter>
#include <QPrintPreviewDialog>
#endif
void TablePrinter::print(QTableWidget *table,const QString &title,QWidget *parent){
 // Печатаются видимые строки, HTML экранируется.
 QString html="<h2>"+title.toHtmlEscaped()+"</h2><table border='1' cellspacing='0' cellpadding='3' style='font-size:8pt' width='100%'><thead><tr>";
 for(int c=0;c<table->columnCount();++c)html+="<th>"+table->horizontalHeaderItem(c)->text().toHtmlEscaped()+"</th>";html+="</tr></thead>";
 for(int r=0;r<table->rowCount();++r){if(table->isRowHidden(r)||(table->columnCount()==9 && table->item(r,0) && table->item(r,0)->text().isEmpty()))continue;html+="<tr>";for(int c=0;c<table->columnCount();++c){auto *item=table->item(r,c);QString s;if(item){auto v=item->data(Qt::DisplayRole);s=item->data(Qt::UserRole+1).isValid()?item->data(Qt::UserRole+1).toString():v.metaType().id()==QMetaType::QDate?v.toDate().toString("dd.MM.yyyy"):v.metaType().id()==QMetaType::Double?QLocale().toString(v.toDouble(),'f',2):item->text();}html+="<td>"+s.toHtmlEscaped().replace("\n","<br>")+"</td>";}html+="</tr>";}html+="</table>";QTextDocument doc;doc.setHtml(html);
#ifdef SC_PRINT
 QPrinter printer(QPrinter::HighResolution);printer.setPageSize(QPageSize(QPageSize::A3));printer.setPageOrientation(QPageLayout::Landscape);QPrintPreviewDialog preview(&printer,parent);QObject::connect(&preview,&QPrintPreviewDialog::paintRequested,&preview,[&](QPrinter *p){doc.print(p);});preview.exec();
#endif
 if(QMessageBox::question(parent,"PDF",QCoreApplication::translate("TablePrinter", "Save the print layout as PDF?"))!=QMessageBox::Yes)return;auto path=QFileDialog::getSaveFileName(parent,"PDF",QString(),"PDF (*.pdf)");if(path.isEmpty())return;if(!path.endsWith(".pdf",Qt::CaseInsensitive))path+=".pdf";QPdfWriter writer(path);writer.setPageSize(QPageSize(QPageSize::A3));writer.setPageOrientation(QPageLayout::Landscape);doc.print(&writer);
}
