#pragma once

#include <QColor>
#include <QHash>
#include <QList>
#include <QObject>
#include <QSizeF>
#include <QString>
#include <QUrl>

#include <QPdfDocument>

#include "annotations.h"

class FilePicker;
class PageProvider;

// The open PDF and everything drawn on it: the model behind the window.
// Coordinates are PDF points (1/72 inch) from each displayed page's top-left,
// the same units the saved copy paints in.
class Backend : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool hasDocument READ hasDocument NOTIFY documentChanged)
    Q_PROPERTY(QString fileName READ fileName NOTIFY documentChanged)
    Q_PROPERTY(int pageCount READ pageCount NOTIFY documentChanged)
    Q_PROPERTY(int generation READ generation NOTIFY documentChanged)
    Q_PROPERTY(qreal widestPage READ widestPage NOTIFY documentChanged)
    Q_PROPERTY(bool dirty READ dirty NOTIFY dirtyChanged)
    Q_PROPERTY(QString notice READ notice NOTIFY noticeChanged)
    Q_PROPERTY(int tool READ tool WRITE setTool NOTIFY toolChanged)
    Q_PROPERTY(QColor penColor READ penColor WRITE setPenColor NOTIFY penChanged)
    Q_PROPERTY(qreal penWidth READ penWidth WRITE setPenWidth NOTIFY penChanged)
    Q_PROPERTY(QColor highlightColor READ highlightColor WRITE setHighlightColor NOTIFY highlightChanged)
    Q_PROPERTY(qreal highlightWidth READ highlightWidth WRITE setHighlightWidth NOTIFY highlightChanged)
    Q_PROPERTY(QColor textColor READ textColor WRITE setTextColor NOTIFY textChanged)
    Q_PROPERTY(qreal textSize READ textSize WRITE setTextSize NOTIFY textChanged)
    Q_PROPERTY(qreal eraserWidth READ eraserWidth WRITE setEraserWidth NOTIFY eraserChanged)
    Q_PROPERTY(bool canUndo READ canUndo NOTIFY historyChanged)
    Q_PROPERTY(bool canRedo READ canRedo NOTIFY historyChanged)

public:
    enum Tool { Pen = 0, Highlight = 1, TextTool = 2, Eraser = 3 };
    Q_ENUM(Tool)

    explicit Backend(FilePicker *picker, PageProvider *pages, QObject *parent = nullptr);

    bool hasDocument() const { return !m_path.isEmpty(); }
    QString fileName() const;
    int pageCount() const { return m_pageSizes.size(); }
    int generation() const { return m_generation; }
    qreal widestPage() const;
    bool dirty() const { return m_marks != m_savedMarks; }
    QString notice() const { return m_notice; }

    int tool() const { return m_tool; }
    void setTool(int tool);
    QColor penColor() const { return m_penColor; }
    void setPenColor(const QColor &color);
    qreal penWidth() const { return m_penWidth; }
    void setPenWidth(qreal width);
    QColor highlightColor() const { return m_highlightColor; }
    void setHighlightColor(const QColor &color);
    qreal highlightWidth() const { return m_highlightWidth; }
    void setHighlightWidth(qreal width);
    QColor textColor() const { return m_textColor; }
    void setTextColor(const QColor &color);
    qreal textSize() const { return m_textSize; }
    void setTextSize(qreal size);
    qreal eraserWidth() const { return m_eraserWidth; }
    void setEraserWidth(qreal width);
    bool canUndo() const { return !m_undoStack.isEmpty(); }
    bool canRedo() const { return !m_redoStack.isEmpty(); }

    Q_INVOKABLE qreal pageWidth(int page) const;
    Q_INVOKABLE qreal pageHeight(int page) const;

    Q_INVOKABLE void open();
    Q_INVOKABLE bool openUrl(const QUrl &url);
    Q_INVOKABLE void save();
    Q_INVOKABLE void saveAs();
    Q_INVOKABLE void clearNotice();
    // Writes the annotated copy with no dialog; public so tests can save.
    bool saveTo(const QString &target);

    Q_INVOKABLE void beginStroke(int page, qreal x, qreal y);
    Q_INVOKABLE void extendStroke(qreal x, qreal y);
    Q_INVOKABLE void endStroke();
    Q_INVOKABLE void beginErase();
    Q_INVOKABLE void eraseAt(int page, qreal x, qreal y);
    Q_INVOKABLE void endErase();
    Q_INVOKABLE void placeText(int page, qreal x, qreal y, const QString &text);
    Q_INVOKABLE void undo();
    Q_INVOKABLE void redo();
    // Drops every mark and the whole history: what the unsaved-changes
    // dialog's Discard means.
    Q_INVOKABLE void clearMarks();

    // The marks on one page, for the on-screen painter and the tests.
    const QList<Annotation> &itemsOnPage(int page) const;
    bool hasDraft() const { return m_draft.page >= 0; }
    const Annotation &draft() const { return m_draft; }
    Q_INVOKABLE int markCount(int page) const { return m_marks.value(page).size(); }

public slots:
    void pickOpen(const QUrl &url);
    void pickSave(const QUrl &url);

signals:
    void documentChanged();
    void dirtyChanged();
    void noticeChanged();
    void toolChanged();
    void penChanged();
    void highlightChanged();
    void textChanged();
    void eraserChanged();
    void historyChanged();
    void draftChanged();
    void pageAnnotationsChanged(int page);
    void saved(QString path);

private:
    struct Change {
        QList<Annotation> added;
        QList<Annotation> removed;
    };

    bool openDocumentFile(const QString &path);
    QString describeError(QPdfDocument::Error error, const QString &path) const;
    QUrl suggestedSaveUrl() const;
    bool hits(const Annotation &item, const QPointF &point) const;
    void removeFromPage(int page, int id);
    void pushChange(const Change &change);
    void setNotice(const QString &notice);

    FilePicker *m_picker = nullptr;
    PageProvider *m_pages = nullptr;

    QString m_path;
    QList<QSizeF> m_pageSizes;
    int m_generation = 0;
    QHash<int, QList<Annotation>> m_marks;
    QHash<int, QList<Annotation>> m_savedMarks;
    QList<Change> m_undoStack, m_redoStack;
    Annotation m_draft;
    QList<Annotation> m_erased;
    int m_nextId = 1;
    QString m_savePath;
    QString m_notice;

    int m_tool = Pen;
    QColor m_penColor{26, 26, 26};        // near-black ink
    qreal m_penWidth = 3;
    QColor m_highlightColor{245, 217, 10}; // marker yellow
    qreal m_highlightWidth = 16;
    QColor m_textColor{26, 26, 26};
    qreal m_textSize = 12;
    qreal m_eraserWidth = 12;
};
