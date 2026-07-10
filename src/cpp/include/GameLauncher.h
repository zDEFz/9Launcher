#pragma once

#include <QObject>
#include <QVariantMap>
#include <QVariantList>

struct GameInfo {
    QString gamePath;
    QString gameCWD;
    QString gameName;
    QString gameIcon;
};

class GameLauncher : public QObject {
    Q_OBJECT
public:
    explicit GameLauncher(QObject *parent = nullptr);

    Q_INVOKABLE bool launchGame(const QString &gamePath, const QString &gameCWD, const QString &gameName, const QString &gameIcon, const bool &isPC98, const QVariantMap &envVars, const QString &winePath);
    Q_INVOKABLE bool launchWithThcrap(const QString &configPath, const QString &gamePath, const QString &gameCWD, const QString &gameName, const QString &gameIcon, const QVariantMap &envVars);

    // Scans the common install locations (Steam compatibilitytools.d, official
    // Proton under steamapps/common, and this app's own downloaded GE-Proton
    // builds) for wine binaries. Each entry is {"name": ..., "path": ...}.
    Q_INVOKABLE QVariantList listWineInstallations();

    bool LaunchThread(const QString &gamePath, const QString &gameCWD, const QString &gameName, const QString &gameIcon, const QVariantMap &envVars, const QString &winePath);
    bool LaunchThcrapThread(const QString &configPath, const QString &gamePath, const QString &gameCWD, const QString &gameName, const QString &gameIcon, const QVariantMap &envVars);
    bool LaunchPC98Thread(const QString &gamePath, const QString &gameName, const QString &gameIcon, const QVariantMap &envVars, const QString &winePath);

    bool CheckGameRunning();

    GameInfo GetCurrentGameInfo();

private:
    const QString GetWinePathFromSettings(const QString &winePath = QString());
    const QString GetDosboxXPathFromSettings();
    bool LaunchLinux(const QString &gamePath, const QString &gameCWD, const QVariantMap &envVars, const QString &winePath);
    bool Launch_PC98(const QString &gamePath, const QVariantMap &envVars, const QString &winePath);
    bool LaunchWindows(const QString &gamePath, const QString &gameCWD, const QVariantMap &envVars);
};
