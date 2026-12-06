#pragma once

#include "instrumentchrome.h"

#include <QString>

class QLabel;
class QPlainTextEdit;

class FeedbackDialog final : public InstrumentDialog {
public:
    FeedbackDialog(const QString &report, QWidget *parent);

    QString reportText() const;

private:
    static QString label(const char *text)
    {
        return QCoreApplication::translate("FeedbackDialog", text);
    }
    void copyReport();
    void openIssue();

    QPlainTextEdit *m_report = nullptr;
    QLabel *m_status = nullptr;
};
