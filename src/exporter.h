#pragma once

#include <QHash>
#include <QList>
#include <QSizeF>
#include <QString>

#include "annotations.h"

// Writes the annotated copy: every original page rendered at high resolution
// as the background, the marks painted over it with the same code the screen
// uses. The original file is never touched; the copy is written beside the
// target and renamed over it, so a failure never leaves a half-written file.
namespace Exporter {

struct Result {
    QString error;
};

Result save(const QString &source, const QString &target, const QHash<int, QList<Annotation>> &marks,
            const QList<QSizeF> &pageSizes);

}
