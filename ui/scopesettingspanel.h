#pragma once

#include "metercontrols.h"
#include "theme.h"

#include <QFrame>
#include <QIntValidator>
#include <QQueue>
#include <QVBoxLayout>

#include <limits>

class ScopeSettingsPanel : public QWidget {
public:
    static constexpr int FirstTag = 70;
    static constexpr int LastTag = 79;

    ScopeSettingsPanel(MeterControls::Request request, MeterControls::Write write, QWidget *parent,
                       int firstTag = FirstTag, int lastTag = LastTag)
        : QWidget(parent), m_request(std::move(request)), m_write(std::move(write)),
          m_firstTag(firstTag), m_lastTag(lastTag), m_nextTag(firstTag)
    {
        auto *body = new QVBoxLayout(this);
        body->setContentsMargins(0, 0, 0, 0);
        body->setSpacing(8);
        auto *header = new QHBoxLayout;
        m_status = new QLabel(this);
        m_status->setTextFormat(Qt::PlainText);
        m_refresh = new QPushButton(label("Vernieuwen"), this);
        m_refresh->setObjectName(QStringLiteral("scopeSettingsRefresh"));
        header->addWidget(m_status, 1);
        header->addWidget(m_refresh);
        body->addLayout(header);
        auto *columns = new QHBoxLayout;
        columns->setSpacing(8);
        for (auto *&column : m_column) {
            column = new QVBoxLayout;
            column->setSpacing(8);
            column->addStretch();
            columns->addLayout(column, 1);
        }
        body->addLayout(columns);
        m_timeout.setSingleShot(true);
        connect(m_refresh, &QPushButton::clicked, this, [this] { reload(); });
        connect(&m_timeout, &QTimer::timeout, this, [this] {
            const int index = m_current;
            const auto operation = m_operation;
            m_current = m_tag = -1;
            if (operation != Read) {
                m_rows[index].pending = false;
                updateRow(m_rows[index]);
            }
            m_status->setText(label("Geen antwoord van de meter."));
            // Give control back after a communication failure instead of timing out once per row.
            m_nextRead = m_rows.size();
            advance();
        });
        m_refresh->setEnabled(false);
    }

    void addGroup(int column, const QString &name, const char *menu,
                  std::initializer_list<std::pair<const char *, const char *>> fields)
    {
        auto *card = new QFrame(this);
        card->setObjectName(QStringLiteral("scopeSettingGroup"));
        auto *rows = new QVBoxLayout(card);
        rows->setContentsMargins(7, 6, 7, 6);
        rows->setSpacing(3);
        auto *heading = new QLabel(name, card);
        heading->setProperty("cls", QStringLiteral("cardTitle"));
        rows->addWidget(heading);
        for (const auto &field : fields) {
            const int index = m_rows.size();
            Row row;
            row.menu = QString::fromLatin1(menu);
            row.key = QString::fromLatin1(field.second);
            row.name = label(field.first);
            row.writable = row.key != QLatin1String("RATE");
            auto *line = new QHBoxLayout;
            line->setSpacing(3);
            auto *caption = new QLabel(row.name, card);
            caption->setObjectName(QStringLiteral("scopeSettingLabel"));
            caption->setWordWrap(true);
            caption->setMinimumHeight(32);
            caption->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
            caption->setToolTip(row.name);
            line->addWidget(caption, 1);
            row.down = button(QStringLiteral("‹"), label("Vorige waarde"), row.name, card);
            row.up = button(QStringLiteral("›"), label("Volgende waarde"), row.name, card);
            row.value = new QLineEdit(card);
            row.value->setObjectName(row.menu + QLatin1Char(' ') + row.key);
            row.value->setAccessibleName(row.name);
            row.value->setPlaceholderText(QStringLiteral("—"));
            row.value->setAlignment(Qt::AlignCenter);
            row.value->setFixedSize(106, 23);
            row.value->setValidator(new QIntValidator(std::numeric_limits<int>::min(),
                                                       std::numeric_limits<int>::max(), row.value));
            row.value->setReadOnly(true);
            row.value->setEnabled(false);
            line->addWidget(row.down);
            line->addWidget(row.value);
            line->addWidget(row.up);
            rows->addLayout(line);
            m_rows.append(row);
            connect(row.down, &QPushButton::clicked, this, [this, index] { step(index, -1); });
            connect(row.up, &QPushButton::clicked, this, [this, index] { step(index, 1); });
            connect(row.value, &QLineEdit::returnPressed, this, [this, index] {
                const auto &row = m_rows.at(index);
                bool ok = false;
                const int value = row.value->text().toInt(&ok);
                if (ok && !row.choice)
                    queueChange(index, value);
            });
        }
        m_column[column]->insertWidget(m_column[column]->count() - 1, card);
    }

    void setActive(bool on)
    {
        if (m_active == on)
            return;
        m_active = on;
        if (on) {
            reload();
            return;
        }
        m_timeout.stop();
        m_current = m_tag = -1;
        m_queue.clear();
        m_status->clear();
        m_refresh->setEnabled(false);
        for (auto &row : m_rows) {
            row.available = row.pending = false;
            updateRow(row);
        }
    }

