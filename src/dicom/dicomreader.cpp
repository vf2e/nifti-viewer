#include "dicomreader.h"
#include <itkCastImageFilter.h>
#include <itkResampleImageFilter.h>
#include <itkLinearInterpolateImageFunction.h>
#include <QDebug>
#include <QFileInfo>
#include <QDir>
#include <cmath>
#include <itkRescaleIntensityImageFilter.h>
#include <itkMetaDataObject.h>
#include <itkImage.h>
#include <itkOrientImageFilter.h>
#include <itkFlipImageFilter.h>
#include <itkExtractImageFilter.h>
#include <vector>
#include <sstream>
#include <itksys/SystemTools.hxx>
#include <QFile>
#include <cstring>
#include <algorithm>
#include <QMatrix4x4>
#include <QVector3D>
#include <QRegularExpression>

DicomReader::DicomReader(QObject *parent)
    : QObject(parent)
    , m_width(0), m_height(0), m_depth(0)
    , m_loaded(false)
    , m_fileFormat("")
{
    std::fill(m_rasMatrix, m_rasMatrix + 16, 0.0);
    m_rasMatrix[0] = m_rasMatrix[5] = m_rasMatrix[10] = m_rasMatrix[15] = 1.0;
}

DicomReader::~DicomReader() {}

bool DicomReader::loadData(const QString& path) {
    try {
        qDebug() << "尝试加载路径:" << path;

        QFileInfo fileInfo(path);
        if (!fileInfo.exists()) {
            emit errorOccurred("路径不存在: " + path);
            return false;
        }

        m_loaded = false;

        if (fileInfo.isDir()) {
            qDebug() << "检测到目录，尝试作为DICOM序列加载";
            if (!loadDicomSeries(path)) {
                return false;
            }
        } else {
            QString suffix = fileInfo.suffix().toLower();
            if (suffix == "nii" || suffix == "gz" || suffix == "hdr" || suffix == "img") {
                if (suffix == "gz" && !fileInfo.fileName().endsWith(".nii.gz", Qt::CaseInsensitive)) {
                    emit errorOccurred("不支持的文件格式: " + suffix);
                    return false;
                }
                qDebug() << "正在作为NIfTI文件加载";
                if (!loadNiftiFile(path)) {
                    return false;
                }
            } else if (suffix == "dcm" || suffix == "ima") {
                qDebug() << "正在作为单文件DICOM加载";
                if (!loadDicomSeries(QFileInfo(fileInfo.path()).absoluteFilePath())) {
                    return false;
                }
            } else {
                emit errorOccurred("不支持的文件格式: " + suffix);
                return false;
            }
        }

        m_loaded = true;
        emit dataChanged();
        qDebug() << "数据加载成功，格式:" << m_fileFormat;
        return true;

    } catch (const std::exception& ex) {
        QString error = QString("加载发生异常: %1").arg(ex.what());
        qCritical() << error;
        emit errorOccurred(error);
        return false;
    }
}

bool DicomReader::loadDicomSeries(const QString& directory) {
    try {
        qDebug() << "正在从目录加载DICOM序列:" << directory;

        auto namesGenerator = NamesGeneratorType::New();
        namesGenerator->SetUseSeriesDetails(true);
        namesGenerator->SetDirectory(directory.toStdString());

        const auto seriesUIDs = namesGenerator->GetSeriesUIDs();
        if (seriesUIDs.empty()) {
            emit errorOccurred("未找到DICOM序列: " + directory);
            return false;
        }

        auto filenames = namesGenerator->GetFileNames(seriesUIDs[0]);
        if (filenames.empty()) {
            emit errorOccurred("DICOM文件列表为空");
            return false;
        }

        auto reader = DicomSeriesReaderType::New();
        auto dicomIO = DicomImageIOType::New();
        reader->SetImageIO(dicomIO);
        reader->SetFileNames(filenames);

        try {
            reader->Update();
        } catch (const itk::ExceptionObject& ex) {
            emit errorOccurred(QString("DICOM读取错误: %1").arg(ex.what()));
            return false;
        }

        readDicomMetadata(filenames[0]);

        auto image = reader->GetOutput();

        double rasMatrix[16];
        calculateRasMatrix(image, rasMatrix);

        std::memcpy(m_storedRasMatrix, rasMatrix, 16 * sizeof(double));
        processLoadedImage(image, "DICOM", rasMatrix);
        return true;

    } catch (const itk::ExceptionObject& ex) {
        emit errorOccurred(QString("DICOM加载异常: %1").arg(ex.what()));
        return false;
    }
}

