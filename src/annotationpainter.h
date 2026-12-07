#pragma once

#include <QList>

class QPainter;
struct Annotation;

// Paints marks in PDF points: the caller has scaled the painter so one unit
// is a point (on screen, the page's pixels per point; in the exported PDF,
// the writer's scale). One code path for both, so what you see is what you
// save.
namespace AnnotationPainter {

void paint(QPainter *painter, const QList<Annotation> &items);

}
