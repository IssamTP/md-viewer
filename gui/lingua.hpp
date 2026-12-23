#pragma once
#include <QLocale>

/// Segue la lingua dell'interfaccia, indipendentemente dal formato regionale.
inline QString traduci(const char *italiano, const char *inglese) {
    const auto lingua = QLocale().uiLanguages().value(0);
    return QString::fromUtf8(QLocale(lingua).language() == QLocale::Italian ? italiano : inglese);
}
