#pragma once

#include <QQuickPaintedItem>

#include "backend.h"

// The marks on one page, painted by the same code that paints the exported
// PDF, so the screen and the saved file agree.
class AnnotationItem : public QQuickPaintedItem {
    Q_OBJECT
    Q_PROPERTY(int page READ page WRITE setPage NOTIFY pageChanged)
    // Device-independent pixels per PDF point.
    Q_PROPERTY(qreal paintScale READ paintScale WRITE setPaintScale NOTIFY paintScaleChanged)
    // Named backendRef so a QML binding "backendRef: backend" reaches the app's
    // context property instead of this item's own property.
    Q_PROPERTY(Backend *backendRef READ backend WRITE setBackend NOTIFY backendChanged)

public:
    explicit AnnotationItem(QQuickItem *parent = nullptr);

    void paint(QPainter *painter) override;

    int page() const { return m_page; }
    void setPage(int page);

    qreal paintScale() const { return m_scale; }
    void setPaintScale(qreal scale);

    Backend *backend() const { return m_backend; }
    void setBackend(Backend *backend);

signals:
    void pageChanged();
    void paintScaleChanged();
    void backendChanged();

private:
    void connectBackend();

    int m_page = 0;
    qreal m_scale = 1.0;
    Backend *m_backend = nullptr;
    bool m_hadDraft = false;
    QMetaObject::Connection m_pageConnection;
    QMetaObject::Connection m_draftConnection;
    QMetaObject::Connection m_documentConnection;
};