QVector3D DicomReader::getCoordinatesByMatrixRaw(double normX, double normY, double normZ) {
    if (!m_loaded) return QVector3D(0, 0, 0);

    double finalI = normX * (m_width - 1);
    double finalJ = normY * (m_height - 1);
    double finalK = normZ * (m_depth - 1);

    double finalRasX = m_storedRasMatrix[0] * finalI + m_storedRasMatrix[1] * finalJ + m_storedRasMatrix[2] * finalK + m_storedRasMatrix[3];
    double finalRasY = m_storedRasMatrix[4] * finalI + m_storedRasMatrix[5] * finalJ + m_storedRasMatrix[6] * finalK + m_storedRasMatrix[7];
    double finalRasZ = m_storedRasMatrix[8] * finalI + m_storedRasMatrix[9] * finalJ + m_storedRasMatrix[10] * finalK + m_storedRasMatrix[11];

    return QVector3D(finalRasX, finalRasY, finalRasZ);
}

QVector3D DicomReader::getIJKFromRAS(double rasX, double rasY, double rasZ) {
    if (!m_loaded) return QVector3D(0, 0, 0);

    QMatrix4x4 mat(
        m_storedRasMatrix[0], m_storedRasMatrix[1], m_storedRasMatrix[2], m_storedRasMatrix[3],
        m_storedRasMatrix[4], m_storedRasMatrix[5], m_storedRasMatrix[6], m_storedRasMatrix[7],
        m_storedRasMatrix[8], m_storedRasMatrix[9], m_storedRasMatrix[10], m_storedRasMatrix[11],
        0.0f,                 0.0f,                 0.0f,                  1.0f
        );

    bool invertible = false;
    QMatrix4x4 invMat = mat.inverted(&invertible);

    if (!invertible) {
        return QVector3D(0, 0, 0);
    }

    QVector3D indexPos = invMat.map(QVector3D(-rasX, rasY, rasZ));

    qDebug() << "RAS -> IJK" << indexPos.x() << indexPos.y() << indexPos.z();

    return QVector3D(indexPos.x(), indexPos.y(), indexPos.z());
}

