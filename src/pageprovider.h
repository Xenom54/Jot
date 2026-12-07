#pragma once

#include <QMutex>
#include <QPdfDocument>
#include <QQuickAsyncImageProvider>
#include <QThreadPool>

#include <memory>

// The open PDF, shared with the render thread. The document is guarded by the
// mutex, so renders never overlap. Ids are "<generation>/<page>/<width>": the
// generation changes with every opened file, so a page from the last one can
// never come back from the cache. (Render pattern follows Omacut, MIT, David
// Heinemeier Hansson.)
struct RenderSource {
    QMutex mutex;
    QString path;
    int generation = 0;
    std::unique_ptr<QPdfDocument> document;
};

class PageProvider : public QQuickAsyncImageProvider {
public:
    PageProvider();
    ~PageProvider() override;

    void setDocument(const QString &path, int generation, std::unique_ptr<QPdfDocument> document);
    QQuickImageResponse *requestImageResponse(const QString &id, const QSize &requestedSize) override;

private:
    std::shared_ptr<RenderSource> m_source;
    QThreadPool m_pool;
};
