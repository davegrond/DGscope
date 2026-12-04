#pragma once

#include "metercontrols.h"

#include <QFrame>
#include <QJsonArray>
#include <QJsonDocument>
#include <QRegularExpression>
#include <QScrollArea>
#include <QVBoxLayout>

class DeviceSettingsPanel : public QWidget {
public:
    DeviceSettingsPanel(MeterControls::Request request, MeterControls::Write write, QWidget *parent)
        : QWidget(parent), m_request(std::move(request)), m_write(std::move(write))
    {
        auto *layout = new QVBoxLayout(this);
        auto *header = new QHBoxLayout;
        m_status = new QLabel(this);
        m_status->setTextFormat(Qt::PlainText);
        m_refresh = new QPushButton(label("Vernieuwen"), this);
        header->addWidget(m_status, 1);
        header->addWidget(m_refresh);
        layout->addLayout(header);
        m_scroll = new QScrollArea(this);
        m_scroll->setFrameShape(QFrame::NoFrame);
        m_scroll->setWidgetResizable(true);
        m_scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        layout->addWidget(m_scroll, 1);
        connect(m_refresh, &QPushButton::clicked, this, [this] { reload(); });
        m_timer.setSingleShot(true);
        connect(&m_timer, &QTimer::timeout, this, [this] {
            finish(label("Geen antwoord van de meter."));
        });
        setEnabled(false);
    }

    void setActive(bool active)
    {
        if (active == m_active)
            return;
        m_active = active;
        setEnabled(active);
        if (active)
            reload();
        else
            finish(QString());
    }

    void onReply(int tag, const QString &answer)
    {
        if (!m_active || tag != m_tag)
            return;
        m_timer.stop();
        m_tag = -1;
        if (m_phase == Keys || m_phase == Choices) {
            readPage(answer);
            return;
        }
        auto &row = m_rows[m_current];
        const auto value = scalar(answer);
        if (m_phase == Verify) {
            if (!value.isUndefined())
                row.current = value;
            showValue(row);
            finish(value == m_expected ? label("Bevestigd") : label("Wijziging niet bevestigd."));
        } else if (value.isString()) {
            row.current = value;
            m_items.clear();
            sendPage(Choices, quoted(row.path));
        } else {
            row.current = value;
            showValue(row);
            readNext();
        }
    }

private:
    struct Row {
        QString path;
        QLineEdit *value;
        QPushButton *previous, *next;
        QJsonValue current{QJsonValue::Undefined};
        QStringList choices;
    };

    enum Phase { Keys, Read, Choices, Verify };
    static QString label(const char *text) { return QCoreApplication::translate("DeviceSettingsPanel", text); }

    static QString quoted(QString value)
    {
        value.replace(QLatin1Char('"'), QStringLiteral("\"\""));
        return QLatin1Char('"') + value + QLatin1Char('"');
    }

    static QJsonValue scalar(const QString &answer)
    {
        const auto array = QJsonDocument::fromJson(('[' + answer + ']').toUtf8()).array();
        if (array.size() == 1 && (array.first().isBool() || array.first().isDouble() || array.first().isString()))
            return array.first();
        return QJsonValue(QJsonValue::Undefined);
    }

    void reload()
    {
        delete m_scroll->takeWidget();
        m_rows.clear();
        m_items.clear();
        m_current = -1;
        m_status->setText(label("Instellingen uitlezen…"));
        sendPage(Keys, QStringLiteral("\"\""));
    }

    void readPage(const QString &answer)
    {
        const auto fields = MeterControls::split(answer);
        bool totalOk = false, countOk = false;
        const int total = fields.value(0).toInt(&totalOk);
        const int count = fields.value(1).toInt(&countOk);
        if (!totalOk || !countOk || count < 0 || count != fields.size() - 2
            || m_items.size() + count > total || (count == 0 && m_items.size() < total) || total > 2048) {
            if (m_phase == Choices) {
                showValue(m_rows[m_current]);
                readNext();
            } else {
                finish(label("Instelling niet beschikbaar op de meter."));
            }
            return;
        }
        m_items.append(fields.mid(2));
        if (m_items.size() < total) {
            sendPage(m_phase, m_phase == Keys ? QStringLiteral("\"\"") : quoted(m_rows.at(m_current).path));
            return;
        }
        if (m_phase == Choices) {
            auto &row = m_rows[m_current];
            row.choices = m_items;
            showValue(row);
        } else {
            buildRows();
            if (m_rows.isEmpty()) {
                finish(label("Geen instellingen beschikbaar op de meter."));
                return;
            }
        }
        readNext();
    }

    void buildRows()
    {
        static const QRegularExpression key(QStringLiteral("^[a-zA-Z0-9_.]+$"));
        QStringList paths;
        for (const auto &path : std::as_const(m_items)) {
            if (key.match(path).hasMatch())
                paths.append(path);
        }
        paths.removeDuplicates();
        const int columnCount = paths.size() > 24 ? 3 : paths.size() > 12 ? 2 : 1;
        auto *content = new QWidget;
        auto *columns = new QHBoxLayout(content);
        columns->setContentsMargins(0, 0, 2, 0);
        const int perColumn = (paths.size() + columnCount - 1) / columnCount;
        int index = 0;
        for (int column = 0; column < columnCount && index < paths.size(); ++column) {
            auto *card = new QFrame(content);
            card->setObjectName(QStringLiteral("scopeSettingGroup"));
            auto *lines = new QVBoxLayout(card);
            lines->setContentsMargins(7, 6, 7, 6);
            lines->setSpacing(4);
            for (int i = 0; i < perColumn && index < paths.size(); ++i, ++index)
                addRow(paths.at(index), card, lines);
            if (columnCount == 1)
                card->setMaximumWidth(440);
            columns->addWidget(card, 1, Qt::AlignTop);
        }
        if (columnCount == 1)
            columns->addStretch(1);
        m_scroll->setWidget(content);
    }

