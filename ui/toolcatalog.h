#pragma once

#include <QList>
#include <QStringList>

enum class ToolDiagramKind;

namespace toolcatalog {
struct Input {
    QString name;
    QString initial;
    bool allowZero = false;
};
using Values = QList<double>;
struct Calculator {
    QString title, formula;
    QList<Input> fields;
    QStringList outputs, units;
    Values (*solve)(const Values &);
    QString emptyMessage = {};
    QString help = {};
    QString (*note)(const Values &) = nullptr;
};

// Keep the menu order, calculator and schematic together.
struct BenchTool {
    ToolDiagramKind diagram;
    Calculator spec;
};

QList<Calculator> basicCalculators();
QList<Calculator> circuitCalculators();
QList<Calculator> measurementCalculators();
QList<BenchTool> benchTools();
} // namespace toolcatalog
