#include "language.h"
#include <QApplication>
#include <QTranslator>
#include <QLibraryInfo>
#include "appsettings.h"
#include <QDir>
#include <memory>
namespace { std::unique_ptr<QTranslator> appTr, qtTr; QString lang="en"; }
QString Language::current(){return lang;}
bool Language::set(const QString &code){
 // Сначала загружаем новый перевод, затем заменяем действующий.
 if(code!="en" && code!="ru") return false;
 auto next=std::make_unique<QTranslator>(); auto standard=std::make_unique<QTranslator>();
 if(code!="en" && !next->load(":/i18n/qtservicecenter_"+code+".qm") && !next->load(QCoreApplication::applicationDirPath()+"/qtservicecenter_"+code+".qm")) return false;
 if(code!="en") standard->load("qtbase_"+code,QLibraryInfo::path(QLibraryInfo::TranslationsPath));
 if(!AppSettings::setValue("language",code)) return false;
 if(appTr) qApp->removeTranslator(appTr.get()); if(qtTr) qApp->removeTranslator(qtTr.get());
 lang=code; appTr=std::move(next); qtTr=std::move(standard);
 if(!qtTr->isEmpty()) qApp->installTranslator(qtTr.get()); if(!appTr->isEmpty()) qApp->installTranslator(appTr.get());
 return true;
}
