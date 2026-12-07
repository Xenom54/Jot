#include <QImage>
#include <QPainter>
#include <QPageSize>
#include <QPdfDocument>
#include <QPdfWriter>
#include <QTemporaryDir>
#include <QtTest>

#include "annotationpainter.h"
#include "backend.h"
#include "filepicker.h"
#include "pageprovider.h"
#include "theme.h"
#include "translator.h"

namespace {

// A small two-page PDF with dark text on white, in points; empty on failure.
QString makeSamplePdf(const QString &path)
{
    QPdfWriter writer(path);
    writer.setResolution(72);
    writer.setPageMargins(QMarginsF(0, 0, 0, 0));
    writer.setCreator("jot-tests");
    QPainter painter(&writer);
    if (!painter.isActive())
        return QString();
    painter.setFont(QFont("Noto Sans", 18));
    painter.drawText(QRect(50, 100, 500, 60), "Page one");
    painter.drawText(QRect(50, 200, 500, 60), "Second line");
    if (!writer.newPage())
        return QString();
    painter.drawText(QRect(50, 100, 500, 60), "Page two");
    painter.end();
    return path;
}

// Stands in for the desktop portal, like main.cpp's picker does for tests.
class FakePicker : public FilePicker {
public:
    void openPdf(const QString &) override {}
    void savePdf(const QUrl &suggested) override { lastSuggested = suggested; }
    QUrl lastSuggested;
};

struct Harness {
    FakePicker picker;
    std::unique_ptr<PageProvider> pages{new PageProvider()};
    Backend backend{&picker, pages.get()};

    bool open(const QString &path) { return backend.openUrl(QUrl::fromLocalFile(path)); }
};

} // namespace

class JotTests : public QObject {
    Q_OBJECT

private slots:
    void openingCountsPages()
    {
        QTemporaryDir dir;
        Harness harness;
        QVERIFY(harness.open(makeSamplePdf(dir.filePath("sample.pdf"))));
        QVERIFY(harness.backend.hasDocument());
        QCOMPARE(harness.backend.pageCount(), 2);
        QVERIFY(harness.backend.pageWidth(0) > 500);
        QVERIFY(harness.backend.pageHeight(0) > 700);
        QVERIFY(!harness.backend.dirty());
    }

    void openingRejectsGarbage()
    {
        QTemporaryDir dir;
        Harness harness;
        QVERIFY(!harness.open(dir.filePath("missing.pdf")));
        QVERIFY(!harness.backend.hasDocument());
        QVERIFY(!harness.backend.notice().isEmpty());

        QFile junk(dir.filePath("junk.pdf"));
        QVERIFY(junk.open(QIODevice::WriteOnly));
        junk.write("not a pdf at all");
        junk.close();
        QVERIFY(!harness.open(junk.fileName()));
        QVERIFY(!harness.backend.hasDocument());
    }

    void penStrokeUndoesAndRedoes()
    {
        QTemporaryDir dir;
        Harness harness;
        QVERIFY(harness.open(makeSamplePdf(dir.filePath("sample.pdf"))));

        harness.backend.setTool(Backend::Pen);
        harness.backend.beginStroke(0, 50, 50);
        harness.backend.extendStroke(60, 55);
        harness.backend.extendStroke(70, 60);
        harness.backend.endStroke();

        QCOMPARE(harness.backend.markCount(0), 1);
        QVERIFY(harness.backend.dirty());
        QVERIFY(harness.backend.canUndo());
        QVERIFY(!harness.backend.canRedo());

        const Annotation &stroke = harness.backend.itemsOnPage(0).first();
        QCOMPARE(stroke.kind, Annotation::Pen);
        QCOMPARE(stroke.points.size(), 3);

        harness.backend.undo();
        QCOMPARE(harness.backend.markCount(0), 0);
        QVERIFY(!harness.backend.dirty());   // undone back to the saved state
        QVERIFY(!harness.backend.canUndo());
        QVERIFY(harness.backend.canRedo());

        harness.backend.redo();
        QCOMPARE(harness.backend.markCount(0), 1);
        QVERIFY(harness.backend.dirty());
    }

    void highlighterKeepsItsOwnColorAndWidth()
    {
        QTemporaryDir dir;
        Harness harness;
        QVERIFY(harness.open(makeSamplePdf(dir.filePath("sample.pdf"))));

        harness.backend.setTool(Backend::Highlight);
        harness.backend.setHighlightColor(QColor(0, 200, 0));
        harness.backend.setHighlightWidth(20);
        harness.backend.beginStroke(0, 10, 10);
        harness.backend.extendStroke(200, 12);
        harness.backend.endStroke();

        const Annotation &mark = harness.backend.itemsOnPage(0).first();
        QCOMPARE(mark.kind, Annotation::Highlight);
        QCOMPARE(mark.color, QColor(0, 200, 0));
        QCOMPARE(mark.width, 20.0);
    }

