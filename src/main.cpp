// jot — draw on, highlight, and mark up PDFs.

#include <QDir>
#include <QGuiApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QUrl>
#include <QtQml>
#include <cstdio>

#include "annotationitem.h"
#include "backend.h"
#include "pageprovider.h"
#include "portalfilepicker.h"
#include "theme.h"
#include "translator.h"

int main(int argc, char *argv[]) {
    QGuiApplication app(argc, argv);
    app.setApplicationName("jot");
    app.setOrganizationName("jot");
    app.setApplicationVersion("0.3.0");

    // Matches the window to jot.desktop, so the compositor (Wayland app_id)
    // and the launcher pick up the installed icon.
    app.setDesktopFileName("jot");
    app.setWindowIcon(QIcon::fromTheme("jot"));

    for (int i = 1; i < argc; ++i) {
        const QByteArray argument = argv[i];
        if (argument == "--version" || argument == "-v") {
            printf("jot %s\n", qPrintable(app.applicationVersion()));
            return 0;
        }
        if (argument == "--help" || argument == "-h") {
            printf("jot %s — draw on, highlight, and mark up PDFs.\n", qPrintable(app.applicationVersion()));
            printf("Usage: jot [file.pdf]\n");
            printf("  -h, --help     show this help\n");
            printf("  -v, --version  show the version\n");
            return 0;
        }
    }

    QQuickStyle::setStyle("Material");

    // The marks on each page: painted by the same code that paints the saved
    // PDF, so the screen and the file agree.
    qmlRegisterType<AnnotationItem>("Jot", 1, 0, "AnnotationItem");

    // Installed before anything is translated, and every qsTr() binding is
    // re-evaluated when the Omarchy language changes.
    Translator translator;
    app.installTranslator(&translator);

    Theme theme;
    PortalFilePicker picker;
    auto *pages = new PageProvider();
    Backend backend(&picker, pages);

    QQmlApplicationEngine engine;
    QObject::connect(&translator, &Translator::changed, &engine, &QQmlEngine::retranslate);
    // The engine takes ownership of the image provider.
    engine.addImageProvider("pages", pages);
    engine.rootContext()->setContextProperty("translator", &translator);
    engine.rootContext()->setContextProperty("theme", &theme);
    engine.rootContext()->setContextProperty("backend", &backend);
    engine.load(QUrl("qrc:/Main.qml"));
    if (engine.rootObjects().isEmpty())
        return 1;

    // A file argument opens after the window exists, so the first page shows
    // as soon as it has rendered.
    if (argc > 1)
        backend.openUrl(QUrl::fromUserInput(argv[argc - 1], QDir::currentPath(), QUrl::AssumeLocalFile));

    return app.exec();
}
