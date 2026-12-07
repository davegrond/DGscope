#pragma once

#include <QJsonObject>
#include <QVector>
#include <QWidget>

class QLabel;
class QPushButton;
class MeterThemePreview;

class MeterThemeEditor final : public QWidget {
public:
    explicit MeterThemeEditor(QWidget *parent);

private:
    void chooseFile();
    void fetchCurrent();
    void writeToMeter();
    void restoreBuiltinTheme();
    void restorePreviousTheme();
    void saveFile();
    bool restore(const QString &root, bool builtin, const QString &success);
    QString chooseRecoveryRoot(const QString &title);
    bool loadTheme(const QString &path);
    bool loadRecoveryTheme(const QString &root);
    bool replaceTheme(const QJsonObject &next, const QString &message);
    bool saveTheme(const QString &path);
    void applyPreset(int preset);
    void chooseColor(int index);
    void refresh();
    void markChanged();

    QJsonObject m_document;
    QVector<QPushButton *> m_swatches;
    QLabel *m_status = nullptr;
    MeterThemePreview *m_preview = nullptr;
    bool m_dirty = false;
};
