#include "instrumentwindow.h"
#include "instrumentchrome.h"
#include "paneldetail.h"
#include "scopeicons.h"
#include <QPaintEvent>
#include <QScreen>

namespace {
class WindowHeader final : public InstrumentHeader {
public:
    WindowHeader(QWidget *parent, const QString &prefix)
        : InstrumentHeader(parent->windowTitle(), prefix, QString(), parent, true) {}

protected:
    void mouseDoubleClickEvent(QMouseEvent *e) override
    {
        if (e->button() == Qt::LeftButton) {
            window()->isMaximized() ? window()->showNormal() : window()->showMaximized();
            e->accept();
        }
    }
};

} // namespace

InstrumentWindow::InstrumentWindow(QWidget *parent, const QString &name, const QString &prefix,
                                   const QString &caption, QSize initial)
    : QDialog(parent, Qt::Window | Qt::FramelessWindowHint | Qt::WindowSystemMenuHint
                        | Qt::WindowMinMaxButtonsHint | Qt::WindowCloseButtonHint)
{
    setObjectName(name);
    setWindowTitle(caption);
    if (parent && parent->testAttribute(Qt::WA_DontShowOnScreen))
        setAttribute(Qt::WA_DontShowOnScreen);
    setAttribute(Qt::WA_TranslucentBackground);
    setMouseTracking(true);
    contentLayout = new QVBoxLayout(this);
    contentLayout->setContentsMargins(12, 12, 12, 12);
    contentLayout->setSpacing(6);
    auto *header = new WindowHeader(this, prefix);
    contentLayout->addWidget(header);
    titleLayout = static_cast<QHBoxLayout *>(header->layout());
    auto *minimize = new QPushButton;
    minimize->setObjectName(prefix + "Minimize");
    minimize->setIcon(scopeIcon({{{3,10},{13,10}}}));
    minimize->setToolTip(tr("Minimaliseren"));
    m_maximize = new QPushButton;
    m_maximize->setObjectName(prefix + "Maximize");
    auto *closeKey = header->closeButton();
    closeKey->setIcon(scopeIcon({{{3,3},{13,13}}, {{13,3},{3,13}}}));
    closeKey->setToolTip(tr("Venster sluiten"));
    titleLayout->insertWidget(1, minimize);
    titleLayout->insertWidget(2, m_maximize);
    updateWindowButtons();
    for (auto *key : {minimize, m_maximize, closeKey}) {
        key->setFixedSize(38, 28);
        key->setAutoDefault(false);
        key->setAccessibleName(key->toolTip());
    }
    connect(minimize, &QPushButton::clicked, this, &QWidget::showMinimized);
    connect(m_maximize, &QPushButton::clicked, this, [this] {
        isMaximized() ? showNormal() : showMaximized();
    });
    connect(closeKey, &QPushButton::clicked, this, &QWidget::close);
    const auto *display = parent ? parent->screen() : screen();
    resize(initial.boundedTo(display->availableGeometry().size()));
}

void InstrumentWindow::updateWindowButtons()
{
    m_maximize->setToolTip(isMaximized() ? tr("Venster herstellen") : tr("Maximaliseren"));
    m_maximize->setAccessibleName(m_maximize->toolTip());
    m_maximize->setIcon(isMaximized()
        ? scopeIcon({{{3,6},{10,6},{10,13},{3,13},{3,6}}, {{6,6},{6,3},{13,3},{13,10},{10,10}}})
        : scopeIcon({{{3,3},{13,3},{13,13},{3,13},{3,3}}}));
}

void InstrumentWindow::paintEvent(QPaintEvent *event)
{
    panel::paintCase(this, event->rect(), !isMaximized());
}

void InstrumentWindow::changeEvent(QEvent *event)
{
    QDialog::changeEvent(event);
    if (event->type() == QEvent::WindowStateChange && m_maximize) {
        updateWindowButtons();
        update();
    }
}

Qt::Edges InstrumentWindow::resizeEdges(QPoint pos) const
{
    Qt::Edges edges;
    if (isMaximized())
        return edges;
    if (pos.x() < 11) edges |= Qt::LeftEdge;
    if (pos.x() >= width()-11) edges |= Qt::RightEdge;
    if (pos.y() < 11) edges |= Qt::TopEdge;
    if (pos.y() >= height()-11) edges |= Qt::BottomEdge;
    return edges;
}

void InstrumentWindow::mousePressEvent(QMouseEvent *event)
{
    const auto edges = resizeEdges(event->pos());
    if (event->button() == Qt::LeftButton && edges && windowHandle()
        && windowHandle()->startSystemResize(edges)) {
        event->accept();
        return;
    }
    QDialog::mousePressEvent(event);
}

void InstrumentWindow::mouseMoveEvent(QMouseEvent *event)
{
    const auto edges = resizeEdges(event->pos());
    const bool horizontal = edges & (Qt::LeftEdge | Qt::RightEdge);
    const bool vertical = edges & (Qt::TopEdge | Qt::BottomEdge);
    if (horizontal && vertical)
        setCursor(edges.testFlag(Qt::LeftEdge) == edges.testFlag(Qt::TopEdge)
                      ? Qt::SizeFDiagCursor : Qt::SizeBDiagCursor);
    else if (horizontal || vertical)
        setCursor(horizontal ? Qt::SizeHorCursor : Qt::SizeVerCursor);
    else
        unsetCursor();
    QDialog::mouseMoveEvent(event);
}
