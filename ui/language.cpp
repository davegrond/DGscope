#include "language.h"

#include <QFile>
#include <QJsonDocument>
#include <QSettings>

namespace language {

bool savedEnglish()
{
    return QSettings().value(QStringLiteral("appearance/language")).toString() == QLatin1String("en");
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
