#pragma once

#include <QCoreApplication>
#include <QDialog>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QMouseEvent>
#include <QPushButton>
#include <QVariant>
#include <QVBoxLayout>
#include <QWindow>

inline constexpr QMargins kInstrumentMargins{12, 12, 12, 12};
inline constexpr QMargins kInstrumentCardMargins{10, 10, 10, 10};
inline constexpr int kInstrumentSpacing = 12;

class InstrumentHeader : public QFrame {
public:
    InstrumentHeader(const QString &title, const QString &name, const QString &closeText,
                     QWidget *parent, bool draggable = false)
        : QFrame(parent), m_draggable(draggable)
    {
        setObjectName(QStringLiteral("instrumentScreenHeader"));
        auto *row = new QHBoxLayout(this);
        row->setContentsMargins(14, 6, 8, 6);
        auto *caption = new QLabel(title, this);
        caption->setProperty("cls", QStringLiteral("cardTitle"));
        caption->setObjectName(name + QStringLiteral("ScreenTitle"));
        caption->setTextFormat(Qt::PlainText);
        caption->setToolTip(title);
        if (draggable) {
            caption->setAttribute(Qt::WA_TransparentForMouseEvents);
            caption->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
            caption->setWordWrap(true);
        }
        m_close = new QPushButton(closeText, this);
        m_close->setObjectName(name + QStringLiteral("ScreenClose"));
        m_close->setMinimumWidth(84);
        row->addWidget(caption, 1);
        row->addWidget(m_close);
    }

    QPushButton *closeButton() const { return m_close; }

protected:
    void mousePressEvent(QMouseEvent *event) override
    {
        if (!m_draggable || event->button() != Qt::LeftButton) {
            QFrame::mousePressEvent(event);
            return;
        }
        if (!window()->windowHandle() || !window()->windowHandle()->startSystemMove()) {
            m_dragging = true;
            m_dragOffset = screenPosition(event) - window()->frameGeometry().topLeft();
        }
        event->accept();
    }

    void mouseMoveEvent(QMouseEvent *event) override
    {
        if (m_dragging && event->buttons().testFlag(Qt::LeftButton)) {
            window()->move(screenPosition(event) - m_dragOffset);
            event->accept();
        } else {
            QFrame::mouseMoveEvent(event);
        }
    }

    void mouseReleaseEvent(QMouseEvent *event) override
    {
        m_dragging = false;
        QFrame::mouseReleaseEvent(event);
    }

private:
    static QPoint screenPosition(QMouseEvent *event)
    {
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
        return event->globalPosition().toPoint();
#else
        return event->globalPos();
#endif
    }

    QPushButton *m_close;
    const bool m_draggable;
    bool m_dragging = false;
    QPoint m_dragOffset;
};

class InstrumentDialog : public QDialog {
public:
    InstrumentDialog(const QString &title, const QString &name, QWidget *parent)
        : QDialog(parent, Qt::Dialog | Qt::FramelessWindowHint)
    {
        setObjectName(name);
        setProperty("instrumentDialog", true);
        setWindowTitle(title);

        auto *outer = new QVBoxLayout(this);
        outer->setContentsMargins(kInstrumentMargins);
        outer->setSpacing(kInstrumentSpacing);
        m_header = new InstrumentHeader(title, name, QCoreApplication::translate("InstrumentDialog", "Sluiten"), this, true);
        m_header->closeButton()->setToolTip(m_header->closeButton()->text());
        connect(m_header->closeButton(), &QPushButton::clicked, this, &QDialog::reject);
        outer->addWidget(m_header);

        auto *card = new QFrame(this);
        card->setProperty("instrumentCard", true);
        m_content = new QVBoxLayout(card);
        m_content->setContentsMargins(kInstrumentCardMargins);
        m_content->setSpacing(8);
        outer->addWidget(card, 1);
        setSizeGripEnabled(true);
    }

    QPushButton *closeButton() const { return m_header->closeButton(); }
    QVBoxLayout *contentLayout() const { return m_content; }

    // Show next to the button that opened the panel, inside the main window.
    // A button in the lower half puts the panel above itself, so the
    // measurement row keeps its values in sight.
    void showAt(QWidget *anchor)
    {
        adjustSize();
        const QPoint base = anchor->mapToGlobal(QPoint(0, 0));
        QPoint pos(base.x(), base.y() + anchor->height() + 6);
        if (QWidget *areaSource = parentWidget() ? parentWidget()->window() : nullptr) {
            const QRect area = areaSource->frameGeometry();
            if (pos.y() + height() > area.bottom() - 8)
                pos.setY(base.y() - height() - 6);
            pos.setX(qBound(area.left() + 8, pos.x(),
                            qMax(area.left() + 8, area.right() - width() - 8)));
            pos.setY(qBound(area.top() + 8, pos.y(),
                            qMax(area.top() + 8, area.bottom() - height() - 8)));
        }
        move(pos);
        show();
        raise();
        activateWindow();
    }

private:
    InstrumentHeader *m_header;
    QVBoxLayout *m_content;
};
