#include "filedialoghelper.h"
#include <QFileDialog>
#include <QWidget>

FileDialogHelper::FileDialogHelper(QObject *parent)
    : QObject(parent)
{
}

QString FileDialogHelper::openNiftiFile()
{
    return QFileDialog::getOpenFileName(
        nullptr,
        QStringLiteral("打开核磁文件"),
        QString(),
        QStringLiteral("NIfTI 文件 (*.nii *.nii.gz *.hdr *.img);;所有文件 (*.*)")
    );
}

QString FileDialogHelper::openDicomDirectory()
{
    return QFileDialog::getExistingDirectory(
        nullptr,
        QStringLiteral("打开 DICOM 序列目录")
    );
}
