#include <QtDebug>
#include <QUrl>
#include <QString>
#include <QStringList>
#include <QThread>
#include <QProcess>
#include <QStandardPaths>
#include <QFileInfo>
#include <QDir>
#include <QSet>
#include <qstringview.h>
#ifdef Q_OS_LINUX
#include <unistd.h>
#endif

#include "RPC.h"
#include "GameLauncher.h"
#include "AppSettings.h"
#include "FileIO.h"

static AppSettings settings("wearr", "NineLauncher");

static bool launched = false;

static GameInfo currentGameInfo;

// Starts from the system environment and applies the user's per-game overrides
// (e.g. QT_QPA_PLATFORM=xcb) on top of it.
static QProcessEnvironment buildEnvironment(const QVariantMap &envVars) {
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    for (auto it = envVars.constBegin(); it != envVars.constEnd(); ++it) {
        env.insert(it.key(), it.value().toString());
    }
    return env;
}

// Resolves a wine/Proton install directory to its actual wine binary. Covers
// both the "files/" layout GE-Proton and most community builds use, and the
// older "dist/" layout some Proton builds still ship.
static QString resolveWineBinary(const QString &dirPath) {
    static const QStringList candidates = {
        "files/bin/wine64", "files/bin/wine",
        "dist/bin/wine64", "dist/bin/wine",
    };
    for (const QString &candidate : candidates) {
        const QString candidatePath = dirPath + "/" + candidate;
        if (QFileInfo::exists(candidatePath)) {
            return candidatePath;
        }
    }
    return QString();
}

GameLauncher::GameLauncher(QObject *parent) : QObject(parent) {}

bool GameLauncher::LaunchThread(const QString &gamePath, const QString &gameCWD, const QString &gameName, const QString &gameIcon, const QVariantMap &envVars, const QString &winePath)
{
    RPC rpc = RPC();
    rpc.setRPC("Playing " + gameName.toStdString(), gameIcon.toStdString(), gameName.toStdString());

    currentGameInfo.gamePath = gamePath;
    currentGameInfo.gameCWD = gameCWD;
    currentGameInfo.gameName = gameName;
    currentGameInfo.gameIcon = gameIcon;

    #ifdef Q_OS_LINUX
    bool launch = LaunchLinux(gamePath, gameCWD, envVars, winePath);
    rpc.setRPC("In the main menu");
    return launch;
    #endif
    #ifdef Q_OS_WINDOWS
    bool launch = LaunchWindows(gamePath, gameCWD, envVars);
    rpc.setRPC("In the main menu");
    return launch;
    #endif
    qCritical() << "Platform not supported! Please make an issue on the Github.";
    return false;
}

bool GameLauncher::LaunchPC98Thread(const QString &gamePath, const QString &gameName, const QString &gameIcon, const QVariantMap &envVars, const QString &winePath)
{
    RPC rpc = RPC();
    rpc.setRPC("Playing " + gameName.toStdString(), gameIcon.toStdString(), gameName.toStdString());

    currentGameInfo.gamePath = gamePath;
    currentGameInfo.gameCWD = NULL;
    currentGameInfo.gameName = gameName;
    currentGameInfo.gameIcon = gameIcon;

    #ifdef Q_OS_LINUX
    bool launch = Launch_PC98(gamePath, envVars, winePath);
    rpc.setRPC("In the main menu");
    return launch;
    #endif
    #ifdef Q_OS_WINDOWS
    bool launch = Launch_PC98(gamePath, envVars, winePath);
    #endif
    return false;
}

GameInfo GameLauncher::GetCurrentGameInfo()
{
    return currentGameInfo;
}

bool GameLauncher::CheckGameRunning()
{
    return launched;
}

Q_INVOKABLE bool GameLauncher::launchGame(const QString &gamePath, const QString &gameCWD, const QString &gameName, const QString &gameIcon, const bool &isPC98, const QVariantMap &envVars, const QString &winePath)
{
    const QString localPath = FileIO::resolveLocalPath(gamePath);
    const QString localCWD = FileIO::resolveLocalPath(gameCWD);
    const QString localWinePath = FileIO::resolveLocalPath(winePath);

    // Run LaunchThread in a separate thread
    QThread *thread = new QThread;
    connect(thread, &QThread::started, [=, this]() {
        if (CheckGameRunning())
        {
            qCritical() << "[9L] Game is already running!";
            thread->quit();
            return;
        }

        if (isPC98) {
            if (!LaunchPC98Thread(localPath, gameName, gameIcon, envVars, localWinePath)) {
                qCritical() << "[9L] Failed to launch game!";
            }
        } else {
            if (!LaunchThread(localPath, localCWD, gameName, gameIcon, envVars, localWinePath))
            {
                qCritical() << "[9L] Failed to launch game!";
            }
        }

        thread->quit();
    });
    connect(thread, &QThread::finished, thread, &QThread::deleteLater);
    thread->start();

    return true;
}

