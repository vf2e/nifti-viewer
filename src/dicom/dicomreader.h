#ifndef DICOMREADER_H
#define DICOMREADER_H

#include <QObject>
#include <QImage>
#include <QString>
#include <QVector3D>
#include <QFileInfo>
#include <QDateTime>
#include <string>

#include <itkImage.h>
#include <itkImageSeriesReader.h>
#include <itkGDCMImageIO.h>
#include <itkGDCMSeriesFileNames.h>
#include <itkMetaDataDictionary.h>
#include <itkMetaDataObject.h>
#include <itkOrientImageFilter.h>
#include <itkSpatialOrientation.h>
#include <itkExtractImageFilter.h>
#include <itkResampleImageFilter.h>
#include <itkRescaleIntensityImageFilter.h>
#include <itkCastImageFilter.h>
#include <itkFlipImageFilter.h>
#include <itkNiftiImageIO.h>
#include <itkImageFileReader.h>
#include <itkMinimumMaximumImageCalculator.h>
#include <itkIntensityWindowingImageFilter.h>

class DicomReader : public QObject {
    Q_OBJECT

public:
    explicit DicomReader(QObject *parent = nullptr);
    ~DicomReader();

    Q_INVOKABLE bool loadData(const QString& path);

    Q_INVOKABLE QImage getAxialSlice(int slice);
    Q_INVOKABLE QImage getCoronalSlice(int slice);
    Q_INVOKABLE QImage getSagittalSlice(int slice);

    Q_INVOKABLE int getWidth() const { return m_width; }
    Q_INVOKABLE int getHeight() const { return m_height; }
    Q_INVOKABLE int getDepth() const { return m_depth; }
    Q_INVOKABLE QString getPatientName() const { return m_patientName; }
    Q_INVOKABLE QString getStudyDate() const { return m_studyDate; }
    Q_INVOKABLE bool isLoaded() const { return m_loaded; }
    Q_INVOKABLE QString getFileFormat() const { return m_fileFormat; }

    Q_INVOKABLE QVector3D getPhysicalCoordinates(double normX, double normY, double normZ);
    Q_INVOKABLE QVector3D getSpacing() const;
    Q_INVOKABLE QVector3D getOrigin() const;

    Q_PROPERTY(int width READ getWidth NOTIFY dataChanged)
    Q_PROPERTY(int height READ getHeight NOTIFY dataChanged)
    Q_PROPERTY(int depth READ getDepth NOTIFY dataChanged)
    Q_PROPERTY(QString patientName READ getPatientName NOTIFY dataChanged)
    Q_PROPERTY(QString studyDate READ getStudyDate NOTIFY dataChanged)
    Q_PROPERTY(bool loaded READ isLoaded NOTIFY dataChanged)
    Q_PROPERTY(QString fileFormat READ getFileFormat NOTIFY dataChanged)

    QVector3D getCoordinatesByMatrixRaw(double normX, double normY, double normZ);
    QVector3D getIJKFromRAS(double rasX, double rasY, double rasZ);

signals:
    void dataChanged();
    void errorOccurred(const QString& errorMessage);

private:
    using PixelType = float;
    using ImageType = itk::Image<PixelType, 3>;
    using Image2DType = itk::Image<PixelType, 2>;

    using DicomSeriesReaderType = itk::ImageSeriesReader<ImageType>;
    using FileReaderType = itk::ImageFileReader<ImageType>;
    using NamesGeneratorType = itk::GDCMSeriesFileNames;
    using DicomImageIOType = itk::GDCMImageIO;
    using NiftiImageIOType = itk::NiftiImageIO;

    bool loadDicomSeries(const QString& directory);
    bool loadNiftiFile(const QString& filePath);
    void processLoadedImage(ImageType::Pointer inputImage, const QString& format, const double* affineMatrix);
    void readDicomMetadata(const std::string& filename);
    void calculateRasMatrix(ImageType::Pointer image, double* matrix);

    Image2DType::Pointer extract2DSlice(ImageType::Pointer image, int slice, int axis);
    Image2DType::Pointer resampleSliceToSquarePixels(Image2DType::Pointer inputSlice);
    Image2DType::Pointer correctSliceOrientation(Image2DType::Pointer slice, int plane);
    QVector3D voxelToPhysical(double voxelX, double voxelY, double voxelZ) const;

    ImageType::Pointer m_image;
    double m_rasMatrix[16];

    int m_width, m_height, m_depth;
    QString m_patientName, m_studyDate, m_fileFormat;
    bool m_loaded;

    PixelType m_globalMin;
    PixelType m_globalMax;

    QImage convertITKToQImage(Image2DType::Pointer itkImage, bool flipX, bool flipY);
    QImage extractAndConvertSlice(ImageType::Pointer image, int slice, int axis, bool flipX, bool flipY);

    double m_storedRasMatrix[16];
};

#endif // DICOMREADER_H
