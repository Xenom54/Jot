#include "annotationitem.h"

#include "annotationpainter.h"
#include "backend.h"

#include <QPainter>

AnnotationItem::AnnotationItem(QQuickItem *parent) : QQuickPaintedItem(parent)
{
    setAntialiasing(true);
}

void AnnotationItem::paint(QPainter *painter)
{
    if (!m_backend)
        return;
    painter->save();
    painter->scale(m_scale, m_scale);
    AnnotationPainter::paint(painter, m_backend->itemsOnPage(m_page));
    // The stroke being drawn right now, previewed live.
    if (m_backend->hasDraft() && m_backend->draft().page == m_page)
        AnnotationPainter::paint(painter, {m_backend->draft()});
    painter->restore();
}

void AnnotationItem::setPage(int page)
{
    if (m_page == page)
        return;
    m_page = page;
    update();
    emit pageChanged();
}

void AnnotationItem::setPaintScale(qreal scale)
{
    if (qFuzzyCompare(m_scale, scale))
        return;
    m_scale = scale;
    update();
    emit paintScaleChanged();
}

void AnnotationItem::setBackend(Backend *backend)
{
    if (m_backend == backend)
        return;
    QObject::disconnect(m_pageConnection);
    QObject::disconnect(m_draftConnection);
    QObject::disconnect(m_documentConnection);
    m_hadDraft = false;
    m_backend = backend;
    connectBackend();
    update();
    emit backendChanged();
}

void AnnotationItem::connectBackend()
{
    if (!m_backend)
        return;
    m_pageConnection = connect(m_backend, &Backend::pageAnnotationsChanged, this, [this](int page) {
        if (page == m_page)
            update();
    });
    m_draftConnection = connect(m_backend, &Backend::draftChanged, this, [this] {
        // Repaint while a draft lives on this page, and once to remove it.
        const bool onMine = m_backend->hasDraft() && m_backend->draft().page == m_page;
        if (onMine || m_hadDraft)
            update();
        m_hadDraft = onMine;
    });
    m_documentConnection = connect(m_backend, &Backend::documentChanged, this, [this] { update(); });
}