Q_INVOKABLE bool GameLauncher::launchWithThcrap(const QString &configPath, const QString &gamePath, const QString &gameCWD, const QString &gameName, const QString &gameIcon, const QVariantMap &envVars)
{
    const QString localConfigPath = FileIO::resolveLocalPath(configPath);
    const QString localPath = FileIO::resolveLocalPath(gamePath);
    const QString localCWD = FileIO::resolveLocalPath(gameCWD);

    QThread *thread = new QThread;
    connect(thread, &QThread::started, [=, this]() {
        if (!LaunchThcrapThread(localConfigPath, localPath, localCWD, gameName, gameIcon, envVars))
        {
            qCritical() << "[9L] Failed to launch game with thcrap!";
        }

        thread->quit();
    });
    connect(thread, &QThread::finished, thread, &QThread::deleteLater);
    thread->start();

    return true;
}

bool GameLauncher::LaunchThcrapThread(const QString &configPath, const QString &gamePath, const QString &gameCWD, const QString &gameName, const QString &gameIcon, const QVariantMap &envVars)
{
    currentGameInfo.gamePath = gamePath;
    currentGameInfo.gameCWD = gameCWD;
    currentGameInfo.gameName = gameName;
    currentGameInfo.gameIcon = gameIcon;

    QString thcrapDir = configPath;
    thcrapDir = thcrapDir.left(thcrapDir.lastIndexOf("/config/"));
    QString thcrapLoaderPath = thcrapDir + "/bin/thcrap_loader.exe";

    QProcess process;
    process.setProgram(thcrapLoaderPath);
    process.setArguments({configPath, gamePath});
    process.setWorkingDirectory(gameCWD);
    process.setProcessEnvironment(buildEnvironment(envVars));

    process.start();
    if (!process.waitForStarted()) {
        qCritical() << "[9L] Failed to start thcrap_loader!";
        QByteArray stdOut = process.readAllStandardOutput();
        QByteArray stdErr = process.readAllStandardError();
        qDebug() << "stdout:" << stdOut;
        qDebug() << "stderr:" << stdErr;

        launched = false;
        return false;
    }

    launched = true;

    process.waitForFinished(-1);

    launched = false;

    return true;
}

bool GameLauncher::LaunchWindows(const QString &gamePath, const QString &gameCWD, const QVariantMap &envVars) {
    qInfo() << "Launching Game...";

    QProcess process;
    process.setProgram(gamePath);
    process.setWorkingDirectory(gameCWD);
    process.setProcessEnvironment(buildEnvironment(envVars));

    process.start();

    if (!process.waitForStarted()) {
        qCritical() << "Failed to start the game process!";
        return false;
    }

    launched = true;

    process.waitForFinished(-1);

    launched = false;

    return true;
};

const QString GameLauncher::GetWinePathFromSettings(const QString &winePath) {
    if (!winePath.isEmpty()) {
        // Accept either the wine binary itself or a Proton install directory
        // (e.g. a Steam compatibility tool folder).
        QFileInfo info(winePath);
        if (info.isDir()) {
            const QString resolved = resolveWineBinary(info.filePath());
            if (!resolved.isEmpty()) {
                return resolved;
            }
        }
        return winePath;
    }
    QString option = settings.value("wine").toString();
    if (option == "system" || option == "") {
        return "wine";
    }
    QString appData = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    return appData + "/proton/GE-Proton" + option + "/files/bin/wine";
}

Q_INVOKABLE QVariantList GameLauncher::listWineInstallations() {
    QVariantList results;

    const QString appData = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    const QString home = QDir::homePath();

    // Directories whose immediate subfolders are each a candidate wine/Proton
    // install. steamapps/common also contains regular (non-Proton) games, so
    // those are filtered by name below.
    const QStringList scanDirs = {
        appData + "/proton",
        home + "/.steam/root/compatibilitytools.d",
        home + "/.local/share/Steam/compatibilitytools.d",
        home + "/.steam/steam/compatibilitytools.d",
        "/usr/share/steam/compatibilitytools.d",
        home + "/.steam/steam/steamapps/common",
        home + "/.local/share/Steam/steamapps/common",
    };

    QSet<QString> seenPaths;
    for (const QString &scanDir : scanDirs) {
        QDir dir(scanDir);
        if (!dir.exists()) {
            continue;
        }

        const bool isSteamCommon = scanDir.endsWith("steamapps/common");
        const QStringList entries = dir.entryList(QDir::Dirs | QDir::NoDotAndDotDot);
        for (const QString &entryName : entries) {
            if (isSteamCommon && !entryName.contains("Proton", Qt::CaseInsensitive)) {
                continue;
            }

            const QString resolved = resolveWineBinary(dir.filePath(entryName));
            if (resolved.isEmpty() || seenPaths.contains(resolved)) {
                continue;
            }

            seenPaths.insert(resolved);
            QVariantMap item;
            item["name"] = entryName;
            item["path"] = resolved;
            results.append(item);
        }
    }

    return results;
}

