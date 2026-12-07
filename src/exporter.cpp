#include "exporter.h"

#include "annotationpainter.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QMarginsF>
#include <QPageSize>
#include <QPdfDocument>
#include <QPdfWriter>
#include <QPainter>
#include <QTemporaryFile>
#include <algorithm>
#include <cstdio>

namespace {

QString tr(const char *text)
{
    return QCoreApplication::translate("Exporter", text);
}

// Pages are drawn three times their point size: 216 DPI, crisp on screen and
// in print without bloating every page into tens of megabytes.
constexpr int RenderScale = 3;

QPageSize pageSizeFor(const QSizeF &points)
{
    // Page sizes are rounded up to whole points (QPageSize keeps points as
    // integers); the background is drawn a hair larger, so the extra
    // fraction never shows as a white edge.
    return QPageSize(QSizeF(std::ceil(points.width()), std::ceil(points.height())), QPageSize::Point,
                     QString(), QPageSize::ExactMatch);
}

} // namespace

Exporter::Result Exporter::save(const QString &source, const QString &target,
                                const QHash<int, QList<Annotation>> &marks,
                                const QList<QSizeF> &pageSizes)
{
    if (pageSizes.isEmpty())
        return {tr("The document has no pages.")};

    const QFileInfo targetInfo(target);
    // The finished file is written beside the target and renamed over it, so
    // a failure never leaves a half-written or clobbered file behind.
    QTemporaryFile output(targetInfo.absoluteDir().filePath(QStringLiteral(".%1.XXXXXX").arg(targetInfo.fileName())));
    if (!output.open())
        return {tr("Can't write to %1.").arg(targetInfo.absolutePath())};
    output.close();

    QPdfDocument document;
    if (document.load(source) != QPdfDocument::Error::None)
        return {tr("Could not read %1 anymore.").arg(QFileInfo(source).fileName())};

    QPdfWriter writer(output.fileName());
    writer.setResolution(72 * RenderScale);
    writer.setPageMargins(QMarginsF(0, 0, 0, 0));
    writer.setPageSize(pageSizeFor(pageSizes.first()));
    writer.setCreator(QStringLiteral("Jot"));
    writer.setTitle(targetInfo.fileName());

    QPainter painter(&writer);
    if (!painter.isActive())
        return {tr("Could not write the annotated copy.")};
    painter.setRenderHint(QPainter::LosslessImageRendering);

    for (int page = 0; page < pageSizes.size(); ++page) {
        const QSizeF points = pageSizes.at(page);
        if (page > 0) {
            writer.setPageSize(pageSizeFor(points));
            if (!writer.newPage())
                return {tr("Could not write the annotated copy.")};
        }

        // Painter units are 1/(72·3) inch; scaling by 3 makes one unit a PDF
        // point, the same space the marks were drawn in.
        const int pixelWidth = qMax(1, qRound(points.width() * RenderScale));
        const int pixelHeight = qMax(1, qRound(points.height() * RenderScale));
        const QImage background = document.render(page, QSize(pixelWidth, pixelHeight));

        painter.save();
        painter.scale(RenderScale, RenderScale);
        // PDF pages have no background of their own, and the rendered page is
        // transparent where nothing was painted; white goes down first, like
        // every viewer shows it.
        painter.fillRect(QRectF(0, 0, points.width() + 0.5, points.height() + 0.5), Qt::white);
        painter.drawImage(QRectF(0, 0, points.width() + 0.5, points.height() + 0.5), background);
        AnnotationPainter::paint(&painter, marks.value(page));
        painter.restore();
    }
    painter.end();

    if (std::rename(QFile::encodeName(output.fileName()).constData(), QFile::encodeName(target).constData()) != 0) {
        QFile::remove(output.fileName());
        return {tr("Could not save %1.").arg(targetInfo.fileName())};
    }
    output.setAutoRemove(false);
    QFile(target).setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner
                                 | QFileDevice::ReadGroup | QFileDevice::ReadOther);
    return {};
}
