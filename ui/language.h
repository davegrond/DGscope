#pragma once

#include <QTranslator>
#include <QJsonObject>

namespace language {

bool savedEnglish();
QString measurementMarkHelp(QChar mark);

class EnglishTranslator final : public QTranslator {
public:
    EnglishTranslator();
    bool isEmpty() const override;
    QString translate(const char *context, const char *source, const char *disambiguation = nullptr,
                      int n = -1) const override;

private:
    QJsonObject m_strings;
};

}
