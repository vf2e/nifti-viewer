#include "itkviewer.h"
#include <QDebug>

ITKViwer::ITKViwer(QObject *parent) : QObject(parent),
    m_axialSlice(0), m_coronalSlice(0), m_sagittalSlice(0),
    m_maxAxialSlice(0), m_maxCoronalSlice(0), m_maxSagittalSlice(0),
    m_hasData(false), m_imageProvider(nullptr) {

    connect(&m_dicomReader, &DicomReader::dataChanged, this, &ITKViwer::onDicomDataChanged);
    connect(&m_dicomReader, &DicomReader::errorOccurred, this, &ITKViwer::onDicomError);
}

void ITKViwer::setImageProvider(QObject *provider) {
    m_imageProvider = provider;
}

void ITKViwer::loadDicomFolder(const QString& folderPath) {
    if (m_dicomReader.loadData(folderPath)) {
        qDebug() << "DICOM文件夹加载成功:" << folderPath;
    } else {
        qDebug() << "DICOM文件夹加载失败:" << folderPath;
    }
}

void ITKViwer::setAxialSlice(int slice) {
    if (slice != m_axialSlice && slice >= 0 && slice <= m_maxAxialSlice) {
        m_axialSlice = slice;
        updateImages(1);
        emit sliceChanged();
    }
}

void ITKViwer::setCoronalSlice(int slice) {
    if (slice != m_coronalSlice && slice >= 0 && slice <= m_maxCoronalSlice) {
        m_coronalSlice = slice;
        updateImages(2);
        emit sliceChanged();
    }
}

void ITKViwer::setSagittalSlice(int slice) {
    if (slice != m_sagittalSlice && slice >= 0 && slice <= m_maxSagittalSlice) {
        m_sagittalSlice = slice;
        updateImages(3);
        emit sliceChanged();
    }
}

void ITKViwer::updateAllSlices() {
    updateImages(0);
}

void ITKViwer::onDicomDataChanged() {
    qDebug() << "DICOM数据已改变，更新视图状态";

    if (!m_dicomReader.isLoaded()) {
        qWarning() << "DicomReader报告已加载，但isLoaded()返回false";
        return;
    }

    try {
        m_maxAxialSlice = m_dicomReader.getDepth() - 1;
        m_maxCoronalSlice = m_dicomReader.getHeight() - 1;
        m_maxSagittalSlice = m_dicomReader.getWidth() - 1;

        if (m_maxAxialSlice < 0) m_maxAxialSlice = 0;
        if (m_maxCoronalSlice < 0) m_maxCoronalSlice = 0;
        if (m_maxSagittalSlice < 0) m_maxSagittalSlice = 0;

        m_axialSlice = m_maxAxialSlice / 2;
        m_coronalSlice = m_maxCoronalSlice / 2;
        m_sagittalSlice = m_maxSagittalSlice / 2;

        m_patientInfo = m_dicomReader.getPatientName() + " | " + m_dicomReader.getStudyDate();
        m_hasData = true;

        updateImages(0);
        emit dataLoaded();

    } catch (const std::exception& ex) {
        QString error = QString("处理DICOM数据时发生异常: %1").arg(ex.what());
        qCritical() << error;
        emit errorOccurred(error);
    } catch (...) {
        QString error = "处理DICOM数据时发生未知异常";
        qCritical() << error;
        emit errorOccurred(error);
    }
}

void ITKViwer::onDicomError(const QString& errorMessage) {
    qCritical() << "DICOM错误:" << errorMessage;
    emit errorOccurred(errorMessage);
}

QString ITKViwer::getRASCoordinatesString(double normX, double normY, double normZ) {
    if (!m_hasData) return "R: 0.0  A: 0.0  S: 0.0";

    QVector3D pos = m_dicomReader.getPhysicalCoordinates(normX, normY, normZ);

    return QString("R: %1  A: %2  S: %3")
        .arg(pos.x(), 0, 'f', 1)
        .arg(pos.y(), 0, 'f', 1)
        .arg(pos.z(), 0, 'f', 1);
}

QVariantList ITKViwer::getRASCoordinatesByMatrix(double normX, double normY, double normZ) {
    if (!m_hasData) return {0, 0, 0};
    QVector3D pos = m_dicomReader.getCoordinatesByMatrixRaw(normX, normY, normZ);
    return { qRound(pos.x()), qRound(pos.y()), qRound(pos.z()) };
}

QVariantList ITKViwer::getIJKCoordinatesByMatrix(double rasX, double rasY, double rasZ) {
    if (!m_hasData) return {0, 0, 0};
    QVector3D pos = m_dicomReader.getIJKFromRAS(rasX, rasY, rasZ);
    return { qRound(pos.x()), qRound(pos.y()), qRound(pos.z()) };
}

void ITKViwer::updateImages(int type) {
    if (!m_hasData || !m_dicomReader.isLoaded()) {
        qWarning() << "无法更新图像: 数据未加载或DicomReader未就绪";
        return;
    }

    try {
        if (type == 0 || type == 1) {
            QImage axialImage = m_dicomReader.getAxialSlice(m_axialSlice);
            if (!axialImage.isNull()) {
                m_axialImage = axialImage;
                if (m_imageProvider) {
                    QMetaObject::invokeMethod(m_imageProvider, "updateAxialImage",
                                              Q_ARG(QImage, m_axialImage));
                }
                emit axialImageUpdated();
            }
        }

        if (type == 0 || type == 2) {
            QImage coronalImage = m_dicomReader.getCoronalSlice(m_coronalSlice);
            if (!coronalImage.isNull()) {
                m_coronalImage = coronalImage;
                if (m_imageProvider) {
                    QMetaObject::invokeMethod(m_imageProvider, "updateCoronalImage",
                                              Q_ARG(QImage, m_coronalImage));
                }
                emit coronalImageUpdated();
            }
        }

        if (type == 0 || type == 3) {
            QImage sagittalImage = m_dicomReader.getSagittalSlice(m_sagittalSlice);
            if (!sagittalImage.isNull()) {
                m_sagittalImage = sagittalImage;
                if (m_imageProvider) {
                    QMetaObject::invokeMethod(m_imageProvider, "updateSagittalImage",
                                              Q_ARG(QImage, m_sagittalImage));
                }
                emit sagittalImageUpdated();
            }
        }

        if (type == 0) {
            emit imagesUpdated();
        }

    } catch (const std::exception& ex) {
        QString error = QString("更新图像时发生异常: %1").arg(ex.what());
        qCritical() << error;
        emit errorOccurred(error);
    } catch (...) {
        QString error = "更新图像时发生未知异常";
        qCritical() << error;
        emit errorOccurred(error);
    }
}