    void addRow(const QString &path, QWidget *parent, QVBoxLayout *lines)
    {
        const QString name = path == QLatin1String("display.brightness") ? label("Schermhelderheid")
                           : path == QLatin1String("display.language") ? label("Apparaattaal") : path;
        const int index = m_rows.size();
        auto *line = new QHBoxLayout;
        line->setSpacing(4);
        auto *caption = new QLabel(name, parent);
        caption->setWordWrap(true);
        caption->setMinimumHeight(28);
        caption->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
        caption->setToolTip(path);
        line->addWidget(caption, 1);
        auto *value = new QLineEdit(parent);
        value->setObjectName(QStringLiteral("deviceSettingValue/") + path);
        value->setAccessibleName(name);
        value->setAlignment(Qt::AlignCenter);
        value->setPlaceholderText(QStringLiteral("—"));
        value->setFixedWidth(106);
        auto *previous = new QPushButton(QStringLiteral("‹"), parent);
        auto *next = new QPushButton(QStringLiteral("›"), parent);
        next->setObjectName(QStringLiteral("deviceSettingNext/") + path);
        previous->setFixedWidth(30);
        next->setFixedWidth(30);
        previous->setToolTip(label("Vorige waarde"));
        next->setToolTip(label("Volgende waarde"));
        line->addWidget(previous);
        line->addWidget(value);
        line->addWidget(next);
        lines->addLayout(line);
        m_rows.append(Row{path, value, previous, next, QJsonValue(QJsonValue::Undefined), {}});
        showValue(m_rows.last());
        connect(previous, &QPushButton::clicked, this, [this, index] { change(index, -1); });
        connect(next, &QPushButton::clicked, this, [this, index] { change(index, 1); });
        connect(value, &QLineEdit::returnPressed, this, [this, index] {
            if (m_rows.at(index).current.isDouble())
                change(index, 0);
        });
    }

    void readNext()
    {
        if (++m_current < m_rows.size()) {
            send(Read, QStringLiteral("SYST:SET? ") + quoted(m_rows.at(m_current).path));
        } else {
            finish(QString());
        }
    }

    void showValue(Row &row)
    {
        const bool available = !row.current.isUndefined();
        const bool number = row.current.isDouble();
        const bool choices = row.current.isBool() || row.choices.size() > 1;
        row.value->setEnabled(available);
        row.value->setReadOnly(!number);
        if (number)
            row.value->setText(QString::number(row.current.toDouble(), 'g', 16));
        else if (row.current.isBool())
            row.value->setText(row.current.toBool() ? label("Aan") : label("Uit"));
        else
            row.value->setText(row.current.toString());
        row.previous->setEnabled(choices);
        row.next->setEnabled(choices || number);
        row.next->setText(number ? QStringLiteral("✓") : QStringLiteral("›"));
        row.next->setToolTip(number ? label("Toepassen") : label("Volgende waarde"));
    }

    void change(int index, int step)
    {
        if (!m_active || m_tag >= 0)
            return;
        const auto &row = m_rows.at(index);
        QString argument;
        if (row.current.isDouble()) {
            m_expected = scalar(row.value->text().trimmed().replace(QLatin1Char(','), QLatin1Char('.')));
            if (!m_expected.isDouble()) {
                m_status->setText(label("Kies een geldige waarde."));
                return;
            }
            argument = QString::number(m_expected.toDouble(), 'g', 16);
        } else if (row.current.isBool()) {
            m_expected = !row.current.toBool();
            argument = m_expected.toBool() ? QStringLiteral("true") : QStringLiteral("false");
        } else {
            const auto count = row.choices.size();
            if (count < 2)
                return;
            const auto current = row.choices.indexOf(row.current.toString());
            m_expected = row.choices.at(current < 0 ? 0 : (current + step + count) % count);
            argument = quoted(m_expected.toString());
        }
        m_current = index;
        const QString path = quoted(row.path);
        m_write(QStringLiteral("SYST:SET ") + path + QLatin1Char(',') + argument);
        m_status->setText(label("Bezig…"));
        send(Verify, QStringLiteral("SYST:SET? ") + path);
    }

    void sendPage(Phase phase, const QString &path)
    {
        send(phase, QStringLiteral("SYST:SET:KEYS? %1,%2").arg(path).arg(m_items.size()));
    }

    void send(Phase phase, const QString &cmd)
    {
        m_phase = phase;
        m_tag = m_nextTag;
        m_nextTag = m_nextTag == 99 ? 90 : m_nextTag + 1;
        m_refresh->setEnabled(false);
        if (auto *content = m_scroll->widget())
            content->setEnabled(false);
        m_timer.start(4000);
        m_request(m_tag, cmd);
    }

    void finish(const QString &message)
    {
        m_timer.stop();
        m_tag = -1;
        m_status->setText(message);
        m_refresh->setEnabled(m_active);
        if (auto *content = m_scroll->widget())
            content->setEnabled(m_active);
    }

    MeterControls::Request m_request;
    MeterControls::Write m_write;
    QScrollArea *m_scroll;
    QPushButton *m_refresh;
    QLabel *m_status;
    QTimer m_timer;
    QList<Row> m_rows;
    QStringList m_items;
    QJsonValue m_expected;
    Phase m_phase = Keys;
    int m_current = -1, m_tag = -1, m_nextTag = 90;
    bool m_active = false;
};