bool DicomReader::loadNiftiFile(const QString& filePath) {
    try {
        qDebug() << "========================================";
        qDebug() << "正在加载 NIfTI :" << filePath;
        std::string stdPath;
#ifdef Q_OS_WIN
        stdPath = filePath.toLocal8Bit().constData();
#else
        stdPath = filePath.toStdString();
#endif

        QFile file(filePath);
        if (!file.open(QIODevice::ReadOnly)) {
            emit errorOccurred("无法打开文件，请检查路径或权限");
            return false;
        }
        QByteArray header = file.read(350);
        file.close();

        if (!header.contains("n+1") && !header.contains("ni1") && !header.startsWith("\x1F\x8B")) {
            qWarning() << "警告: 文件头未检测到标准 NIfTI 标识，ITK 可能会失败";
        }

        auto niftiIO = NiftiImageIOType::New();
        niftiIO->SetFileName(stdPath);

        try {
            niftiIO->ReadImageInformation();
        } catch (const itk::ExceptionObject& ex) {
            QString err = QString("IO读取失败: %1").arg(ex.what());
            if (filePath.contains(QRegularExpression("[\\x4e00-\\x9fa5]+"))) {
                err += "\n(提示: 路径包含中文，已尝试修复编码，但如果仍失败，请尝试将文件移至纯英文路径测试)";
            }
            emit errorOccurred(err);
            return false;
        }

        const auto& dict = niftiIO->GetMetaDataDictionary();
        double finalMatrix[16];
        bool matrixFound = false;

        auto GetMetaString = [&](const std::string& key) -> std::string {
            std::string sVal;
            if (itk::ExposeMetaData<std::string>(dict, key, sVal)) return sVal;
            return "";
        };

        double sform_code = 0;
        try { sform_code = std::stod(GetMetaString("sform_code")); } catch(...) {}

        auto ParseVector = [&](const std::string& key, double* out) -> bool {
            std::stringstream ss(GetMetaString(key));
            double v; int i=0;
            while(ss >> v && i<4) out[i++] = v;
            return i==4;
        };

        double sx[4], sy[4], sz[4];
        bool hasSrow = ParseVector("srow_x", sx) && ParseVector("srow_y", sy) && ParseVector("srow_z", sz);

        if (hasSrow) {
            int dimX = niftiIO->GetDimensions(0);
            int dimY = niftiIO->GetDimensions(1);
            int dimZ = niftiIO->GetDimensions(2);

            double m00=sx[0], m01=sx[1], m02=sx[2], m03=sx[3];
            double m10=sy[0], m11=sy[1], m12=sy[2], m13=sy[3];
            double m20=sz[0], m21=sz[1], m22=sz[2], m23=sz[3];

            if (m00 < 0) {
                qDebug() << ">> 检测到 X 轴需翻转 (- -> +)";
                m00 = -m00; m10 = -m10; m20 = -m20;
                m03 = m03 + sx[0] * (dimX - 1); m13 = m13 + sy[0] * (dimX - 1); m23 = m23 + sz[0] * (dimX - 1);
            }
            if (m11 > 0) {
                qDebug() << ">> 检测到 Y 轴需翻转 (+ -> -)";
                m01 = -m01; m11 = -m11; m21 = -m21;
                m03 = m03 + sx[1] * (dimY - 1); m13 = m13 + sy[1] * (dimY - 1); m23 = m23 + sz[1] * (dimY - 1);
            }
            if (m22 > 0) {
                qDebug() << ">> 检测到 Z 轴需翻转 (+ -> -)";
                m02 = -m02; m12 = -m12; m22 = -m22;
                m03 = m03 + sx[2] * (dimZ - 1); m13 = m13 + sy[2] * (dimZ - 1); m23 = m23 + sz[2] * (dimZ - 1);
            }

            finalMatrix[0] = m00; finalMatrix[1] = m01; finalMatrix[2] = m02; finalMatrix[3] = m03;
            finalMatrix[4] = m10; finalMatrix[5] = m11; finalMatrix[6] = m12; finalMatrix[7] = m13;
            finalMatrix[8] = m20; finalMatrix[9] = m21; finalMatrix[10] = m22; finalMatrix[11] = m23;
            finalMatrix[12]= 0.0; finalMatrix[13]= 0.0; finalMatrix[14]= 0.0; finalMatrix[15]= 1.0;

            matrixFound = true;
        }

        if (!matrixFound) {
            qDebug() << ">> 矩阵解析失败，使用 ITK 默认值";
            auto reader = FileReaderType::New();
            reader->SetFileName(stdPath);
            reader->SetImageIO(niftiIO);
            reader->Update();
            calculateRasMatrix(reader->GetOutput(), finalMatrix);
        }

        QString str;
        str += "--- 最终矩阵 ---\n";
        for(int i=0; i<4; i++) {
            str += QString("[%1, %2, %3, %4]\n")
            .arg(finalMatrix[i*4+0], 10, 'f', 6)
                .arg(finalMatrix[i*4+1], 10, 'f', 6)
                .arg(finalMatrix[i*4+2], 10, 'f', 6)
                .arg(finalMatrix[i*4+3], 10, 'f', 6);
        }
        qDebug().noquote() << str;

        auto reader = FileReaderType::New();
        reader->SetFileName(stdPath);
        reader->SetImageIO(niftiIO);
        try {
            reader->Update();
        } catch (const itk::ExceptionObject& ex) {
            emit errorOccurred(QString("像素数据读取失败: %1").arg(ex.what()));
            return false;
        }

        QFileInfo fileInfo(filePath);
        m_patientName = fileInfo.fileName();
        m_studyDate = fileInfo.lastModified().toString("yyyy-MM-dd");

        std::memcpy(m_storedRasMatrix, finalMatrix, 16 * sizeof(double));
        processLoadedImage(reader->GetOutput(), "NIfTI", finalMatrix);
        return true;

    } catch (const std::exception& ex) {
        emit errorOccurred(QString("加载异常: %1").arg(ex.what()));
        return false;
    }
}

void DicomReader::calculateRasMatrix(ImageType::Pointer image, double* matrix) {
    auto origin = image->GetOrigin();
    auto spacing = image->GetSpacing();
    auto direction = image->GetDirection();

    const double lpsToRasSign[3] = { -1.0, -1.0, 1.0 };

    for (unsigned int i = 0; i < 3; ++i) {
        for (unsigned int j = 0; j < 3; ++j) {
            matrix[i * 4 + j] = direction[i][j] * spacing[j] * lpsToRasSign[i];
        }
        matrix[i * 4 + 3] = origin[i] * lpsToRasSign[i];
    }
    matrix[12] = 0.0; matrix[13] = 0.0; matrix[14] = 0.0; matrix[15] = 1.0;
}

