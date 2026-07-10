#pragma once

#include <QObject>
#include <QVariantMap>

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

    Q_INVOKABLE bool launchGame(const QString &gamePath, const QString &gameCWD, const QString &gameName, const QString &gameIcon, const bool &isPC98, const QVariantMap &envVars);
    Q_INVOKABLE bool launchWithThcrap(const QString &configPath, const QString &gamePath, const QString &gameCWD, const QString &gameName, const QString &gameIcon, const QVariantMap &envVars);

    bool LaunchThread(const QString &gamePath, const QString &gameCWD, const QString &gameName, const QString &gameIcon, const QVariantMap &envVars);
    bool LaunchThcrapThread(const QString &configPath, const QString &gamePath, const QString &gameCWD, const QString &gameName, const QString &gameIcon, const QVariantMap &envVars);
    bool LaunchPC98Thread(const QString &gamePath, const QString &gameName, const QString &gameIcon, const QVariantMap &envVars);

    bool CheckGameRunning();

    GameInfo GetCurrentGameInfo();

private:
    const QString GetWinePathFromSettings();
    const QString GetDosboxXPathFromSettings();
    bool LaunchLinux(const QString &gamePath, const QString &gameCWD, const QVariantMap &envVars);
    bool Launch_PC98(const QString &gamePath, const QVariantMap &envVars);
    bool LaunchWindows(const QString &gamePath, const QString &gameCWD, const QVariantMap &envVars);
};
