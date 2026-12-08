#pragma once

#include <QColor>
#include <QImage>
#include <QVector>

#include <algorithm>
#include <cmath>

// Rolling history of spectra for the waterfall under the spectrum plot. Each
// push turns one spectrum into a row of intensities; the newest row is drawn
// at the bottom, so the picture scrolls upward like a paper strip.
namespace waterfall {

class History {
public:
    History(int rows = 140, int columns = 480) { setSize(rows, columns); }

    void setSize(int rows, int columns)
    {
        m_rows = std::max(1, rows);
        m_columns = std::max(1, columns);
        m_cells.assign(m_rows * m_columns, 0);
        m_count = 0;
        m_next = 0;
    }

    void clear()
    {
        std::fill(m_cells.begin(), m_cells.end(), 0);
        m_count = 0;
        m_next = 0;
    }

    bool isEmpty() const { return m_count == 0; }
    int rows() const { return m_rows; }
    int columns() const { return m_columns; }
    int count() const { return m_count; }

    // db holds the spectrum magnitudes between minDb and maxDb. Bins are
    // grouped per column and the strongest one wins, which keeps narrow
    // carriers visible when the picture is wider than the FFT.
    void push(const QVector<double> &db, double minDb, double maxDb)
    {
        const int n = db.size();
        if (n < 2 || !(maxDb > minDb))
            return;
        quint8 *row = m_cells.data() + m_next * m_columns;
        for (int c = 0; c < m_columns; ++c) {
            const int first = c * n / m_columns;
            const int last = std::max(first + 1, (c + 1) * n / m_columns);
            double strongest = -1e300;
            for (int i = first; i < last && i < n; ++i)
                strongest = std::max(strongest, db.at(i));
            const double level = (strongest - minDb) / (maxDb - minDb);
            row[c] = quint8(std::lround(std::clamp(level, 0.0, 1.0) * 255.0));
        }
        m_next = (m_next + 1) % m_rows;
        m_count = std::min(m_rows, m_count + 1);
    }

    // age 0 is the newest row.
    quint8 at(int age, int column) const
    {
        if (age < 0 || age >= m_count || column < 0 || column >= m_columns)
            return 0;
        const int row = (m_next - 1 - age + m_rows * 2) % m_rows;
        return m_cells.at(row * m_columns + column);
    }

    QImage image(const QColor &low, const QColor &high) const
    {
        QImage picture(m_columns, m_rows, QImage::Format_RGB32);
        picture.fill(low);
        const double gamma = 0.75;
        for (int y = 0; y < m_rows; ++y) {
            const int age = m_rows - 1 - y;
            for (int x = 0; x < m_columns; ++x) {
                const double t = std::pow(at(age, x) / 255.0, gamma);
                const QColor colour = QColor::fromRgbF(
                    low.redF() + (high.redF() - low.redF()) * t,
                    low.greenF() + (high.greenF() - low.greenF()) * t,
                    low.blueF() + (high.blueF() - low.blueF()) * t);
                picture.setPixelColor(x, y, colour);
            }
        }
        return picture;
    }

private:
    int m_rows = 0;
    int m_columns = 0;
    int m_count = 0;
    int m_next = 0;
    QVector<quint8> m_cells;
};

} // namespace waterfall
