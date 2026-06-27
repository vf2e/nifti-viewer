#ifndef ITKVIWER_H
#define ITKVIWER_H

#include <QObject>
#include <QImage>
#include <QString>
#include <QVariant>
#include "dicomreader.h"

class ITKViwer : public QObject {
    Q_OBJECT

    Q_PROPERTY(QImage axialImage READ getAxialImage NOTIFY imagesUpdated)
    Q_PROPERTY(QImage coronalImage READ getCoronalImage NOTIFY imagesUpdated)
    Q_PROPERTY(QImage sagittalImage READ getSagittalImage NOTIFY imagesUpdated)

    Q_PROPERTY(int axialSlice READ getAxialSlice WRITE setAxialSlice NOTIFY sliceChanged)
    Q_PROPERTY(int coronalSlice READ getCoronalSlice WRITE setCoronalSlice NOTIFY sliceChanged)
    Q_PROPERTY(int sagittalSlice READ getSagittalSlice WRITE setSagittalSlice NOTIFY sliceChanged)

    Q_PROPERTY(int maxAxialSlice READ getMaxAxialSlice NOTIFY dataLoaded)
    Q_PROPERTY(int maxCoronalSlice READ getMaxCoronalSlice NOTIFY dataLoaded)
    Q_PROPERTY(int maxSagittalSlice READ getMaxSagittalSlice NOTIFY dataLoaded)

    Q_PROPERTY(QString patientInfo READ getPatientInfo NOTIFY dataLoaded)
    Q_PROPERTY(bool hasData READ hasData NOTIFY dataLoaded)

public:
    explicit ITKViwer(QObject *parent = nullptr);

    QImage getAxialImage() const { return m_axialImage; }
    QImage getCoronalImage() const { return m_coronalImage; }
    QImage getSagittalImage() const { return m_sagittalImage; }

    int getAxialSlice() const { return m_axialSlice; }
    int getCoronalSlice() const { return m_coronalSlice; }
    int getSagittalSlice() const { return m_sagittalSlice; }

    int getMaxAxialSlice() const { return m_maxAxialSlice; }
    int getMaxCoronalSlice() const { return m_maxCoronalSlice; }
    int getMaxSagittalSlice() const { return m_maxSagittalSlice; }

    QString getPatientInfo() const { return m_patientInfo; }
    bool hasData() const { return m_hasData; }

    Q_INVOKABLE void setImageProvider(QObject *provider);

    Q_INVOKABLE QString getRASCoordinatesString(double normX, double normY, double normZ);
    Q_INVOKABLE QVariantList getRASCoordinatesByMatrix(double normX, double normY, double normZ);
    Q_INVOKABLE QVariantList getIJKCoordinatesByMatrix(double rasX, double rasY, double rasZ);

public slots:
    Q_INVOKABLE void loadDicomFolder(const QString& folderPath);
    Q_INVOKABLE void setAxialSlice(int slice);
    Q_INVOKABLE void setCoronalSlice(int slice);
    Q_INVOKABLE void setSagittalSlice(int slice);
    Q_INVOKABLE void updateAllSlices();

signals:
    void imagesUpdated();
    void sliceChanged();
    void dataLoaded();
    void errorOccurred(const QString& errorMessage);

    void axialImageUpdated();
    void coronalImageUpdated();
    void sagittalImageUpdated();

private slots:
    void onDicomDataChanged();
    void onDicomError(const QString& errorMessage);

private:
    DicomReader m_dicomReader;

    QImage m_axialImage;
    QImage m_coronalImage;
    QImage m_sagittalImage;

    int m_axialSlice;
    int m_coronalSlice;
    int m_sagittalSlice;

    int m_maxAxialSlice;
    int m_maxCoronalSlice;
    int m_maxSagittalSlice;

    QString m_patientInfo;
    bool m_hasData;

    QObject *m_imageProvider;

    void updateImages(int type);
};

#endif // ITKVIWER_H
