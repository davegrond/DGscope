#pragma once

#include <QHash>
#include <QSet>
#include <QStringList>

namespace scopeports {
struct List {
    QStringList names;
    QSet<QString> wireless;
    QString preferred; // last meter VID/PID in system order, even without a serial
    QHash<QString, QString> serials; // Only the meter's USB VID/PID with a nonempty serial.

    QString startup(const QString &requested) const
    {
        if (!requested.isEmpty())
            return names.contains(requested) ? requested : QString();
        if (!preferred.isEmpty())
            return preferred;
        for (auto it = names.crbegin(); it != names.crend(); ++it)
            if (!wireless.contains(*it))
                return *it;
        return names.isEmpty() ? QString() : names.last();
    }


    QString retry(const QString &known, const QString &serial, const QSet<QString> &failed) const
    {
        if (!known.isEmpty()) {
            if (serial.isEmpty())
                return names.contains(known) ? known : QString();
            // The old COM number may now belong to a different device.
            const auto matches = serials.keys(serial);
            return matches.size() == 1 ? matches.first() : QString();
        }
        QString fallback;
        for (const auto &name : names) {
            if (failed.contains(name))
                continue;
            if (!wireless.contains(name))
                return name;
            if (fallback.isEmpty())
                fallback = name;
        }
        return fallback;
    }

    void updateFailures(const List &previous, QSet<QString> &failed) const
    {
        // A replugged or replaced port deserves another first-contact probe.
        for (auto it = failed.begin(); it != failed.end();) {
            if (!names.contains(*it) || serials.value(*it) != previous.serials.value(*it))
                it = failed.erase(it);
            else
                ++it;
        }
    }
};

List enumerate();
} // namespace scopeports
