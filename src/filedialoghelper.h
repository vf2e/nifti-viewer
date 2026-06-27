#ifndef FILEDIALOGHELPER_H
#define FILEDIALOGHELPER_H

#include <QObject>
#include <QString>

class FileDialogHelper : public QObject {
    Q_OBJECT

public:
    explicit FileDialogHelper(QObject *parent = nullptr);

    Q_INVOKABLE QString openNiftiFile();
    Q_INVOKABLE QString openDicomDirectory();
};

#endif // FILEDIALOGHELPER_H