const QString GameLauncher::GetDosboxXPathFromSettings() {
    QString option = settings.value("dosbox-x").toString();
    if (option == "system" || option == "") {
        return "dosbox-x";
    }
    if (option == "flatpak") {
        return "com.dosbox_x.DOSBox-X";
    }
    QString appData = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    return appData + "/dosbox-x/mingw-build/mingw-sdl2/dosbox-x.exe";
}

bool GameLauncher::LaunchLinux(const QString &gamePath, const QString &gameCWD, const QVariantMap &envVars, const QString &winePath) {
    qInfo() << "Launching Game...";

    QProcess process;
    QString resolvedWinePath = GetWinePathFromSettings(winePath);
    const bool useGamescope = settings.value("gamescope", false).toBool();
    QStringList arguments;

    if (useGamescope) {
        process.setProgram("gamescope");
        arguments << "--" << resolvedWinePath << gamePath;
    } else {
        process.setProgram(resolvedWinePath);
        arguments << gamePath;
    }

    process.setArguments(arguments);
    process.setWorkingDirectory(gameCWD);

    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    env.insert("LANG", "ja_JP.UTF-8");
    // Pin wineserver to the one shipped next to the resolved wine binary, so a
    // stale/different-version wineserver already running (or one found via
    // PATH) can't cause a "wine client error: version mismatch".
    const QString wineserverPath = QFileInfo(resolvedWinePath).absolutePath() + "/wineserver";
    if (QFileInfo::exists(wineserverPath)) {
        env.insert("WINESERVER", wineserverPath);
    }
    for (auto it = envVars.constBegin(); it != envVars.constEnd(); ++it) {
        env.insert(it.key(), it.value().toString());
    }
    process.setProcessEnvironment(env);
    process.setProcessChannelMode(QProcess::MergedChannels);

    qDebug() << process.program() << arguments.join(" ");
    process.start();
    if (!process.waitForStarted()) {
        qCritical() << "Failed to start the game process!" << process.errorString();
        return false;
    }

    launched = true;

    process.waitForFinished(-1);

    qDebug() << process.readAll();
    qDebug() << "Exit code:" << process.exitCode();

    launched = false;

    return true;
}

bool GameLauncher::Launch_PC98(const QString &gamePath, const QVariantMap &envVars, const QString &winePath) {
    qInfo() << "Launching game";

    QProcess process;
    QString dosboxXSetting = settings.value("dosbox-x").toString();
    QString dosboxPath = GetDosboxXPathFromSettings();
    QList<QString> args = {
        "-machine",
        "pc98",
        "-set",
        "cycles=35620",
        "-nopromptfolder",
        "-c",
        "IMGMOUNT A: " + gamePath,
        "-c",
        "A:",
        "-c",
        "game",
    };
#ifndef _WIN32
    if (dosboxXSetting == "flatpak") {
        process.setProgram("/usr/bin/flatpak");
        args.emplaceFront(GetDosboxXPathFromSettings());
        args.emplaceFront("run");
    } else {
        if (dosboxXSetting == "wine") {
            process.setProgram(GetWinePathFromSettings(winePath));
            args.emplaceFront(GetDosboxXPathFromSettings());
        } else {
            process.setProgram(dosboxPath);
        }
    }


#else
    process.setProgram(GetDosboxXPathFromSettings());
#endif

    process.setArguments(args);
    process.setProcessChannelMode(QProcess::MergedChannels);
    process.setProcessEnvironment(buildEnvironment(envVars));
    process.start();
    qDebug() << process.program() << args.join(" ");
    if (!process.waitForStarted()) {
        qCritical() << "Failed to start the game process!";
        qCritical() << "Launch arguments: " << args.join(" ");
        return false;
    }

    launched = true;

    process.waitForFinished(-1);

    qDebug() << process.readAll();
    qDebug() << "Exit code:" << process.exitCode();

    launched = false;

    return true;
}
