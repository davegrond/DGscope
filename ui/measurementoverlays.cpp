#include "measurementoverlays.h"

#include "controldock.h"
#include "core/framepump.h"
#include "settle.h"
#include "waveview.h"
#include <QCoreApplication>
#include <cmath>

void MeasurementOverlays::updateLogicLevels(const WaveFrame &frame)
{
    WaveView::LogicBadges badges;
    badges.active = true;
    for (int c = 0; c < 2; ++c) {
        const ChannelFrame &ch = frame.ch[c];
        if (!ch.valid || ch.v.size() < 32 || !(ch.xinc > 0.0)) {
            m_logicShown[c] = logiclevel::State::Unknown;
            m_logicCandidate[c] = logiclevel::State::Unknown;
            m_logicFrames[c] = 0;
            continue;
        }

        const logiclevel::Result r = logiclevel::classify(ch.v, ch.xinc);
        m_logicShown[c] = settle(m_logicShown[c], r.state, m_logicCandidate[c],
                                 m_logicFrames[c], logiclevel::State::Unknown);

        // While a new verdict settles, do not label plateaus this frame does
        // not have: the old 1/0 would sit on an analog or floating trace.
        if (r.state != m_logicShown[c])
            continue;

        using Place = WaveView::LogicMark::Place;
        const double centre = ch.xorig + 0.5 * (ch.v.size() - 1) * ch.xinc;
        const auto add = [&](double t, double volts, const QString &text, Place place,
                             bool plateau = false) {
            WaveView::LogicMark mark;
            mark.t = t;
            mark.volts = volts;
            mark.channel = c;
            mark.text = text;
            mark.place = place;
            mark.plateau = plateau;
            badges.marks.append(mark);
        };

        // A square line gets one label per plateau: 1 at the top of every
        // high pulse and 0 at the bottom of every low one. A non-TTL square
        // keeps the same positions but marks both levels with ?.
        if ((m_logicShown[c] == logiclevel::State::Square
             || m_logicShown[c] == logiclevel::State::NotTtl)
            && !r.runs.isEmpty()) {
            for (const logiclevel::Run &run : r.runs) {
                add(ch.xorig + run.mid, run.volts,
                    logiclevel::runBadge(m_logicShown[c], run.high),
                    run.high ? Place::Above : Place::Below, true);
            }
            continue;
        }

        switch (m_logicShown[c]) {
        case logiclevel::State::Square:
            add(centre, r.high, QStringLiteral("1"), Place::Above);
            add(centre, r.low, QStringLiteral("0"), Place::Below);
            break;
        case logiclevel::State::High:
            add(centre, r.high, QStringLiteral("1"), Place::Above);
            break;
        case logiclevel::State::Low:
            add(centre, r.low, QStringLiteral("0"), Place::Below);
            break;
        case logiclevel::State::NotTtl:
        case logiclevel::State::Floating:
            // A floating line gets its ? at the height it actually sits at,
            // not pinned to the top of the plot.
            add(centre, r.mean, QStringLiteral("?"), Place::At);
            break;
        case logiclevel::State::Unknown:
            break;
        }
    }

    if (!badges.marks.isEmpty())
        m_view.setLogicBadges(badges);
    else
        m_view.clearLogicBadges();
}

void MeasurementOverlays::clearLogicLevels()
{
    for (int c = 0; c < 2; ++c) {
        m_logicShown[c] = logiclevel::State::Unknown;
        m_logicCandidate[c] = logiclevel::State::Unknown;
        m_logicFrames[c] = 0;
    }
    m_view.clearLogicBadges();
}

void MeasurementOverlays::updateRipple(const WaveFrame &frame, bool force)
{
    if (!force && m_rippleClock.isValid() && m_rippleClock.elapsed() < 180)
        return;
    m_rippleClock.restart();

    WaveView::RippleOverlay overlay;
    overlay.active = true;
    bool any = false;
    for (int c = 0; c < 2; ++c) {
        const ChannelFrame &ch = frame.ch[c];
        ripple::Result result;
        if (!ch.valid || ch.v.size() < 32 || !(ch.xinc > 0.0)) {
            result.status = ripple::Status::Unknown;
        } else {
            ripple::Limits limits;
            limits.known = ch.vdiv > 0.0;
            limits.minVolts = -4.0 * ch.vdiv - ch.offs;
            limits.maxVolts = 4.0 * ch.vdiv - ch.offs;
            limits.lsb = ch.yinc;
            result = ripple::analyze(ch.v, ch.vHi, ch.xinc, limits);
        }

        // The first verdict is immediate; a later status needs two matching
        // frames so a noisy edge cannot flicker the overlay.
        const ripple::Status status = settle(m_rippleShown[c].status, result.status,
                                             m_rippleCandidate[c], m_rippleFrames[c],
                                             ripple::Status::Unknown);
        if (status == result.status)
            m_rippleShown[c] = result; // the markers stay current while it holds

        const ripple::Result &shown = m_rippleShown[c];
        overlay.ch[c].shown = shown.status != ripple::Status::Unknown;
        overlay.ch[c].valid = shown.valid();
        overlay.ch[c].top = shown.top;
        overlay.ch[c].bottom = shown.bottom;
        any = any || overlay.ch[c].shown;
    }

    const bool two = overlay.ch[0].shown && overlay.ch[1].shown;
    const auto hertzText = [](double hz) {
        if (!(hz > 0.0) || !std::isfinite(hz))
            return QStringLiteral("--");
        if (hz >= 1.0e6)
            return QStringLiteral("%1 MHz").arg(hz / 1.0e6, 0, 'f', hz >= 1.0e7 ? 0 : 1);
        if (hz >= 1.0e3)
            return QStringLiteral("%1 kHz").arg(hz / 1.0e3, 0, 'f', hz >= 1.0e4 ? 0 : 1);
        return QStringLiteral("%1 Hz").arg(hz, 0, 'f', hz >= 100.0 ? 0 : 1);
    };
    for (int c = 0; c < 2; ++c) {
        if (!overlay.ch[c].shown)
            continue;
        const QString prefix = two ? (c == 0 ? QStringLiteral("CH1 ") : QStringLiteral("CH2 "))
                                   : QString();
        if (overlay.ch[c].valid) {
            overlay.ch[c].text = prefix + QCoreApplication::translate("MainWindow", "Rimpel %1 · %2")
                .arg(fmt::volts(m_rippleShown[c].vpp) + QStringLiteral("pp"),
                     hertzText(m_rippleShown[c].frequency));
        } else {
            overlay.ch[c].text = prefix + QStringLiteral("?");
        }
    }

    if (any)
        m_view.setRippleOverlay(overlay);
    else
        m_view.clearRippleOverlay();
}

void MeasurementOverlays::clearRipple()
{
    for (int c = 0; c < 2; ++c) {
        m_rippleShown[c] = ripple::Result{};
        m_rippleCandidate[c] = ripple::Status::Unknown;
        m_rippleFrames[c] = 0;
    }
    m_rippleClock.invalidate();
    m_view.clearRippleOverlay();
}
