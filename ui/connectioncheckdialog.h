#pragma once

#include "instrumentchrome.h"
#include "core/linkdiagnostics.h"

#include <QVector>

class QLabel;
class QPushButton;

class ConnectionCheckDialog final : public InstrumentDialog {
public:
    explicit ConnectionCheckDialog(QWidget *parent);

    void setPort(const QString &port, bool online);
    void setBusy(bool busy);
    void setResults(const QVector<linkdiagnostics::Result> &results);
    void setSummary(const QString &text);
    QPushButton *retryButton() const { return m_retry; }
    QString reportText() const;

private:
    static QString label(const char *text)
    {
        return QCoreApplication::translate("ConnectionCheckDialog", text);
    }
    void copyReport();

    QLabel *m_port = nullptr;
    QLabel *m_summary = nullptr;
    QLabel *m_footnote = nullptr;
    QLabel *m_names[int(linkdiagnostics::Check::Count)] = {};
    QLabel *m_statuses[int(linkdiagnostics::Check::Count)] = {};
    QLabel *m_details[int(linkdiagnostics::Check::Count)] = {};
    QPushButton *m_retry = nullptr;
    QPushButton *m_copy = nullptr;
    QVector<linkdiagnostics::Result> m_results;
    QString m_portText;
    bool m_online = false;
    bool m_busy = true;
};
