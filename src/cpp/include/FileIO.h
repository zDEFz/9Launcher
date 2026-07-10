#pragma once

#include <QObject>
#include <QString>

class FileIO : public QObject {
    Q_OBJECT
public:
    explicit FileIO(QObject *parent = nullptr);

    Q_INVOKABLE bool write(const QString &filePath, const QString &data);

    Q_INVOKABLE QString read(const QString &filePath);

    Q_INVOKABLE bool exists(const QString &filePath);

    Q_INVOKABLE QString toLocalFile(const QString &filePath);

    // Resolves a "file://" URL or a plain OS path to a local filesystem path,
    // trimming stray whitespace/line endings (e.g. from a pasted path). QUrl
    // mis-parses plain paths (a Windows "C:\..." path reads as scheme "c"), so
    // only actual file:// URLs are routed through it.
    static QString resolveLocalPath(const QString &path);
};