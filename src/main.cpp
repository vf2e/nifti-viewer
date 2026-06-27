#include <QApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QUrl>
#include <QFileInfo>

#include "dicom/dicomimageprovider.h"
#include "itk/itkviewer.h"
#include "filedialoghelper.h"

int main(int argc, char *argv[])
{
    QCoreApplication::setAttribute(Qt::AA_EnableHighDpiScaling);

    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("nifti-viewer"));
    QApplication::setApplicationDisplayName(QStringLiteral("nifti-viewer"));
    QApplication::setOrganizationName(QStringLiteral("YRD"));

    QQmlApplicationEngine engine;

    auto *dicomImageProvider = new DicomImageProvider();
    engine.addImageProvider(QStringLiteral("itk"), dicomImageProvider);

    auto *itkViwerInstance = new ITKViwer(&engine);
    itkViwerInstance->setImageProvider(dicomImageProvider);
    engine.rootContext()->setContextProperty(QStringLiteral("itkViwer"), itkViwerInstance);
    engine.rootContext()->setContextProperty(QStringLiteral("fileDialogHelper"), new FileDialogHelper(&engine));

    const QUrl url(QStringLiteral("qrc:/ui/main.qml"));
    QObject::connect(
        &engine, &QQmlApplicationEngine::objectCreated,
        &app, [url](QObject *obj, const QUrl &objUrl) {
            if (!obj && url == objUrl)
                QCoreApplication::exit(-1);
        },
        Qt::QueuedConnection);

    engine.load(url);

    if (engine.rootObjects().isEmpty())
        return -1;

    if (argc > 1) {
        const QString path = QFileInfo(QString::fromLocal8Bit(argv[1])).absoluteFilePath();
        QMetaObject::invokeMethod(itkViwerInstance, "loadDicomFolder", Q_ARG(QString, path));
    }

    return app.exec();
}
