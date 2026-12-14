#pragma once

#include <QColor>
#include <QFont>
#include <QMargins>
#include <QString>

class QIcon;
class QLabel;
class QPainter;
class QRect;
class QWidget;

namespace theme {

enum class Mode { Standard, Black, White, Navy, DarkGray, Forest, Purple, WarmLight, DarkMode,
                  Night, Amber, Green, Ocean, Mono, Oled, Plum, Ember, Count };
QIcon previewIcon(Mode mode);
Mode fromId(const QString &id, Mode fallback = Mode::Standard);
inline constexpr int kScopeReadoutPixels = 17;
inline constexpr int kScopeDisplayWidth = 92;
inline constexpr int kScopeDisplayHeight = 23;
inline constexpr QMargins kScopeCardMargins(8, 6, 8, 6);
inline constexpr int kScopeCardSpacing = 5;
inline constexpr int kScopeControlLabelWidth = 42;
inline constexpr int kScopeButtonWidth = 34;
inline constexpr int kScopeButtonHeight = 28;
inline constexpr int kScopeButtonIconSize = 15;
inline constexpr int kScopeButtonGroupGap = 2; // between the buttons of one group
inline constexpr int kScopeDisplayGap = 8;     // between a display and a button group
inline constexpr int kScopePanelGap = 4;
inline constexpr int kBottomPanelHeight = 224;
inline constexpr int kBottomPanelSideMargin = 8;
inline constexpr int kBottomPanelVerticalMargin = 6;
inline constexpr int kBottomPanelSpacing = 6;
inline constexpr int kBottomPanelControlHeight = 26;
inline constexpr int kFunctionPanelMinimumHeight = 150;
inline constexpr int kFunctionPanelMargin = 10;
inline constexpr int kFunctionPanelSpacing = 7;
inline constexpr int kFunctionControlHeight = 26;
inline constexpr int kPlotLabelGap = 6;
inline constexpr char kInstrumentPlotGrid[] = "#243449";
inline constexpr char kScopePlotBackground[] = "#060d1b";
inline constexpr char kInstrumentPlotFrame[] = "#3b506e";
void drawInstrumentPlotBackground(QPainter &painter, const QRect &rect);
QFont sansFont();      // IBM Plex Sans -> Segoe UI
QFont monoFont();      // IBM Plex Mono -> Cascadia Mono -> Consolas
QString monoFamily();
QString segmentFamily();
QString stylesheet();
Mode selected();
Mode saved();
void apply(Mode mode);
QColor color(const QColor &original);
inline QColor color(const char *original) { return color(QColor(QString::fromLatin1(original))); }
inline QColor color(int r, int g, int b, int a = 255) { return color(QColor(r, g, b, a)); }
QColor channel(int index);
QColor channel(int index, const QColor &original);
inline QColor channel(int index, const char *original) { return channel(index, QColor(QString::fromLatin1(original))); }
QString channelToken(int index);
void setChannelColor(int index, const QColor &choice);
void resetChannelColors();
void setRichText(QLabel *label, const QString &text);
void setInlineStyle(QWidget *widget, const QString &style);
void refreshInline(QWidget *window);
QString recolor(const QString &source);

} // namespace theme
