import QtQuick 2.6
import Sailfish.Silica 1.0

Page {
    id: page
    allowedOrientations: defaultAllowedOrientations

    SilicaFlickable {
        anchors.fill: parent
        contentHeight: column.height + Theme.paddingLarge

        Column {
            id: column
            width: page.width
            spacing: Theme.paddingLarge

            PageHeader { title: "JellyMusic" }
            Label {
                visible: jellyfin.storageFailed && !jellyfin.connected
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * x
                wrapMode: Text.WordWrap
                color: Theme.errorColor
                text: qsTr("Impossible de lire la session dans Sailfish Secrets. Déverrouillez le téléphone et relancez JellyMusic.")
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * x
                text: jellyfin.connected ? jellyfin.serverUrl
                    : qsTr("Connectez-vous avec un mot de passe ou une clé API. La session est mémorisée sur le téléphone.")
                color: Theme.secondaryColor
                font.pixelSize: Theme.fontSizeSmall
                wrapMode: Text.WordWrap
            }

            TextField {
                id: serverField
                visible: !jellyfin.connected
                width: parent.width
                label: qsTr("Adresse du serveur")
                placeholderText: "http://192.168.1.10:8096"
                text: jellyfin.serverUrl
                inputMethodHints: Qt.ImhUrlCharactersOnly
                EnterKey.onClicked: usernameField.focus = true
            }
            TextField {
                id: usernameField
                visible: !jellyfin.connected
                width: parent.width
                label: qsTr("Utilisateur")
                text: jellyfin.username
                EnterKey.onClicked: passwordField.focus = true
            }
            PasswordField {
                id: passwordField
                visible: !jellyfin.connected
                width: parent.width
                label: qsTr("Mot de passe")
                EnterKey.onClicked: if (loginButton.enabled) loginButton.clicked()
            }

            PasswordField {
                id: apiKeyField
                visible: !jellyfin.connected
                width: parent.width
                label: qsTr("Clé API (optionnel)")
                placeholderText: qsTr("Si renseignée, elle remplace utilisateur + mot de passe")
            }

            Button {
                id: loginButton
                anchors { horizontalCenter: parent.horizontalCenter }
                text: qsTr("Connexion")
                visible: !jellyfin.connected
                enabled: visible && !jellyfin.busy
                         && serverField.text.trim().length > 0
                         && (apiKeyField.text.trim().length > 0
                             || (usernameField.text.trim().length > 0
                                 && passwordField.text.length > 0))
                onClicked: {
                    if (apiKeyField.text.trim().length > 0)
                        jellyfin.loginWithKey(serverField.text, apiKeyField.text)
                    else
                        jellyfin.login(serverField.text, usernameField.text,
                                       passwordField.text)
                }
            }

            SecondaryButton {
                visible: jellyfin.connected
                anchors { horizontalCenter: parent.horizontalCenter }
                text: qsTr("Se déconnecter")
                onClicked: jellyfin.logout()
            }

            // Music library picker: restrict browsing to one folder/library
            // (this compiled Silica has no OptionSelector, see DEVELOPMENT.md)
            Label {
                width: parent.width
                visible: jellyfin.connected && jellyfin.libraries.length > 0
                text: qsTr("Bibliothèque musicale (morceaux, albums, genres)")
                color: Theme.secondaryColor
                font.pixelSize: Theme.fontSizeSmall
            }
            Column {
                width: parent.width
                visible: jellyfin.connected && jellyfin.libraries.length > 0
                spacing: Theme.paddingSmall / 2

                Repeater {
                    model: jellyfin.libraries
                    delegate: SecondaryButton {
                        width: parent.width
                        text: modelData.name
                        highlighted: modelData.itemId === jellyfin.musicLibraryId
                        onClicked: jellyfin.setMusicLibrary(modelData.itemId,
                                                            modelData.name)
                    }
                }
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * x
                visible: jellyfin.error.length > 0
                text: jellyfin.error
                color: Theme.errorColor
                font.pixelSize: Theme.fontSizeSmall
                wrapMode: Text.WordWrap
            }
        }
        VerticalScrollDecorator {}
    }

    BusyIndicator {
        anchors.centerIn: parent
        running: jellyfin.busy
        visible: running
        size: BusyIndicatorSize.Large
    }

    Component.onCompleted: {
        if (jellyfin.connected && !jellyfin.libraries.length)
            jellyfin.loadLibraries()
    }

    // Startup when already connected is handled by the main window (replace);
    // here we only react to a successful (re)login.
    Connections {
        target: jellyfin
        onConnectedChanged: {
            if (jellyfin.connected)
                pageStack.replace(Qt.resolvedUrl("LibraryPage.qml"))
        }
    }
}