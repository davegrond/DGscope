#include "connectioncheckdialog.h"

#include "language.h"
#include "theme.h"

#include <QClipboard>
#include <QGridLayout>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

ConnectionCheckDialog::ConnectionCheckDialog(QWidget *parent)
    : InstrumentDialog(label("Verbinding controleren"), QStringLiteral("connectionCheckDialog"), parent)
{
    setMinimumSize(760, 520);
    resize(820, 560);

    auto *body = contentLayout();

    auto *intro = new QLabel(label("Controleer de gekozen poort en de antwoorden van de meter."), this);
    intro->setTextFormat(Qt::PlainText);
    intro->setWordWrap(true);
    body->addWidget(intro);

    m_port = new QLabel(this);
    m_port->setObjectName(QStringLiteral("connectionCheckPort"));
    m_port->setProperty("cls", QStringLiteral("cardTitle"));
    m_port->setTextFormat(Qt::PlainText);
    m_port->setWordWrap(true);
    body->addWidget(m_port);

    auto *privacy = new QLabel(
        label("Alleen leescommando's; er worden geen instellingen gewijzigd."), this);
    privacy->setTextFormat(Qt::PlainText);
    privacy->setWordWrap(true);
    privacy->setProperty("cls", QStringLiteral("dim"));
    body->addWidget(privacy);

    auto *grid = new QGridLayout;
    grid->setHorizontalSpacing(12);
    grid->setVerticalSpacing(8);
    grid->setColumnStretch(2, 1);
    for (int i = 0; i < int(linkdiagnostics::Check::Count); ++i) {
        const auto check = linkdiagnostics::Check(i);
        auto *name = new QLabel(linkdiagnostics::checkName(check, language::savedEnglish()), this);
        name->setObjectName(QStringLiteral("diagnosticName%1").arg(i));
        name->setProperty("cls", QStringLiteral("rowLabel"));
        name->setTextFormat(Qt::PlainText);

        auto *status = new QLabel(this);
        status->setObjectName(QStringLiteral("diagnosticStatus%1").arg(i));
        status->setProperty("cls", QStringLiteral("chip"));
        status->setAlignment(Qt::AlignCenter);
        status->setMinimumWidth(112);
        status->setTextFormat(Qt::PlainText);

        auto *detail = new QLabel(this);
        detail->setObjectName(QStringLiteral("diagnosticDetail%1").arg(i));
        detail->setProperty("cls", QStringLiteral("dim"));
        detail->setWordWrap(true);
        detail->setTextFormat(Qt::PlainText);
        detail->setTextInteractionFlags(Qt::TextSelectableByMouse);

        grid->addWidget(name, i, 0, Qt::AlignTop);
        grid->addWidget(status, i, 1, Qt::AlignTop);
        grid->addWidget(detail, i, 2);

        m_names[i] = name;
        m_statuses[i] = status;
        m_details[i] = detail;
    }
    body->addLayout(grid);

    m_summary = new QLabel(this);
    m_summary->setObjectName(QStringLiteral("connectionCheckSummary"));
    m_summary->setProperty("cls", QStringLiteral("cardTitle"));
    m_summary->setTextFormat(Qt::PlainText);
    m_summary->setWordWrap(true);
    body->addWidget(m_summary);

    m_footnote = new QLabel(this);
    m_footnote->setObjectName(QStringLiteral("connectionCheckFootnote"));
    m_footnote->setProperty("cls", QStringLiteral("dim"));
    m_footnote->setTextFormat(Qt::PlainText);
    m_footnote->setWordWrap(true);
    body->addWidget(m_footnote);
    body->addStretch();

    auto *actions = new QHBoxLayout;
    m_copy = new QPushButton(label("Kopieer resultaat"), this);
    m_copy->setObjectName(QStringLiteral("copyConnectionCheck"));
    m_copy->setEnabled(false);
    m_retry = new QPushButton(label("Opnieuw controleren"), this);
    m_retry->setObjectName(QStringLiteral("retryConnectionCheck"));
    m_retry->setProperty("mainAction", true);
    actions->addWidget(m_copy);
    actions->addStretch();
    actions->addWidget(m_retry);
    body->addLayout(actions);

    connect(m_copy, &QPushButton::clicked, this, [this] { copyReport(); });

    setPort(QString(), false);
    setBusy(true);
    setSummary(label("Controleren…"));
}

void ConnectionCheckDialog::setPort(const QString &port, bool online)
{
    m_portText = port;
    m_online = online;
    if (port.isEmpty()) {
        m_port->setText(label("Geen poort gekozen."));
        m_port->setToolTip(QString());
        return;
    }
    m_port->setText(label("Poort: %1").arg(port));
    m_port->setToolTip(online ? label("Bestaande verbinding wordt hergebruikt.")
                              : label("De poort wordt geopend via de normale verbindingsflow."));
}

void ConnectionCheckDialog::setBusy(bool busy)
{
    m_busy = busy;
    m_retry->setEnabled(!busy);
    m_retry->setText(busy ? label("Controleren…") : label("Opnieuw controleren"));
    m_copy->setEnabled(!busy && !m_results.isEmpty());
}

void ConnectionCheckDialog::setResults(const QVector<linkdiagnostics::Result> &results)
{
    m_results = results;
    const bool english = language::savedEnglish();
    for (const linkdiagnostics::Result &result : results) {
        const int index = int(result.check);
        if (index < 0 || index >= int(linkdiagnostics::Check::Count))
            continue;
        m_names[index]->setText(linkdiagnostics::checkName(result.check, english));
        m_statuses[index]->setText(linkdiagnostics::statusName(result.status, english));
        QString color = QStringLiteral("#94a3b8");
        switch (result.status) {
        case linkdiagnostics::Status::Pass:
            color = QStringLiteral("#86efac");
            break;
        case linkdiagnostics::Status::Warn:
            color = QStringLiteral("#fde68a");
            break;
        case linkdiagnostics::Status::Fail:
            color = QStringLiteral("#fca5a5");
            break;
        case linkdiagnostics::Status::Pending:
        case linkdiagnostics::Status::Skip:
            break;
        }
        theme::setInlineStyle(m_statuses[index],
                              QStringLiteral("color:%1; font-weight:700;").arg(color));
        m_details[index]->setText(result.detail.isEmpty() ? QStringLiteral("—") : result.detail);
        m_details[index]->setToolTip(result.detail);
    }
    m_copy->setEnabled(!m_busy && !m_results.isEmpty());
}

void ConnectionCheckDialog::setSummary(const QString &text)
{
    m_summary->setText(text);
}

QString ConnectionCheckDialog::reportText() const
{
    QStringList lines;
    lines << label("Verbinding controleren");
    if (!m_portText.isEmpty())
        lines << label("Poort: %1").arg(m_portText);
    const bool english = language::savedEnglish();
    for (const linkdiagnostics::Result &result : m_results) {
        lines << QStringLiteral("[%1] %2 — %3")
                     .arg(linkdiagnostics::statusName(result.status, english),
                          linkdiagnostics::checkName(result.check, english),
                          result.detail.isEmpty() ? QStringLiteral("—") : result.detail);
    }
    return lines.join(QLatin1Char('\n'));
}

void ConnectionCheckDialog::copyReport()
{
    QGuiApplication::clipboard()->setText(reportText());
    m_footnote->setText(label("Resultaat gekopieerd naar het klembord."));
}
