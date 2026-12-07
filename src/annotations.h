#pragma once

#include <QColor>
#include <QPointF>
#include <QString>
#include <QVector>

// One mark on one page, in PDF points (1/72 inch) from the displayed page's
// top-left — the same units the saved file paints in. Pen and highlight hold
// a polyline; text holds its top-left corner.
struct Annotation {
    enum Kind { Pen = 0, Highlight = 1, Text = 2 };

    Kind kind = Pen;
    int id = 0;
    int page = 0;
    QColor color;
    qreal width = 0;         // stroke width for pen and highlight
    qreal size = 0;          // font size for text
    QPointF pos;             // top-left corner for text
    QString text;            // text content, '\n' separated
    QVector<QPointF> points; // polyline for pen and highlight
};

inline bool operator==(const Annotation &a, const Annotation &b)
{
    return a.kind == b.kind && a.id == b.id && a.page == b.page && a.color == b.color
        && a.width == b.width && a.size == b.size && a.pos == b.pos && a.text == b.text
        && a.points == b.points;
}
