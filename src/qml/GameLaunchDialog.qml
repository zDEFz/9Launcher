import QtCore
import QtQuick
import QtQuick.Layouts
import QtQuick.Controls.Material
import QtQuick.Dialogs
import FileIO 1.0
import GameLauncher 1.0
import "main.js" as Core

import MMaterial as MMaterial
import MMaterial.UI as UI
import MMaterial.Controls as Controls
import MMaterial.Controls.Inputs as Inputs
import MMaterial.Media as Media
import MMaterial.Controls.Dialogs

Dialog {
    id: control

    signal gameRemoved()

    property var gameItem: ({})
    property bool isPC98: false
    property var envRows: []
    property var wineOptions: []
    property int wineSelectedIndex: 0
    property bool wineDropdownOpen: false
    property bool advancedOpen: false

    title: qsTr("Launch ") + gameItem.en_title
    width: 650
    anchors.centerIn: parent
    modal: true
    showXButton: true

    onOpened: {
        pathField.text = control.getInstalledPath();
        envRows = control.getEnvVars();

        const winePath = control.getWinePath();
        wineOptions = control.buildWineOptions();
        wineField.text = winePath;
        wineSelectedIndex = control.wineOptionIndexForPath(winePath);
        wineDropdownOpen = false;
    }

    // Detected wine/Proton installs, bookended by "use the global default"
    // and a "Custom Path" entry that falls back to the manual text field.
    function buildWineOptions() {
        const detected = gameLauncher.listWineInstallations();
        const options = [{ name: qsTr("Default (Settings)"), path: "" }];
        for (let i = 0; i < detected.length; i++) {
            options.push({ name: detected[i].name, path: detected[i].path });
        }
        options.push({ name: qsTr("Custom Path..."), path: null });
        return options;
    }

    function wineOptionIndexForPath(path) {
        for (let i = 0; i < wineOptions.length - 1; i++) {
            if (wineOptions[i].path === path) return i;
        }
        return wineOptions.length - 1;
    }

    function getInstalledPath() {
        const installedJSON = JSON.parse(fileIO.read(StandardPaths.writableLocation(StandardPaths.AppDataLocation) + "/installed.json"));
        const gameItemData = installedJSON.installed.filter(game => game.game_id === gameItem.game_id)[0];

        return gameItemData ? fileIO.toLocalFile(gameItemData.path) : "";
    }

    function setInstalledPath(newPath) {
        const appDataPath = StandardPaths.writableLocation(StandardPaths.AppDataLocation);
        const installedJSON = JSON.parse(fileIO.read(appDataPath + "/installed.json"));
        const gameItemData = installedJSON.installed.filter(game => game.game_id === gameItem.game_id)[0];

        if (gameItemData == null) {
            console.log(gameItem.game_id + " is not installed but setInstalledPath was called! This is a bug.");
            return;
        }

        gameItemData.path = newPath;
        fileIO.write(appDataPath + "/installed.json", JSON.stringify(installedJSON));
    }

    function getEnvVars() {
        const installedJSON = JSON.parse(fileIO.read(StandardPaths.writableLocation(StandardPaths.AppDataLocation) + "/installed.json"));
        const gameItemData = installedJSON.installed.filter(game => game.game_id === gameItem.game_id)[0];
        const env = gameItemData && gameItemData.env ? gameItemData.env : {};

        return Object.keys(env).map(name => ({ name: name, value: env[name] }));
    }

    function setEnvVars(rows) {
        const appDataPath = StandardPaths.writableLocation(StandardPaths.AppDataLocation);
        const installedJSON = JSON.parse(fileIO.read(appDataPath + "/installed.json"));
        const gameItemData = installedJSON.installed.filter(game => game.game_id === gameItem.game_id)[0];

        if (gameItemData == null) {
            console.log(gameItem.game_id + " is not installed but setEnvVars was called! This is a bug.");
            return;
        }

        const env = {};
        rows.forEach(row => {
            const name = row.name.trim();
            if (name !== "") env[name] = row.value;
        });

        gameItemData.env = env;
        fileIO.write(appDataPath + "/installed.json", JSON.stringify(installedJSON));
    }

    function getWinePath() {
        const installedJSON = JSON.parse(fileIO.read(StandardPaths.writableLocation(StandardPaths.AppDataLocation) + "/installed.json"));
        const gameItemData = installedJSON.installed.filter(game => game.game_id === gameItem.game_id)[0];

        return gameItemData && gameItemData.winePath ? fileIO.toLocalFile(gameItemData.winePath) : "";
    }

    function setWinePath(newPath) {
        const appDataPath = StandardPaths.writableLocation(StandardPaths.AppDataLocation);
        const installedJSON = JSON.parse(fileIO.read(appDataPath + "/installed.json"));
        const gameItemData = installedJSON.installed.filter(game => game.game_id === gameItem.game_id)[0];

        if (gameItemData == null) {
            console.log(gameItem.game_id + " is not installed but setWinePath was called! This is a bug.");
            return;
        }

        gameItemData.winePath = newPath;
        fileIO.write(appDataPath + "/installed.json", JSON.stringify(installedJSON));
    }

    function launchGame() {
        const installedJSON = JSON.parse(fileIO.read(StandardPaths.writableLocation(StandardPaths.AppDataLocation) + "/installed.json"));
        const gameItemData = installedJSON.installed.filter(game => game.game_id === gameItem.game_id)[0];

        if (gameItemData == null) {
            console.log(gameItem.game_id + " is not installed but launchGame was called! This is a bug.");
            return;
        }

        const path = gameItemData.path;
        const cwd = path.substring(0, path.lastIndexOf("/"));

        gameLauncher.launchGame(path, cwd, gameItem.en_title, gameItem.game_id, isPC98, gameItemData.env || {}, gameItemData.winePath || "");
        control.close();
    }

    function launchWithThcrap() {
        const appDataPath = StandardPaths.writableLocation(StandardPaths.AppDataLocation)
        const installedJSON = JSON.parse(fileIO.read(appDataPath + "/installed.json"));
        const gameItemData = installedJSON.installed.filter(game => game.game_id === gameItem.game_id)[0];

        if (gameItemData == null) {
            console.log(gameItem.game_id + " is not installed but launchWithThcrap was called! This is a bug.");
            return;
        }

        const path = gameItemData.path;
        const cwd = path.substring(0, path.lastIndexOf("/"));
        const configPath = appDataPath + "/thcrap/config/" + gameItem.game_id + ".js"

        if (!fileIO.exists(configPath)) {
            console.log("No thcrap config found for " + gameItem.game_id);
            return;
        }

        gameLauncher.launchWithThcrap(configPath, path, cwd, gameItem.en_title + " (thcrap)", gameItem.game_id, gameItemData.env || {});
        control.close();
    }

    function removeGame() {
        const appDataPath = StandardPaths.writableLocation(StandardPaths.AppDataLocation);
        const installedJSON = JSON.parse(fileIO.read(appDataPath + "/installed.json"));
        const updatedInstalled = installedJSON.installed.filter(game => game.game_id !== gameItem.game_id);
        installedJSON.installed = updatedInstalled;
        fileIO.write(appDataPath + "/installed.json", JSON.stringify(installedJSON));
        control.gameRemoved();
        removeDialog.close();
        control.close();
    }

    FileIO {
        id: fileIO
    }

    GameLauncher {
        id: gameLauncher
    }

    ThcrapConfigDialog {
        id: thcrapConfigDialog
        gameItem: control.gameItem
        parent: control.parent
    }

    Dialog {

        background: Rectangle {
            border.width: 1
            border.color: "white"
            color: UI.Theme.background.paper
        }

        id: removeDialog
        modal: true
        title: qsTr("Remove Game")
        width: 400
        parent: control.parent
        anchors.centerIn: parent

        contentItem: Label {
            text: qsTr("Are you sure you want to remove this game?")
            color: "white"
        }

        Dialog.DialogCloseButton {
            Layout.preferredWidth: parent.width / 2 - 10
            text: qsTr("Cancel")
            onClicked: removeDialog.close()
        }

        Dialog.DialogButton {
            Layout.preferredWidth: parent.width / 2 - 10
            text: qsTr("Remove")
            onClicked: control.removeGame()
        }
    }

    contentItem: ColumnLayout {
        spacing: UI.Size.pixel16

        Image {
            id: gameImage
            source: gameItem.game_id ? "/nineLauncher/game-images/" + gameItem.game_id + ".png" : ""
            Layout.alignment: Qt.AlignHCenter
            Layout.preferredWidth: 150
            Layout.preferredHeight: 150
            fillMode: Image.PreserveAspectFit
        }

        Inputs.TextField {
            id: pathField
            Layout.fillWidth: true
            placeholderText: qsTr("Path to executable")
            leftIcon.iconData: Media.Icons.light.folderOpen
            leftIcon.interactive: true
            leftIcon.color: UI.Theme.text.secondary.toString()
            rightIcon.iconData: fileIO.exists(text) ? Media.Icons.light.checkCircle : Media.Icons.light.error
            rightIcon.color: (fileIO.exists(text) ? UI.Theme.success.main : UI.Theme.error.main).toString()
            onEditingFinished: {
                text = text.trim();
                control.setInstalledPath(fileIO.toLocalFile(text));
            }
        }

        Connections {
            target: pathField.leftIcon
            function onClicked() { browseDialog.open() }
        }

        FileDialog {
            id: browseDialog
            currentFolder: StandardPaths.standardLocations(StandardPaths.HomeLocation)[0]
            nameFilters: isPC98 ? ["PC-98 Disk Image (*.hdi)"] : ["Executable (*.exe)"]
            onAccepted: {
                pathField.text = fileIO.toLocalFile(browseDialog.currentFile);
                control.setInstalledPath(pathField.text);
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: UI.Size.pixel8

            UI.B2 {
                Layout.fillWidth: true
                text: qsTr("Advanced Settings")
                color: UI.Theme.text.secondary
            }

            Media.Icon {
                size: UI.Size.pixel20
                iconData: Media.Icons.light.keyboardArrowDown
                interactive: true
                color: UI.Theme.text.secondary.toString()
                rotation: control.advancedOpen ? 180 : 0
                onClicked: control.advancedOpen = !control.advancedOpen
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: UI.Size.pixel8
            visible: control.advancedOpen

            UI.B2 {
                text: qsTr("Wine/Proton Version")
                color: UI.Theme.text.secondary
            }

            Rectangle {
                id: wineSelector
                Layout.fillWidth: true
                Layout.preferredHeight: 40
                radius: UI.Size.pixel8
                color: "transparent"
                border.color: UI.Theme.action.disabledBackground

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: UI.Size.pixel12
                    anchors.rightMargin: UI.Size.pixel12
                    spacing: UI.Size.pixel8

                    UI.B2 {
                        Layout.fillWidth: true
                        elide: Text.ElideRight
                        color: UI.Theme.text.primary
                        text: control.wineOptions.length > 0 ? control.wineOptions[control.wineSelectedIndex].name : ""
                    }

                    Media.Icon {
                        size: UI.Size.pixel20
                        iconData: Media.Icons.light.keyboardArrowDown
                        color: UI.Theme.text.secondary.toString()
                        rotation: control.wineDropdownOpen ? 180 : 0
                    }
                }

                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: control.wineDropdownOpen = !control.wineDropdownOpen
                }
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 0
                visible: control.wineDropdownOpen

                Repeater {
                    model: control.wineOptions

                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 36
                        color: index === control.wineSelectedIndex ? UI.Theme.action.selected : "transparent"

                        UI.B2 {
                            anchors.fill: parent
                            anchors.leftMargin: UI.Size.pixel12
                            verticalAlignment: Text.AlignVCenter
                            color: UI.Theme.text.primary
                            text: modelData.name
                        }

                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.PointingHandCursor
                            onClicked: {
                                control.wineSelectedIndex = index;
                                control.wineDropdownOpen = false;

                                const selected = control.wineOptions[index];
                                if (selected.path !== null) {
                                    wineField.text = selected.path;
                                    control.setWinePath(selected.path);
                                }
                            }
                        }
                    }
                }
            }

            Inputs.TextField {
                id: wineField
                Layout.fillWidth: true
                visible: control.wineSelectedIndex === control.wineOptions.length - 1
                placeholderText: qsTr("e.g. /home/user/.local/share/proton-chachyos-native/bin/wine")
                leftIcon.iconData: Media.Icons.light.folderOpen
                leftIcon.interactive: true
                leftIcon.color: UI.Theme.text.secondary.toString()
                rightIcon.iconData: text.trim() === "" ? null : (fileIO.exists(text) ? Media.Icons.light.checkCircle : Media.Icons.light.error)
                rightIcon.color: (fileIO.exists(text) ? UI.Theme.success.main : UI.Theme.error.main).toString()
                onEditingFinished: {
                    text = text.trim();
                    control.setWinePath(text === "" ? "" : fileIO.toLocalFile(text));
                }
            }

            Connections {
                target: wineField.leftIcon
                function onClicked() { wineBrowseDialog.open() }
            }

            FileDialog {
                id: wineBrowseDialog
                currentFolder: StandardPaths.standardLocations(StandardPaths.HomeLocation)[0]
                onAccepted: {
                    wineField.text = fileIO.toLocalFile(wineBrowseDialog.currentFile);
                    control.setWinePath(wineField.text);
                }
            }

            UI.B2 {
                text: qsTr("Environment Variables")
                color: UI.Theme.text.secondary
            }

            Repeater {
                model: control.envRows

                RowLayout {
                    Layout.fillWidth: true
                    spacing: UI.Size.pixel8

                    Inputs.TextField {
                        Layout.preferredWidth: 200
                        placeholderText: qsTr("NAME")
                        text: modelData.name
                        onEditingFinished: {
                            control.envRows[index].name = text.trim();
                            control.setEnvVars(control.envRows);
                        }
                    }

                    Inputs.TextField {
                        Layout.fillWidth: true
                        placeholderText: qsTr("value")
                        text: modelData.value
                        onEditingFinished: {
                            control.envRows[index].value = text;
                            control.setEnvVars(control.envRows);
                        }
                    }

                    Media.Icon {
                        size: UI.Size.pixel20
                        iconData: Media.Icons.light.close
                        interactive: true
                        color: UI.Theme.error.main.toString()
                        onClicked: {
                            control.envRows.splice(index, 1);
                            control.envRows = control.envRows.slice();
                            control.setEnvVars(control.envRows);
                        }
                    }
                }
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: UI.Size.pixel4

                Media.Icon {
                    size: UI.Size.pixel20
                    iconData: Media.Icons.light.addCircle
                    interactive: true
                    color: UI.Theme.text.secondary.toString()
                    onClicked: control.envRows = control.envRows.concat([{ name: "", value: "" }])
                }

                UI.B2 {
                    text: qsTr("Add environment variable")
                    color: UI.Theme.text.secondary
                }
            }
        }
    }

    Dialog.DialogButton {
        text: qsTr("Launch Game")
        onClicked: control.launchGame()
    }

    Dialog.DialogButton {
        text: qsTr("Launch with thcrap")
        fontCapitalization: Font.MixedCase
        onClicked: control.launchWithThcrap()
    }

    Dialog.DialogButton {
        text: qsTr("Configure thcrap")
        fontCapitalization: Font.MixedCase
        onClicked: {
            thcrapConfigDialog.open()
        }
    }

    // Dialog.DialogButton {
    //     text: qsTr("Change Icon")
    //     onClicked: {
    //         // dummy
    //         console.log("Change icon clicked for " + gameItem.en_title);
    //     }
    // }

    Dialog.DialogButton {
        text: qsTr("Remove Game")
        accent: MMaterial.Theme.error
        onClicked: removeDialog.open()
    }
}
