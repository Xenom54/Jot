#include "pageprovider.h"

#include <QRunnable>

namespace {

// Big enough for a page filling a 4K screen; beyond it zooming gets softer
// rather than eating memory.
constexpr int MaximumRenderWidth = 4000;

class PageResponse : public QQuickImageResponse, public QRunnable {
public:
    PageResponse(std::shared_ptr<RenderSource> source, int generation, int page, int width)
        : m_source(std::move(source)), m_generation(generation), m_page(page), m_width(width) {
        setAutoDelete(false);
    }

    QQuickTextureFactory *textureFactory() const override {
        return QQuickTextureFactory::textureFactoryForImage(m_image);
    }

    void run() override {
        render();
        emit finished();
    }

private:
    void render() {
        // One shared document, one render at a time: the mutex makes the
        // cross-thread use of QPdfDocument safe by construction.
        QMutexLocker lock(&m_source->mutex);
        // A request for a document that has since been replaced isn't worth rendering.
        if (m_generation != m_source->generation || !m_source->document)
            return;
        const QPdfDocument *document = m_source->document.get();
        if (m_page < 0 || m_page >= document->pageCount())
            return;
        const QSizeF points = document->pagePointSize(m_page);
        const int width = std::clamp(m_width, 16, MaximumRenderWidth);
        const int height = points.width() > 0 ? qRound(width * points.height() / points.width()) : width;
        QPdfDocumentRenderOptions options;
        // Show the document's own annotations (form values, stamps, comments).
        options.setRenderFlags(QPdfDocumentRenderOptions::RenderFlag::Annotations);
        m_image = m_source->document->render(m_page, QSize(width, height), options);
    }

    std::shared_ptr<RenderSource> m_source;
    int m_generation;
    int m_page;
    int m_width;
    QImage m_image;
};

}

PageProvider::PageProvider() : m_source(std::make_shared<RenderSource>()) {
    m_pool.setMaxThreadCount(2);
}

PageProvider::~PageProvider() {
    m_pool.clear();
    m_pool.waitForDone();
}

void PageProvider::setDocument(const QString &path, int generation, std::unique_ptr<QPdfDocument> document) {
    QMutexLocker lock(&m_source->mutex);
    m_source->path = path;
    m_source->generation = generation;
    m_source->document = std::move(document);
}

QQuickImageResponse *PageProvider::requestImageResponse(const QString &id, const QSize &) {
    const QStringList parts = id.split(QLatin1Char('/'));
    auto *response = new PageResponse(m_source, parts.value(0).toInt(), parts.value(1).toInt(), parts.value(2).toInt());
    m_pool.start(response);
    return response;
}