void DicomReader::processLoadedImage(ImageType::Pointer inputImage, const QString& format, const double* affineMatrix) {
    Q_UNUSED(affineMatrix)

    if (!inputImage) {
        emit errorOccurred("输入图像数据为空");
        return;
    }

    try {
        using OrientFilterType = itk::OrientImageFilter<ImageType, ImageType>;
        auto orienter = OrientFilterType::New();
        orienter->SetInput(inputImage);
        orienter->SetDesiredCoordinateOrientation(
            itk::SpatialOrientationEnums::ValidCoordinateOrientations::ITK_COORDINATE_ORIENTATION_LPS);
        orienter->SetUseImageDirection(true);

        try {
            orienter->Update();
            m_image = orienter->GetOutput();
        } catch (const itk::ExceptionObject& e) {
            qWarning() << "重定向失败，回退到原始图像:" << e.GetDescription();
            m_image = inputImage;
        }

        using CalculatorType = itk::MinimumMaximumImageCalculator<ImageType>;
        auto calculator = CalculatorType::New();
        calculator->SetImage(m_image);
        calculator->Compute();
        m_globalMin = calculator->GetMinimum();
        m_globalMax = calculator->GetMaximum();

        auto region = m_image->GetLargestPossibleRegion();
        auto size = region.GetSize();
        m_width = size[0];
        m_height = size[1];
        m_depth = size[2];
        m_fileFormat = format;

    } catch (const std::exception& ex) {
        emit errorOccurred(QString("图像处理错误: %1").arg(ex.what()));
    }
}

void DicomReader::readDicomMetadata(const std::string& filename) {
    try {
        using SingleReaderType = itk::ImageFileReader<ImageType>;
        auto metaReader = SingleReaderType::New();
        metaReader->SetFileName(filename);
        metaReader->UpdateOutputInformation();
        auto metaDict = metaReader->GetMetaDataDictionary();
        std::string tempStr;
        if (itk::ExposeMetaData<std::string>(metaDict, "0010|0010", tempStr)) m_patientName = QString::fromStdString(tempStr).trimmed();
        else m_patientName = "Unknown";
        if (itk::ExposeMetaData<std::string>(metaDict, "0008|0020", tempStr)) m_studyDate = QString::fromStdString(tempStr).trimmed();
        else m_studyDate = "Unknown";
    } catch (...) {}
}

QVector3D DicomReader::getPhysicalCoordinates(double normX, double normY, double normZ) {
    if (!m_loaded || !m_image) return QVector3D(0, 0, 0);
    auto size = m_image->GetLargestPossibleRegion().GetSize();

    double voxelX = normX * (size[0] - 1);
    double voxelY = normY * (size[1] - 1);
    double voxelZ = normZ * (size[2] - 1);

    return voxelToPhysical(voxelX, voxelY, voxelZ);
}

QVector3D DicomReader::voxelToPhysical(double voxelX, double voxelY, double voxelZ) const {
    if (!m_loaded || !m_image) return QVector3D(0, 0, 0);

    itk::Point<double, 3> point;
    itk::ContinuousIndex<double, 3> index;
    index[0] = voxelX;
    index[1] = voxelY;
    index[2] = voxelZ;

    m_image->TransformContinuousIndexToPhysicalPoint(index, point);
    return QVector3D(-point[0], -point[1], point[2]);
}

QVector3D DicomReader::getSpacing() const {
    if (!m_loaded || !m_image) return QVector3D(1, 1, 1);
    auto sp = m_image->GetSpacing();
    return QVector3D(sp[0], sp[1], sp[2]);
}

QVector3D DicomReader::getOrigin() const {
    if (!m_loaded || !m_image) return QVector3D(0, 0, 0);
    auto origin = m_image->GetOrigin();
    return QVector3D(origin[0], origin[1], origin[2]);
}

QImage DicomReader::getAxialSlice(int slice) {
    return extractAndConvertSlice(m_image, slice, 2, true, true);
}

QImage DicomReader::getCoronalSlice(int slice) {
    return extractAndConvertSlice(m_image, slice, 1, true, false);
}

QImage DicomReader::getSagittalSlice(int slice) {
    return extractAndConvertSlice(m_image, slice, 0, true, false);
}

