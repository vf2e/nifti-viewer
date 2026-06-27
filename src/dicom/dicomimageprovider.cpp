#include "dicomimageprovider.h"

DicomImageProvider::DicomImageProvider(QObject *parent)
    : QObject(parent), QQuickImageProvider(QQuickImageProvider::Image) {
}

QImage DicomImageProvider::requestImage(const QString &id, QSize *size, const QSize &requestedSize) {
    Q_UNUSED(requestedSize)

    QImage result;

    if (id.startsWith("axial")) {
        if (size) *size = m_axialImage.size();
        result = m_axialImage;
    } else if (id.startsWith("coronal")) {
        if (size) *size = m_coronalImage.size();
        result = m_coronalImage;
    } else if (id.startsWith("sagittal")) {
        if (size) *size = m_sagittalImage.size();
        result = m_sagittalImage;
    } else {
        QImage emptyImage(100, 100, QImage::Format_Grayscale8);
        emptyImage.fill(Qt::black);
        if (size) *size = emptyImage.size();
        result = emptyImage;
    }
    if (size) *size = result.size();

    return result;
}

void DicomImageProvider::updateAxialImage(const QImage &image) {
    if (!image.isNull()) {
        m_axialImage = image;
    }
}

void DicomImageProvider::updateCoronalImage(const QImage &image) {
    if (!image.isNull()) {
        m_coronalImage = image;
    }
}

void DicomImageProvider::updateSagittalImage(const QImage &image) {
    if (!image.isNull()) {
        m_sagittalImage = image;
    }
}
