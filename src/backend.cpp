#include "backend.h"

#include "exporter.h"
#include "filepicker.h"
#include "pageprovider.h"
#include "textlayout.h"

#include <QDir>
#include <QFileInfo>
#include <QLineF>
#include <QRectF>
#include <QSet>

#include <algorithm>

Backend::Backend(FilePicker *picker, PageProvider *pages, QObject *parent)
    : QObject(parent), m_picker(picker), m_pages(pages)
{
    connect(m_picker, &FilePicker::pdfSelected, this, &Backend::pickOpen);
    connect(m_picker, &FilePicker::saveSelected, this, &Backend::pickSave);
    connect(m_picker, &FilePicker::failed, this, &Backend::setNotice);
}

QString Backend::fileName() const
{
    return QFileInfo(m_path).fileName();
}

qreal Backend::widestPage() const
{
    qreal widest = 1;
    for (const QSizeF &size : std::as_const(m_pageSizes))
        widest = std::max(widest, size.width());
    return widest;
}

void Backend::setTool(int tool)
{
    if (m_tool == tool || tool < Pen || tool > Eraser)
        return;
    m_tool = tool;
    emit toolChanged();
}

void Backend::setPenColor(const QColor &color)
{
    if (m_penColor == color || !color.isValid())
        return;
    m_penColor = color;
    emit penChanged();
}

void Backend::setPenWidth(qreal width)
{
    width = std::clamp(width, 0.5, 64.0);
    if (qFuzzyCompare(m_penWidth, width))
        return;
    m_penWidth = width;
    emit penChanged();
}

void Backend::setHighlightColor(const QColor &color)
{
    if (m_highlightColor == color || !color.isValid())
        return;
    m_highlightColor = color;
    emit highlightChanged();
}

void Backend::setHighlightWidth(qreal width)
{
    width = std::clamp(width, 2.0, 96.0);
    if (qFuzzyCompare(m_highlightWidth, width))
        return;
    m_highlightWidth = width;
    emit highlightChanged();
}

void Backend::setTextColor(const QColor &color)
{
    if (m_textColor == color || !color.isValid())
        return;
    m_textColor = color;
    emit textChanged();
}

void Backend::setTextSize(qreal size)
{
    size = std::clamp(size, 4.0, 144.0);
    if (qFuzzyCompare(m_textSize, size))
        return;
    m_textSize = size;
    emit textChanged();
}

void Backend::setEraserWidth(qreal width)
{
    width = std::clamp(width, 2.0, 96.0);
    if (qFuzzyCompare(m_eraserWidth, width))
        return;
    m_eraserWidth = width;
    emit eraserChanged();
}

qreal Backend::pageWidth(int page) const
{
    return m_pageSizes.value(page).width();
}

qreal Backend::pageHeight(int page) const
{
    return m_pageSizes.value(page).height();
}

void Backend::open()
{
    m_picker->openPdf(m_path.isEmpty() ? QString() : QFileInfo(m_path).absolutePath());
}

bool Backend::openUrl(const QUrl &url)
{
    // Relative command line paths arrive resolved; a plain file path that
    // QML passed through still works as a local file.
    const QString path = url.isLocalFile() ? url.toLocalFile() : url.toString();
    return openDocumentFile(path);
}

bool Backend::openDocumentFile(const QString &path)
{
    auto document = std::make_unique<QPdfDocument>();
    const QPdfDocument::Error error = document->load(path);
    if (error != QPdfDocument::Error::None || document->pageCount() < 1) {
        setNotice(describeError(error, path));
        return false;
    }

    QList<QSizeF> sizes;
    for (int page = 0; page < document->pageCount(); ++page)
        sizes.append(document->pagePointSize(page));

    m_pageSizes = sizes;
    m_path = path;
    m_savePath.clear();
    m_marks.clear();
    m_savedMarks.clear();
    m_undoStack.clear();
    m_redoStack.clear();
    m_erased.clear();
    m_draft = Annotation();
    m_nextId = 1;
    ++m_generation;

    m_pages->setDocument(path, m_generation, std::move(document));

    emit documentChanged();
    emit historyChanged();
    emit dirtyChanged();
    return true;
}

