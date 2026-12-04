#pragma once

#include <QComboBox>
#include <QCoreApplication>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTimer>

#include <functional>
#include <utility>

class MeterControls : public QWidget {
public:
    using Request = std::function<void(int, const QString &)>;
    using Write = std::function<void(const QString &)>;

    MeterControls(int firstTag, int lastTag, Request request, Write write, QWidget *parent)
        : QWidget(parent), m_firstTag(firstTag), m_lastTag(lastTag), m_nextTag(firstTag),
          m_request(std::move(request)), m_write(std::move(write))
    {
        auto *row = new QHBoxLayout(this);
        row->setContentsMargins(0, 0, 0, 0);
        m_group = new QComboBox(this);
        m_field = new QComboBox(this);
        m_value = new QComboBox(this);
        m_group->setAccessibleName(label("Menu"));
        m_field->setAccessibleName(label("Instelling"));
        m_value->setAccessibleName(label("Waarde"));
        m_reload = new QPushButton(label("Vernieuwen"), this);
        m_apply = new QPushButton(label("Toepassen"), this);
        m_apply->setProperty("mainAction", true);
        m_status = new QLabel(this);
        m_status->setTextFormat(Qt::PlainText);
        m_status->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
        row->addWidget(m_group);
        row->addWidget(m_field, 1);
        row->addWidget(m_value, 1);
        row->addWidget(m_reload);
        row->addWidget(m_apply);
        row->addWidget(m_status, 1);
        connect(m_group, QOverload<int>::of(&QComboBox::activated), this, [this] { selectGroup(); });
        connect(m_field, QOverload<int>::of(&QComboBox::activated), this, [this] { reload(); });
        connect(m_reload, &QPushButton::clicked, this, [this] { reload(); });
        connect(m_apply, &QPushButton::clicked, this, [this] {
            if (!m_active || !m_apply->isEnabled())
                return;
            bool valid = false;
            const int value = m_choice ? m_value->currentIndex() : m_value->currentText().toInt(&valid);
            if ((m_choice && value < 0) || (!m_choice && !valid)) {
                status(label("Kies een geldige waarde."));
                return;
            }
            m_expected = value;
            m_verifying = true;
            m_write(command() + QLatin1Char(',') + QString::number(value));
            send(false);
        });
        m_timeout.setSingleShot(true);
        connect(&m_timeout, &QTimer::timeout, this, [this] {
            m_tag = -1;
            m_verifying = false;
            m_value->setEnabled(false);
            m_apply->setEnabled(false);
            status(label("Geen antwoord van de meter."));
        });
        setActive(false);
    }

    void addGroup(const QString &name, const char *command,
                  std::initializer_list<std::pair<const char *, const char *>> fields)
    {
        QVariantList rows;
        for (const auto &field : fields)
            rows.append(QVariant(QStringList{label(field.first), QString::fromLatin1(field.second)}));
        m_group->addItem(name, rows);
        m_group->setItemData(m_group->count() - 1, QString::fromLatin1(command), Qt::UserRole + 1);
        m_group->setVisible(m_group->count() > 1);
        if (m_group->count() == 1)
            selectGroup();
    }

    void setActive(bool on)
    {
        if (on == m_active && on)
            return;
        m_active = on;
        m_group->setEnabled(on);
        m_field->setEnabled(on);
        m_reload->setEnabled(on);
        if (on) {
            reload();
        } else {
            m_tag = -1;
            m_timeout.stop();
            m_verifying = false;
            m_value->setEnabled(false);
            m_apply->setEnabled(false);
        }
    }

    void reload()
    {
        m_verifying = false;
        m_options.clear();
        m_value->clear();
        if (m_active && m_field->currentIndex() >= 0)
            send(false);
    }