    void onReply(int tag, const QString &answer)
    {
        if (!m_active || tag != m_tag || m_current < 0)
            return;
        m_timeout.stop();
        const int index = m_current;
        auto &row = m_rows[index];
        m_current = m_tag = -1;
        const auto fields = MeterControls::split(answer);
        if (m_operation == Options) {
            bool ok = false;
            const int count = fields.value(0).toInt(&ok);
            if (ok && m_target >= 0 && m_target < count) {
                write(index);
                return;
            }
            row.pending = false;
            updateRow(row);
            m_status->setText(label("Geen volgende waarde beschikbaar."));
        } else {
            bool ok = false;
            const int value = fields.value(0).toInt(&ok);
            const bool verification = m_operation == Verify;
            row.info = fields.size() == 1 && answer.trimmed().startsWith(QLatin1Char('"'));
            row.available = ok || row.info;
            row.choice = ok && fields.size() == 2;
            row.number = value;
            row.text = row.info ? fields.at(0) : row.choice ? fields.at(1) : QString::number(value);
            row.pending = false;
            updateRow(row);
            if (verification)
                m_status->setText(ok && value == m_target ? label("Bevestigd") : label("Wijziging niet bevestigd."));
        }
        advance();
    }

private:
    enum Operation { Read, Options, Verify };
    struct Row {
        QString menu, key, name, text;
        QLineEdit *value = nullptr;
        QPushButton *down = nullptr, *up = nullptr;
        int number = 0;
        bool available = false, writable = true, choice = false, info = false, pending = false;
    };
    struct Change { int index, value; };

    static QString label(const char *text) { return QCoreApplication::translate("ScopeSettingsPanel", text); }

    static QPushButton *button(const QString &text, const QString &action, const QString &setting, QWidget *parent)
    {
        auto *key = new QPushButton(text, parent);
        key->setProperty("instrumentStep", true);
        key->setFixedSize(20, 23);
        key->setToolTip(setting + QStringLiteral(" · ") + action);
        key->setAccessibleName(key->toolTip());
        key->setEnabled(false);
        return key;
    }

    void reload()
    {
        m_nextRead = 0;
        for (auto &row : m_rows) {
            row.available = false;
            updateRow(row);
        }
        m_status->setText(label("Instellingen uitlezen…"));
        m_refresh->setEnabled(false);
        advance();
    }

    void updateRow(Row &row)
    {
        const bool editable = m_active && row.available && row.writable && !row.info && !row.pending;
        const auto text = row.choice ? label(row.text.toUtf8().constData()) : row.text;
        row.value->setText(row.available ? text : QString());
        row.value->setReadOnly(!editable || row.choice);
        row.value->setEnabled(row.available);
        row.value->setToolTip(!row.available ? label("Instelling niet beschikbaar op de meter.")
                            : editable && !row.choice ? label("Typ een waarde en druk op Enter.") : text);
        row.down->setEnabled(editable && (!row.choice || row.number > 0));
        row.up->setEnabled(editable);
    }

    void step(int index, int direction)
    {
        const qint64 next = qint64(m_rows.at(index).number) + direction;
        if (next >= std::numeric_limits<int>::min() && next <= std::numeric_limits<int>::max())
            queueChange(index, int(next));
    }

    void queueChange(int index, int value)
    {
        auto &row = m_rows[index];
        if (!m_active || !row.available || !row.writable || row.info || row.pending || value == row.number)
            return;
        row.pending = true;
        updateRow(row);
        m_refresh->setEnabled(false);
        m_queue.enqueue({index, value});
        advance();
    }

    void advance()
    {
        if (!m_active || m_current >= 0)
            return;
        if (!m_queue.isEmpty()) {
            const auto change = m_queue.dequeue();
            m_target = change.value;
            m_status->setText(label("Bezig…"));
            if (m_rows.at(change.index).choice)
                send(change.index, Options);
            else
                write(change.index);
        } else if (m_nextRead < m_rows.size()) {
            send(m_nextRead++, Read);
        } else {
            if (m_status->text() == label("Instellingen uitlezen…"))
                m_status->clear();
            m_refresh->setEnabled(true);
        }
    }

    void write(int index)
    {
        const auto &row = m_rows.at(index);
        m_write(row.menu + QLatin1Char(' ') + row.key + QLatin1Char(',') + QString::number(m_target));
        send(index, Verify);
    }

    void send(int index, Operation operation)
    {
        const auto &row = m_rows.at(index);
        const QString request = row.menu + (operation == Options ? QStringLiteral(":OPT? ") : QStringLiteral("? "))
                                + row.key;
        m_current = index;
        m_operation = operation;
        m_tag = m_nextTag;
        m_nextTag = m_nextTag == m_lastTag ? m_firstTag : m_nextTag + 1;
        m_timeout.start(3500);
        m_request(m_tag, request);
    }

    MeterControls::Request m_request;
    MeterControls::Write m_write;
    QVBoxLayout *m_column[3]{};
    QLabel *m_status;
    QPushButton *m_refresh;
    QTimer m_timeout;
    QList<Row> m_rows;
    QQueue<Change> m_queue;
    Operation m_operation = Read;
    int m_nextRead = 0, m_current = -1, m_tag = -1, m_target = 0;
    const int m_firstTag, m_lastTag;
    int m_nextTag;
    bool m_active = false;
};
