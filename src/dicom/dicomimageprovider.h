#ifndef DICOMIMAGEPROVIDER_H
#define DICOMIMAGEPROVIDER_H

#include <QObject>
#include <QQuickImageProvider>
#include <QImage>

class DicomImageProvider : public QObject, public QQuickImageProvider {
    Q_OBJECT

public:
    explicit DicomImageProvider(QObject *parent = nullptr);

    QImage requestImage(const QString &id, QSize *size, const QSize &requestedSize) override;

public slots:
    void updateAxialImage(const QImage &image);
    void updateCoronalImage(const QImage &image);
    void updateSagittalImage(const QImage &image);

private:
    QImage m_axialImage;
    QImage m_coronalImage;
    QImage m_sagittalImage;
};

#endif // DICOMIMAGEPROVIDER_H
