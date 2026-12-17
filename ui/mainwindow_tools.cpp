#include "mainwindow.h"
#include "dmmpanel.h"
#include "measbar.h"
#include "scopeicons.h"
#include "toolset.h"

#include <QAction>
#include <QLineEdit>
#include <QMenu>
#include <cmath>

void MainWindow::prepareToolPage(QWidget *page)
{
    const auto measureIcon = scopeIcon({{{1,8},{4,8},{6,2},{9,14},{11,8},{15,8}}});
    for (auto *edit : page->findChildren<QLineEdit *>()) {
        if (ToolUnit::fromField(edit->accessibleName()).base.isEmpty())
            continue;
        auto *action = edit->addAction(measureIcon, QLineEdit::TrailingPosition);
        action->setObjectName("toolMeasure");
        action->setText(tr("Meetwaarde overnemen"));
        action->setToolTip(tr("Meetwaarde overnemen van de fysieke multimeter of oscilloscoop"));
        connect(action, &QAction::triggered, this, [this, edit] {
            const auto unit = ToolUnit::fromField(edit->accessibleName());
            auto *menu = new QMenu(edit);
            menu->setAttribute(Qt::WA_DeleteOnClose);
            menu->addSection(tr("Meting voor %1").arg(edit->accessibleName()));
            int choices = 0;
            auto offer = [&](const QString &source, double value) {
                if (!std::isfinite(value / unit.factor))
                    return;
                const auto number = QString::number(value / unit.factor, 'g', 9);
                const auto description = source + "   " + number + " " + unit.text;
                auto *choice = menu->addAction(description);
                connect(choice, &QAction::triggered, edit, [edit, number, description] {
                    edit->setText(number);
                    edit->setToolTip(description);
                });
                ++choices;
            };
            const bool physical = m_online && !m_virtual && !m_virtualPending && m_modeWant.isEmpty();
            if (physical && m_meterMode == "DMM") {
                QString base, label;
                double value = 0;
                if (m_dmm->toolReading(base, value, label) && base == unit.base)
                    offer(tr("Multimeter · %1").arg(label), value);
            }
            if (physical && m_meterMode == "SCOP") {
                for (int c = 0; c < 2; ++c) {
                    const auto res = m_meas->toolReading(c);
                    if (res.clipHigh || res.clipLow)
                        continue;
                    for (auto k : {meas::Mean, meas::Vpp, meas::Rms, meas::AcRms,
                                   meas::Min, meas::Max, meas::Freq, meas::Duty}) {
                        if (!res.has(k))
                            continue;
                        const bool fits = unit.base == QString::fromLatin1(meas::unit(k))
                            || (unit.base == "Vpp" && k == meas::Vpp)
                            || (unit.base == "Vrms" && k == meas::Rms);
                        if (fits)
                            offer(tr("Scope CH%1 · %2").arg(c+1).arg(QString::fromLatin1(meas::tag(k))),
                                  res.v[k]);
                    }
                }
            }
            if (!choices)
                menu->addAction(!physical ? tr("Sluit een fysieke meter aan.")
                    : tr("Kies eerst een passende meting op de multimeter of scope en open de tool opnieuw."))
                    ->setEnabled(false);
            menu->popup(edit->mapToGlobal(edit->rect().bottomLeft()));
        });
        connect(edit, &QLineEdit::textEdited, edit, [edit] { edit->setToolTip({}); });
    }
}