QImage DicomReader::extractAndConvertSlice(ImageType::Pointer image, int slice, int axis, bool flipX, bool flipY) {
    if (!m_loaded || !image) return QImage();
    auto size = image->GetLargestPossibleRegion().GetSize();
    if (slice < 0 || slice >= static_cast<int>(size[axis])) return QImage();
    try {
        auto slice2D = extract2DSlice(image, slice, axis);
        slice2D = resampleSliceToSquarePixels(slice2D);
        slice2D = correctSliceOrientation(slice2D, axis);
        return convertITKToQImage(slice2D, flipX, flipY);
    } catch (...) { return QImage(); }
}

DicomReader::Image2DType::Pointer DicomReader::extract2DSlice(ImageType::Pointer image, int slice, int axis) {
    using ExtractFilterType = itk::ExtractImageFilter<ImageType, Image2DType>;
    auto extractor = ExtractFilterType::New();
    auto region = image->GetLargestPossibleRegion();
    auto index = region.GetIndex();
    auto extractSize = region.GetSize();
    extractSize[axis] = 0;
    index[axis] = slice;
    region.SetSize(extractSize);
    region.SetIndex(index);
    extractor->SetExtractionRegion(region);
    extractor->SetInput(image);
    extractor->SetDirectionCollapseToSubmatrix();
    extractor->Update();
    return extractor->GetOutput();
}

DicomReader::Image2DType::Pointer DicomReader::resampleSliceToSquarePixels(Image2DType::Pointer inputSlice) {
    if (!inputSlice) return nullptr;
    auto spacing = inputSlice->GetSpacing();
    if (std::abs(spacing[0] - spacing[1]) < 0.001) return inputSlice;
    auto size = inputSlice->GetLargestPossibleRegion().GetSize();
    double minSpacing = std::min(spacing[0], spacing[1]);
    double newSpacing[2] = {minSpacing, minSpacing};
    Image2DType::SizeType newSize;
    newSize[0] = static_cast<itk::SizeValueType>(size[0] * spacing[0] / newSpacing[0]);
    newSize[1] = static_cast<itk::SizeValueType>(size[1] * spacing[1] / newSpacing[1]);
    using ResampleFilterType = itk::ResampleImageFilter<Image2DType, Image2DType>;
    auto resampler = ResampleFilterType::New();
    resampler->SetInput(inputSlice);
    resampler->SetSize(newSize);
    resampler->SetOutputSpacing(newSpacing);
    resampler->SetOutputOrigin(inputSlice->GetOrigin());
    resampler->SetOutputDirection(inputSlice->GetDirection());
    resampler->SetInterpolator(itk::LinearInterpolateImageFunction<Image2DType, double>::New());
    resampler->SetDefaultPixelValue(0);
    resampler->Update();
    return resampler->GetOutput();
}

DicomReader::Image2DType::Pointer DicomReader::correctSliceOrientation(Image2DType::Pointer slice, int plane) {
    Q_UNUSED(plane)
    if (!slice) return nullptr;
    using FlipFilterType = itk::FlipImageFilter<Image2DType>;
    auto flipper = FlipFilterType::New();
    flipper->SetInput(slice);
    FlipFilterType::FlipAxesArrayType flipAxes;
    flipAxes.Fill(false);
    if (flipAxes[0] || flipAxes[1]) {
        flipper->SetFlipAxes(flipAxes);
        flipper->Update();
        return flipper->GetOutput();
    }
    return slice;
}

QImage DicomReader::convertITKToQImage(Image2DType::Pointer itkImage, bool flipX, bool flipY) {
    if (!itkImage) return QImage();

    using WindowFilterType = itk::IntensityWindowingImageFilter<Image2DType, Image2DType>;
    auto windowFilter = WindowFilterType::New();
    windowFilter->SetInput(itkImage);
    windowFilter->SetWindowMinimum(m_globalMin);
    windowFilter->SetWindowMaximum(m_globalMax);
    windowFilter->SetOutputMinimum(0);
    windowFilter->SetOutputMaximum(255);

    try {
        windowFilter->Update();
    } catch (...) {
        return QImage();
    }

    using CastFilterType = itk::CastImageFilter<Image2DType, itk::Image<unsigned char, 2>>;
    auto caster = CastFilterType::New();
    caster->SetInput(windowFilter->GetOutput());
    caster->Update();

    auto finalImage = caster->GetOutput();
    auto size = finalImage->GetLargestPossibleRegion().GetSize();

    QImage qImage(size[0], size[1], QImage::Format_Grayscale8);
    for (int y = 0; y < size[1]; ++y) {
        std::memcpy(qImage.scanLine(y), finalImage->GetBufferPointer() + y * size[0], size[0]);
    }

    return qImage.mirrored(flipX, flipY);
}
