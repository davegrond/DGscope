#include "feedbackdialog.h"

#include <QClipboard>
#include <QDesktopServices>
#include <QFontDatabase>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QUrl>
#include <QUrlQuery>
#include <QVBoxLayout>

FeedbackDialog::FeedbackDialog(const QString &report, QWidget *parent)
    : InstrumentDialog(label("Probleem melden"), QStringLiteral("feedbackDialog"), parent)
{
    setMinimumSize(700, 560);
    resize(760, 600);

    auto *body = contentLayout();
    auto *intro = new QLabel(label("Kopieer dit rapport en plak het in de GitHub-issue."), this);
    intro->setTextFormat(Qt::PlainText);
    intro->setWordWrap(true);
    body->addWidget(intro);

    auto *heading = new QLabel(label("Diagnostisch rapport"), this);
    heading->setProperty("cls", QStringLiteral("cardTitle"));
    body->addWidget(heading);

    m_report = new QPlainTextEdit(report, this);
    m_report->setObjectName(QStringLiteral("diagnosticReport"));
    m_report->setReadOnly(true);
    m_report->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    m_report->setAccessibleName(label("Diagnostisch rapport"));
    m_report->setMinimumHeight(300);
    body->addWidget(m_report, 1);

    auto *privacy = new QLabel(
        label("Het rapport bevat app-, systeem- en verbindingsgegevens, maar geen meetwaarden of SCPI-verkeer."),
        this);
    privacy->setTextFormat(Qt::PlainText);
    privacy->setWordWrap(true);
    privacy->setProperty("cls", QStringLiteral("dim"));
    body->addWidget(privacy);

    m_status = new QLabel(this);
    m_status->setObjectName(QStringLiteral("feedbackStatus"));
    m_status->setTextFormat(Qt::PlainText);
    m_status->setWordWrap(true);
    m_status->setProperty("cls", QStringLiteral("dim"));
    body->addWidget(m_status);

    auto *actions = new QHBoxLayout;
    auto *copy = new QPushButton(label("Kopieer rapport"), this);
    copy->setObjectName(QStringLiteral("copyDiagnosticReport"));
    auto *open = new QPushButton(label("Open GitHub-issue"), this);
    open->setObjectName(QStringLiteral("openDiagnosticIssue"));
    open->setProperty("mainAction", true);
    actions->addWidget(copy);
    actions->addWidget(open);
    actions->addStretch();
    body->addLayout(actions);

    connect(copy, &QPushButton::clicked, this, [this] { copyReport(); });
    connect(open, &QPushButton::clicked, this, [this] { openIssue(); });
}

QString FeedbackDialog::reportText() const
{
    return m_report ? m_report->toPlainText() : QString();
}

void FeedbackDialog::copyReport()
{
    QGuiApplication::clipboard()->setText(reportText());
    m_status->setText(label("Rapport gekopieerd naar het klembord."));
}

void FeedbackDialog::openIssue()
{
    copyReport();
    QUrl url(QStringLiteral("https://github.com/davegrond/DGscope/issues/new"));
    QUrlQuery query;
    query.addQueryItem(QStringLiteral("template"), QStringLiteral("bug_report.yml"));
    url.setQuery(query);
    if (QDesktopServices::openUrl(url))
        m_status->setText(label("GitHub-issue geopend. Het rapport staat op het klembord."));
    else
        m_status->setText(label("Kon de GitHub-issue niet openen."));
}
