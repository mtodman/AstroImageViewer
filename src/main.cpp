#include "MainWindow.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QCommandLineOption>
#include <QIcon>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName("AstroImageViewer");
    QApplication::setOrganizationName("AstroImageViewer");
    QApplication::setWindowIcon(QIcon(":/icons/app.png"));

    QCommandLineParser parser;
    parser.setApplicationDescription("Viewer for FITS and XISF astronomical images.");
    parser.addHelpOption();
    parser.addPositionalArgument("file", "FITS or XISF file to open on startup.");
    parser.process(app);

    MainWindow window;
    window.show();

    const QStringList args = parser.positionalArguments();
    if (!args.isEmpty())
        window.openFile(args.first());

    return app.exec();
}