    void onReply(int tag, const QString &answer)
    {
        if (tag != m_tag || !m_active)
            return;
        m_tag = -1;
        m_timeout.stop();
        if (m_readingOptions) {
            const QStringList page = split(answer);
            bool totalOk = false, countOk = false;
            const int total = page.value(0).toInt(&totalOk);
            const int count = page.value(1).toInt(&countOk);
            if (!totalOk || !countOk || count <= 0 || count != page.size() - 2
                || total > 2048 || m_options.size() + count > total) {
                status(label("Keuzes zijn niet beschikbaar."));
                return;
            }
            m_options.append(page.mid(2));
            if (m_options.size() < total) {
                send(true);
                return;
            }
        } else {
            const QStringList value = split(answer);
            bool valid = false;
            const int reported = value.value(0).toInt(&valid);
            if (!valid) {
                status(label("Instelling niet beschikbaar op de meter."));
                m_verifying = false;
                return;
            }
            m_reported = reported;
            m_choice = value.size() == 2;
            if (!m_verifying && m_choice) {
                send(true);
                return;
            }
        }
        m_value->setEditable(!m_choice);
        m_value->clear();
        if (m_choice) {
            m_value->addItems(m_options);
            m_value->setCurrentIndex(m_reported);
        } else {
            m_value->setEditText(QString::number(m_reported));
        }
        m_value->setEnabled(true);
        m_apply->setEnabled(true);
        status(m_verifying ? (m_reported == m_expected ? label("Bevestigd") : label("Wijziging niet bevestigd."))
                           : QString());
        m_verifying = false;
    }

private:
    static QString label(const char *text) { return QCoreApplication::translate("MeterControls", text); }

public:
    static QStringList split(const QString &answer)
    {
        QStringList fields;
        QString field;
        bool quoted = false;
        for (int i = 0; i < answer.size(); ++i) {
            const QChar c = answer.at(i);
            if (c == QLatin1Char('"')) {
                if (quoted && i + 1 < answer.size() && answer.at(i + 1) == c) {
                    field += c;
                    ++i;
                } else {
                    quoted = !quoted;
                }
            } else if (c == QLatin1Char(',') && !quoted) {
                fields += field;
                field.clear();
            } else {
                field += c;
            }
        }
        if (quoted)
            return {};
        fields += field.trimmed();
        return fields;
    }

private:
    QString command() const
    {
        return m_group->currentData(Qt::UserRole + 1).toString() + QLatin1Char(' ') + m_field->currentData().toString();
    }

    void selectGroup()
    {
        m_field->clear();
        for (const auto &item : m_group->currentData().toList()) {
            const auto field = item.toStringList();
            m_field->addItem(field.at(0), field.at(1));
        }
        reload();
    }

    void status(const QString &text)
    {
        m_status->setText(text);
        m_status->setToolTip(text);
    }

    void send(bool options)
    {
        m_readingOptions = options;
        m_value->setEnabled(false);
        m_apply->setEnabled(false);
        status(label("Bezig…"));
        const QString request = options
            ? m_group->currentData(Qt::UserRole + 1).toString() + QStringLiteral(":OPT? ")
                + m_field->currentData().toString() + QLatin1Char(',') + QString::number(m_options.size())
            : m_group->currentData(Qt::UserRole + 1).toString() + QStringLiteral("? ") + m_field->currentData().toString();
        m_tag = m_nextTag;
        m_nextTag = m_nextTag == m_lastTag ? m_firstTag : m_nextTag + 1;
        m_timeout.start(4000);
        m_request(m_tag, request);
    }

    int m_firstTag, m_lastTag, m_nextTag;
    int m_tag = -1, m_expected = 0, m_reported = 0;
    bool m_active = false, m_verifying = false, m_readingOptions = false, m_choice = false;
    QStringList m_options;
    Request m_request;
    Write m_write;
    QTimer m_timeout;
    QComboBox *m_group, *m_field, *m_value;
    QPushButton *m_reload, *m_apply;
    QLabel *m_status;
};