    void placedTextLandsWhereAsked()
    {
        QTemporaryDir dir;
        Harness harness;
        QVERIFY(harness.open(makeSamplePdf(dir.filePath("sample.pdf"))));

        harness.backend.placeText(1, 100, 200, "Hello\nworld");
        QCOMPARE(harness.backend.markCount(1), 1);

        const Annotation &text = harness.backend.itemsOnPage(1).first();
        QCOMPARE(text.kind, Annotation::Text);
        QCOMPARE(text.text, QString("Hello\nworld"));
        QCOMPARE(text.pos, QPointF(100, 200));
        QCOMPARE(text.size, 12.0);

        harness.backend.undo();
        QCOMPARE(harness.backend.markCount(1), 0);
    }

    void eraserRemovesOnlyWhatItTouches()
    {
        QTemporaryDir dir;
        Harness harness;
        QVERIFY(harness.open(makeSamplePdf(dir.filePath("sample.pdf"))));

        harness.backend.beginStroke(0, 50, 400);
        harness.backend.extendStroke(500, 400);
        harness.backend.endStroke();
        harness.backend.placeText(0, 10, 10, "Hi");
        QCOMPARE(harness.backend.markCount(0), 2);

        harness.backend.beginErase();
        harness.backend.eraseAt(0, 275, 400);  // the middle of the stroke
        harness.backend.endErase();
        QCOMPARE(harness.backend.markCount(0), 1);
        QCOMPARE(harness.backend.itemsOnPage(0).first().kind, Annotation::Text);

        harness.backend.undo();
        QCOMPARE(harness.backend.markCount(0), 2);

        harness.backend.beginErase();
        harness.backend.eraseAt(0, 12, 12);    // inside the text box
        harness.backend.endErase();
        QCOMPARE(harness.backend.markCount(0), 1);
        QCOMPARE(harness.backend.itemsOnPage(0).first().kind, Annotation::Pen);
    }

    void clearMarksDropsEverything()
    {
        QTemporaryDir dir;
        Harness harness;
        QVERIFY(harness.open(makeSamplePdf(dir.filePath("sample.pdf"))));

        harness.backend.beginStroke(0, 50, 50);
        harness.backend.extendStroke(60, 55);
        harness.backend.endStroke();
        harness.backend.placeText(0, 10, 10, "Hi");
        QCOMPARE(harness.backend.markCount(0), 2);
        QVERIFY(harness.backend.dirty());

        harness.backend.clearMarks();
        QCOMPARE(harness.backend.markCount(0), 0);
        QVERIFY(!harness.backend.dirty());
        QVERIFY(!harness.backend.canUndo());
        QVERIFY(!harness.backend.canRedo());

        harness.backend.placeText(0, 10, 10, "Again");
        QVERIFY(harness.backend.dirty());
    }

    void savingWritesAnAnnotatedCopy()
    {
        QTemporaryDir dir;
        Harness harness;
        const QString sample = makeSamplePdf(dir.filePath("sample.pdf"));
        QVERIFY(harness.open(sample));

        // A pen stroke straight across the middle of the first page.
        harness.backend.beginStroke(0, 100, 421);
        harness.backend.extendStroke(495, 421);
        harness.backend.endStroke();

        const QString target = dir.filePath("out.pdf");
        QVERIFY(harness.backend.saveTo(target));
        QVERIFY(QFile::exists(target));
        QVERIFY(!harness.backend.dirty());

        QPdfDocument saved;
        QCOMPARE(saved.load(target), QPdfDocument::Error::None);
        QCOMPARE(saved.pageCount(), 2);

        // The stroke shows in the saved copy: render at half scale, where
        // the line runs through pixel (148, 210).
        const QImage page = saved.render(0, QSize(298, 421));
        QCOMPARE(page.width(), 298);
        QVERIFY(page.pixelColor(148, 210).lightness() < 128);
        // The untouched corner stays white.
        QVERIFY(page.pixelColor(20, 20).lightness() > 230);
    }

    void saveSuggestsAnAnnotatedName()
    {
        QTemporaryDir dir;
        Harness harness;
        QVERIFY(harness.open(makeSamplePdf(dir.filePath("report.pdf"))));

        harness.backend.save();
        QCOMPARE(harness.picker.lastSuggested.toLocalFile(),
                 QUrl::fromLocalFile(dir.filePath("report-annotated.pdf")).toLocalFile());
    }

