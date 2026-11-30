#pragma once
#include <QString>
class Language { public: static bool set(const QString &code); static QString current(); };
