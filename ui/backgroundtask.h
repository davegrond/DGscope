#pragma once

#include <QFutureWatcher>
#include <QPromise>
#include <QThreadPool>
#include <memory>
#include <utility>

// Work owns its input, never a widget. Completion runs on the owner's thread.
// Destroying the owner cancels pending work without blocking the GUI.
template<class T, class Work, class Done>
QFutureWatcher<T> *runBackgroundTask(QObject *owner, Work work, Done done)
{
    auto *watcher = new QFutureWatcher<T>(owner);
    auto promise = std::make_shared<QPromise<T>>();
    promise->start();
    watcher->setFuture(promise->future());
    QObject::connect(watcher, &QObject::destroyed, [future = promise->future()]() mutable {
        if (!future.isFinished())
            future.cancel();
    });
    QObject::connect(watcher, &QFutureWatcher<T>::finished, owner, [watcher, done = std::move(done)] {
        watcher->deleteLater();
        done(watcher);
    });
    QThreadPool::globalInstance()->start([promise, work = std::move(work)]() mutable {
        if (!promise->isCanceled())
            promise->addResult(work(*promise));
        promise->finish();
    });
    return watcher;
}
