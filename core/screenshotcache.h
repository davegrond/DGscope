#pragma once

#include <QByteArray>
#include <QMutex>
#include <QMutexLocker>

// Newest screenshot of the scope view and of the whole window, written by the
// UI thread and read by the MCP tool and the REST endpoint. A cache keeps the
// request path free of cross-thread waits: an MCP call already blocks the UI
// thread while the hub answers, so it must never wait for a grab.
class ScreenshotCache {
public:
    void set(const QByteArray &viewPng, const QByteArray &windowPng)
    {
        QMutexLocker lock(&m_mutex);
        m_view = viewPng;
        m_window = windowPng;
    }

    QByteArray get(bool full) const
    {
        QMutexLocker lock(&m_mutex);
        return full ? m_window : m_view;
    }

    void clear()
    {
        QMutexLocker lock(&m_mutex);
        m_view.clear();
        m_window.clear();
    }

private:
    mutable QMutex m_mutex;
    QByteArray m_view;
    QByteArray m_window;
};