QString Backend::describeError(QPdfDocument::Error error, const QString &path) const
{
    const QString name = QFileInfo(path).fileName();
    switch (error) {
    case QPdfDocument::Error::None:
        return {};
    case QPdfDocument::Error::FileNotFound:
        return tr("Could not find %1.").arg(name);
    case QPdfDocument::Error::InvalidFileFormat:
        return tr("%1 is not a PDF file.").arg(name);
    case QPdfDocument::Error::IncorrectPassword:
        return tr("%1 is password protected.").arg(name);
    case QPdfDocument::Error::UnsupportedSecurityScheme:
        return tr("%1 is encrypted in a way jot cannot open.").arg(name);
    case QPdfDocument::Error::Unknown:
    case QPdfDocument::Error::DataNotYetAvailable:
        break;
    }
    return tr("Could not open %1.").arg(name);
}

QUrl Backend::suggestedSaveUrl() const
{
    const QFileInfo info(m_path.isEmpty() ? QStringLiteral("document.pdf") : m_path);
    QDir dir = info.absoluteDir();
    if (!dir.exists())
        dir = QDir::homePath();
    return QUrl::fromLocalFile(dir.filePath(info.completeBaseName() + QStringLiteral("-annotated.pdf")));
}

void Backend::save()
{
    if (!hasDocument())
        return;
    // The first save always asks where, so an opened PDF's original is never
    // quietly overwritten; after that, saving writes to the chosen copy.
    if (m_savePath.isEmpty()) {
        m_picker->savePdf(suggestedSaveUrl());
        return;
    }
    saveTo(m_savePath);
}

void Backend::saveAs()
{
    if (hasDocument())
        m_picker->savePdf(suggestedSaveUrl());
}

bool Backend::saveTo(const QString &target)
{
    if (!hasDocument() || target.isEmpty())
        return false;
    const Exporter::Result result = Exporter::save(m_path, target, m_marks, m_pageSizes);
    if (!result.error.isEmpty()) {
        setNotice(result.error);
        return false;
    }
    m_savedMarks = m_marks;
    m_savePath = target;
    setNotice(tr("Saved to %1.").arg(QFileInfo(target).fileName()));
    emit dirtyChanged();
    emit saved(target);
    return true;
}

void Backend::clearNotice()
{
    setNotice(QString());
}

void Backend::pickOpen(const QUrl &url)
{
    openUrl(url);
}

void Backend::pickSave(const QUrl &url)
{
    saveTo(url.toLocalFile());
}

void Backend::beginStroke(int page, qreal x, qreal y)
{
    if (!hasDocument() || page < 0 || page >= m_pageSizes.size())
        return;
    if (m_tool != Pen && m_tool != Highlight)
        return;
    Annotation stroke;
    stroke.kind = m_tool == Highlight ? Annotation::Highlight : Annotation::Pen;
    stroke.page = page;
    stroke.color = stroke.kind == Annotation::Highlight ? m_highlightColor : m_penColor;
    stroke.width = stroke.kind == Annotation::Highlight ? m_highlightWidth : m_penWidth;
    stroke.points.append(QPointF(x, y));
    m_draft = stroke;
    emit draftChanged();
}

void Backend::extendStroke(qreal x, qreal y)
{
    if (!hasDraft())
        return;
    const QPointF point(x, y);
    // Points closer than half a point add nothing a stroke can show.
    if (!m_draft.points.isEmpty() && QLineF(point, m_draft.points.last()).length() < 0.5)
        return;
    m_draft.points.append(point);
    emit draftChanged();
}

void Backend::endStroke()
{
    if (!hasDraft())
        return;
    Annotation stroke = m_draft;
    m_draft = Annotation();
    stroke.id = m_nextId++;
    m_marks[stroke.page].append(stroke);
    pushChange({{stroke}, {}});
    emit draftChanged();
    emit pageAnnotationsChanged(stroke.page);
}

void Backend::beginErase()
{
    m_erased.clear();
}

void Backend::eraseAt(int page, qreal x, qreal y)
{
    if (!hasDocument() || page < 0 || page >= m_pageSizes.size())
        return;
    QList<Annotation> removed;
    const QPointF point(x, y);
    for (const Annotation &item : std::as_const(m_marks).value(page))
        if (hits(item, point))
            removed.append(item);
    if (removed.isEmpty())
        return;
    for (const Annotation &item : std::as_const(removed))
        removeFromPage(page, item.id);
    m_erased += removed;
    emit pageAnnotationsChanged(page);
    emit dirtyChanged();
}

void Backend::endErase()
{
    if (m_erased.isEmpty())
        return;
    const QList<Annotation> removed = m_erased;
    m_erased.clear();
    pushChange({{}, removed});
}

