#include "annotationpainter.h"

#include "annotations.h"
#include "textlayout.h"

#include <QPainter>
#include <QPainterPath>

namespace {

// A marker over text: multiply keeps the letters dark under the color.
constexpr qreal HighlightAlpha = 0.45;

QColor strokeColor(const Annotation &item, bool highlight)
{
    QColor color = item.color;
    if (highlight)
        color.setAlphaF(HighlightAlpha);
    return color;
}

QPainterPath polylinePath(const QVector<QPointF> &points)
{
    // Midpoint quadratic smoothing: the curve passes through the stroke's
    // ends and bends at each point's midpoint, so a scribble reads as ink
    // rather than wire.
    QPainterPath path;
    if (points.isEmpty())
        return path;
    path.moveTo(points.first());
    if (points.size() == 1)
        return path;
    for (int i = 1; i + 1 < points.size(); ++i) {
        const QPointF middle((points.at(i).x() + points.at(i + 1).x()) / 2,
                             (points.at(i).y() + points.at(i + 1).y()) / 2);
        path.quadTo(points.at(i), middle);
    }
    path.lineTo(points.last());
    return path;
}

void paintOne(QPainter &painter, const Annotation &item)
{
    switch (item.kind) {
    case Annotation::Highlight: {
        painter.save();
        painter.setCompositionMode(QPainter::CompositionMode_Multiply);
        const QColor color = strokeColor(item, true);
        if (item.points.size() == 1) {
            painter.setPen(Qt::NoPen);
            painter.setBrush(color);
            painter.drawEllipse(item.points.first(), item.width / 2, item.width / 2);
        } else {
            QPen pen(color, item.width, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
            painter.setPen(pen);
            painter.setBrush(Qt::NoBrush);
            painter.drawPath(polylinePath(item.points));
        }
        painter.restore();
        break;
    }
    case Annotation::Pen: {
        painter.save();
        const QColor color = strokeColor(item, false);
        if (item.points.size() == 1) {
            painter.setPen(Qt::NoPen);
            painter.setBrush(color);
            painter.drawEllipse(item.points.first(), item.width / 2, item.width / 2);
        } else {
            QPen pen(color, item.width, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
            painter.setPen(pen);
            painter.setBrush(Qt::NoBrush);
            painter.drawPath(polylinePath(item.points));
        }
        painter.restore();
        break;
    }
    case Annotation::Text: {
        if (!item.text.isEmpty())
            TextLayout::paint(painter, item.pos, item.text, item.size, item.color);
        break;
    }
    }
}

// Highlights first, then ink, then text, whatever order they were drawn in:
// a later highlight never grays out an earlier stroke.
bool inPass(const Annotation &item, int pass)
{
    switch (pass) {
    case 0: return item.kind == Annotation::Highlight;
    case 1: return item.kind == Annotation::Pen;
    default: return item.kind == Annotation::Text;
    }
}

}

namespace AnnotationPainter {

void paint(QPainter *painter, const QList<Annotation> &items)
{
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    for (int pass = 0; pass < 3; ++pass)
        for (const Annotation &item : items)
            if (inPass(item, pass))
                paintOne(*painter, item);
    painter->restore();
}

}