    void painterDrawsALoneDot()
    {
        QImage image(40, 40, QImage::Format_ARGB32_Premultiplied);
        image.fill(Qt::white);
        QPainter painter(&image);
        Annotation dot;
        dot.kind = Annotation::Pen;
        dot.color = Qt::black;
        dot.width = 6;
        dot.points = {QPointF(20, 20)};
        AnnotationPainter::paint(&painter, {dot});
        painter.end();
        QVERIFY(image.pixelColor(20, 20).lightness() < 128);
    }

    void highlighterMultipliesAndKeepsTextDark()
    {
        QImage image(40, 40, QImage::Format_ARGB32_Premultiplied);
        image.fill(Qt::white);
        QPainter painter(&image);
        painter.fillRect(0, 0, 40, 20, Qt::black);  // pretend text above the middle
        Annotation mark;
        mark.kind = Annotation::Highlight;
        mark.color = QColor(255, 217, 10);
        mark.width = 40;
        mark.points = {QPointF(0, 10), QPointF(40, 10)};
        AnnotationPainter::paint(&painter, {mark});
        painter.end();
        // Over black the highlight multiplies to black; over white it tints.
        QVERIFY(image.pixelColor(20, 5).lightness() < 40);
        QVERIFY(image.pixelColor(20, 25).red() > 200);
        QVERIFY(image.pixelColor(20, 25).blue() < 220);
    }

    void themeFallsBack()
    {
        QTemporaryDir dir;
        Theme theme(dir.path());
        QCOMPARE(theme.accent(), QString("#FFD60A"));
        QCOMPARE(theme.accentForeground(), QString("black"));
    }

    void themeReadsAccent()
    {
        QTemporaryDir dir;
        QDir(dir.path()).mkpath("theme");
        QFile colors(dir.path() + "/theme/colors.toml");
        QVERIFY(colors.open(QIODevice::WriteOnly));
        colors.write("accent = \"#112233\"\n");
        colors.close();

        Theme theme(dir.path());
        QCOMPARE(theme.accent(), QString("#112233"));
        QCOMPARE(theme.accentForeground(), QString("white"));
    }

    void themeFollowsHyprlandRounding()
    {
        QTemporaryDir dir;
        const QString response = dir.filePath("response.json"), command = dir.filePath("hyprctl");
        auto write = [](const QString &path, const QByteArray &data) {
            QFile file(path);
            return file.open(QIODevice::WriteOnly) && file.write(data) == data.size();
        };
        QVERIFY(write(command, "#!/bin/sh\ncat '" + response.toUtf8() + "'\n"));
        QVERIFY(QFile::setPermissions(command, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
        QVERIFY(write(response, "{\"int\":0}"));

        Theme theme(dir.path(), nullptr, command);
        QCOMPARE(theme.radius(), 0);
        QVERIFY(write(response, "{\"int\":6}"));
        QTRY_COMPARE(theme.radius(), 6);
    }

    void translatorFallsBackToEnglish()
    {
        QTemporaryDir dir;
        Translator translator(dir.path() + "/language", dir.path());
        QCOMPARE(translator.language(), QString("en"));
        QVERIFY(translator.translate("Main", "Save").isNull());
    }

    void translatorFollowsTheLanguageFile()
    {
        QTemporaryDir dir;
        write(dir.path() + "/language", "pt-BR\n");
        write(dir.path() + "/pt.json", R"({"Save": "Guardar", "Open": "Abrir"})");
        write(dir.path() + "/pt-BR.json", R"({"Save": "Salvar"})");

        Translator translator(dir.path() + "/language", dir.path());
        QCOMPARE(translator.language(), QString("pt-BR"));
        QCOMPARE(translator.translate("Main", "Save"), QString("Salvar"));
        QCOMPARE(translator.translate("Main", "Open"), QString("Abrir"));
        QVERIFY(translator.translate("Main", "Quit").isNull());
    }

    void translatorPicksPluralForms()
    {
        QTemporaryDir dir;
        write(dir.path() + "/language", "ru\n");
        write(dir.path() + "/en.json", R"({"%n pages": {"one": "%n page", "other": "%n pages"}})");
        write(dir.path() + "/ru.json", R"({"%n pages": {"one": "%n страница", "few": "%n страницы", "many": "%n страниц", "other": "%n страницы"}})");

        Translator translator(dir.path() + "/language", dir.path());
        QCOMPARE(translator.translate("Main", "%n pages", nullptr, 21), QString("%n страница"));
        QCOMPARE(translator.translate("Main", "%n pages", nullptr, 22), QString("%n страницы"));
        QCOMPARE(translator.translate("Main", "%n pages", nullptr, 25), QString("%n страниц"));
        QCOMPARE(Translator::pluralCategory("ar", 11), QString("many"));
        QCOMPARE(Translator::pluralCategory("ja", 1), QString("other"));
    }

private:
    static void write(const QString &path, const QByteArray &contents)
    {
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(contents);
    }
};

QTEST_MAIN(JotTests)
#include "jot_tests.moc"