namespace {

// Distance from a point to a segment, not to the infinite line, so the
// eraser never eats a stroke from beyond its ends.
qreal segmentDistance(const QPointF &a, const QPointF &b, const QPointF &point)
{
    const QPointF ab = b - a;
    const QPointF ap = point - a;
    const qreal lengthSquared = ab.x() * ab.x() + ab.y() * ab.y();
    qreal t = lengthSquared > 0 ? QPointF::dotProduct(ap, ab) / lengthSquared : 0.0;
    t = std::clamp(t, 0.0, 1.0);
    return QLineF(point, a + ab * t).length();
}

}

// An eraser of radius m_eraserWidth/2 sweeping over the point touches a
// stroke when it comes within reach of any of its segments, and touches a
// text item when it reaches its measured box.
bool Backend::hits(const Annotation &item, const QPointF &point) const
{
    const qreal reach = m_eraserWidth / 2;
    if (item.kind == Annotation::Text) {
        const QSizeF box = TextLayout::size(item.text, item.size);
        return QRectF(item.pos, box).adjusted(-reach, -reach, reach, reach).contains(point);
    }
    const qreal strokeReach = reach + item.width / 2;
    if (item.points.size() == 1)
        return QLineF(point, item.points.first()).length() <= strokeReach;
    for (int i = 0; i + 1 < item.points.size(); ++i)
        if (segmentDistance(item.points.at(i), item.points.at(i + 1), point) <= strokeReach)
            return true;
    return false;
}

void Backend::placeText(int page, qreal x, qreal y, const QString &text)
{
    if (!hasDocument() || page < 0 || page >= m_pageSizes.size())
        return;
    if (text.trimmed().isEmpty())
        return;
    Annotation item;
    item.kind = Annotation::Text;
    item.id = m_nextId++;
    item.page = page;
    item.color = m_textColor;
    item.size = m_textSize;
    item.pos = QPointF(x, y);
    item.text = text;
    m_marks[page].append(item);
    pushChange({{item}, {}});
    emit pageAnnotationsChanged(page);
}

void Backend::undo()
{
    if (m_undoStack.isEmpty())
        return;
    const Change change = m_undoStack.takeLast();
    QSet<int> pages;
    for (const Annotation &item : std::as_const(change.added)) {
        removeFromPage(item.page, item.id);
        pages.insert(item.page);
    }
    for (const Annotation &item : std::as_const(change.removed)) {
        m_marks[item.page].append(item);
        pages.insert(item.page);
    }
    m_redoStack.append(change);
    for (int page : std::as_const(pages))
        emit pageAnnotationsChanged(page);
    emit historyChanged();
    emit dirtyChanged();
}

void Backend::redo()
{
    if (m_redoStack.isEmpty())
        return;
    const Change change = m_redoStack.takeLast();
    QSet<int> pages;
    for (const Annotation &item : std::as_const(change.added)) {
        m_marks[item.page].append(item);
        pages.insert(item.page);
    }
    for (const Annotation &item : std::as_const(change.removed)) {
        removeFromPage(item.page, item.id);
        pages.insert(item.page);
    }
    m_undoStack.append(change);
    for (int page : std::as_const(pages))
        emit pageAnnotationsChanged(page);
    emit historyChanged();
    emit dirtyChanged();
}

void Backend::clearMarks()
{
    if (m_marks.isEmpty() && m_undoStack.isEmpty() && m_redoStack.isEmpty() && !hasDraft())
        return;
    const QList<int> pages = m_marks.keys();
    m_marks.clear();
    m_undoStack.clear();
    m_redoStack.clear();
    m_erased.clear();
    if (hasDraft()) {
        m_draft = Annotation();
        emit draftChanged();
    }
    for (int page : pages)
        emit pageAnnotationsChanged(page);
    emit historyChanged();
    emit dirtyChanged();
}

const QList<Annotation> &Backend::itemsOnPage(int page) const
{
    static const QList<Annotation> empty;
    const auto it = m_marks.constFind(page);
    return it != m_marks.cend() ? it.value() : empty;
}

void Backend::removeFromPage(int page, int id)
{
    const auto it = m_marks.find(page);
    if (it == m_marks.end())
        return;
    it->erase(std::remove_if(it->begin(), it->end(), [id](const Annotation &item) { return item.id == id; }),
              it->end());
    if (it->isEmpty())
        m_marks.erase(it);
}

void Backend::pushChange(const Change &change)
{
    m_undoStack.append(change);
    m_redoStack.clear();
    emit historyChanged();
    emit dirtyChanged();
}

void Backend::setNotice(const QString &notice)
{
    if (m_notice == notice)
        return;
    m_notice = notice;
    emit noticeChanged();
}
