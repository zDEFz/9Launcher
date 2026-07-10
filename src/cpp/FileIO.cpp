#include "FileIO.h"
#include <QFile>
#include <QUrl>
#include <QTextStream>
#include <QDir>

FileIO::FileIO(QObject *parent) : QObject(parent) {}

QString FileIO::resolveLocalPath(const QString &path) {
    const QString trimmed = path.trimmed();
    return trimmed.startsWith(QLatin1String("file://")) ? QUrl(trimmed).toLocalFile() : trimmed;
}

bool FileIO::write(const QString &filePath, const QString &data) {
    QString localPath = FileIO::resolveLocalPath(filePath);
    QFile file(localPath);

    // Check if directory exists, create it if it doesn't
    QFileInfo fileInfo(file);
    QDir dir = fileInfo.dir();
    if (!dir.exists()) {
        dir.mkpath(".");
    }

    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        qWarning() << "Could not open file for writing:" << filePath;
        return false;
    }

    QTextStream out(&file);
    out << data;
    file.close();
    return true;
}

QString FileIO::read(const QString &filePath) {
    QString localPath = FileIO::resolveLocalPath(filePath);
    QFile file(localPath);

    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qWarning() << "Could not open file for reading:" << filePath;
        return QString();
    }

    QTextStream in(&file);
    QString content = in.readAll();

    file.close();
    return content;
}

bool FileIO::exists(const QString &path) {
    return QFile::exists(FileIO::resolveLocalPath(path));
}

QString FileIO::toLocalFile(const QString &path) {
    return FileIO::resolveLocalPath(path);
}
