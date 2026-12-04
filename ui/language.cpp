#include "language.h"

#include <QCoreApplication>
#include <QFile>
#include <QJsonDocument>
#include <QSettings>

namespace language {

bool savedEnglish()
{
    return QSettings().value(QStringLiteral("appearance/language")).toString() == QLatin1String("en");
}

QString measurementMarkHelp(QChar mark)
{
    switch (mark.unicode()) {
    case '>':
        return QCoreApplication::translate("Measurements", "> Ondergrens. Het signaal is afgekapt en de werkelijke waarde is hoger.");
    case '<':
        return QCoreApplication::translate("Measurements", "< Bovengrens. Het signaal is afgekapt en de werkelijke waarde is lager.");
    case '?':
        return QCoreApplication::translate("Measurements", "? Onzekere waarde. Het signaal is afgekapt en daardoor kan de meting afwijken.");
    default:
        return {};
    }
}

EnglishTranslator::EnglishTranslator()
{
    QFile file(QStringLiteral(":/displays/english.json"));
    if (file.open(QIODevice::ReadOnly))
        m_strings = QJsonDocument::fromJson(file.readAll()).object();
}

bool EnglishTranslator::isEmpty() const
{
    return m_strings.isEmpty();
}

QString EnglishTranslator::translate(const char *, const char *source, const char *, int) const
{
    return m_strings.value(QString::fromUtf8(source)).toString();
}

}
