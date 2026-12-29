import QtQuick 2.6
import Sailfish.Silica 1.0
import "../components"

Page {
    id: page
    allowedOrientations: defaultAllowedOrientations
    function openCollection(kind, title) {
        pageStack.push(Qt.resolvedUrl("TracksPage.qml"), { kind: kind, heading: title })
    }
    function recent() {
        if (jellyfin.connected && jellyfin.musicLibraryId.length)
            jellyfin.loadRecent()
    }
    Component.onCompleted: recent()
    Connections {
        target: jellyfin
        onMusicLibraryChanged: page.recent()
    }

    SilicaFlickable {
        anchors.fill: parent
        anchors.bottomMargin: bar.height
        clip: true
        contentHeight: menu.height + Theme.paddingLarge
        PullDownMenu {
            MenuItem {
                text: qsTr("Réglages serveur")
                onClicked: pageStack.push(Qt.resolvedUrl("ServerPage.qml"))
            }
            MenuItem { text: qsTr("Actualiser"); onClicked: page.recent() }
            MenuItem {
                text: qsTr("File d’attente")
                onClicked: pageStack.push(Qt.resolvedUrl("QueuePage.qml"))
            }
        }
        Column {
            id: menu
            width: parent.width
            spacing: Theme.paddingSmall
            PageHeader { title: qsTr("Ma musique") }
            Label {
                visible: jellyfin.storageFailed
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * x
                wrapMode: Text.WordWrap
                color: Theme.errorColor
                text: qsTr("Échec de l’enregistrement dans Sailfish Secrets. Déconnectez-vous pour effacer toute ancienne session locale.")
            }
            Button {
                anchors.horizontalCenter: parent.horizontalCenter
                text: qsTr("Lecture aléatoire")
                onClicked: player.radio()
            }
            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2*x
                text: jellyfin.error
                visible: text.length > 0
                color: Theme.errorColor
                wrapMode: Text.WordWrap
                font.pixelSize: Theme.fontSizeSmall
            }
            SectionHeader { text: qsTr("Ajouts récents"); visible: albums.visible }
            SilicaListView {
                id: albums
                width: parent.width
                height: Theme.itemSizeLarge * 1.8 + Theme.itemSizeSmall
                visible: count > 0
                orientation: ListView.Horizontal
                model: jellyfin.recent
                delegate: BackgroundItem {
                    width: Theme.itemSizeLarge * 1.8
                    height: albums.height
                    CoverArt {
                        id: art
                        x: Theme.paddingSmall
                        width: parent.width - 2*x
                        height: width
                        imageId: modelData.itemId
                        requestWidth: 320
                    }
                    Label {
                        x: art.x
                        anchors.top: art.bottom
                        width: art.width
                        text: modelData.name
                        font.pixelSize: Theme.fontSizeSmall
                        elide: Text.ElideRight
                    }
                    onClicked: pageStack.push(Qt.resolvedUrl("TracksPage.qml"),
                        { albumId: modelData.itemId, heading: modelData.name })
                }
            }
            Repeater {
                model: [
                    [qsTr("Hors connexion") + " · " + downloads.tracks.length, "OfflinePage"],
                    [qsTr("Rechercher"), "SearchPage"],
                    [qsTr("Favoris"), "favorites"],
                    [qsTr("Playlists"), "PlaylistsPage"],
                    [qsTr("Artistes"), "ArtistsPage"],
                    [qsTr("Genres"), "GenresPage"],
                    [qsTr("Tous les albums"), "AlbumsPage"],
                    [qsTr("Dernières écoutes"), "history"],
                    [qsTr("Les plus écoutés"), "popular"]
                ]
                BackgroundItem {
                    width: menu.width
                    height: Theme.itemSizeSmall
                    Label {
                        anchors.verticalCenter: parent.verticalCenter
                        x: Theme.horizontalPageMargin
                        text: modelData[0]
                    }
                    Label {
                        anchors.verticalCenter: parent.verticalCenter
                        anchors.right: parent.right
                        anchors.rightMargin: Theme.horizontalPageMargin
                        color: Theme.secondaryColor
                        text: "›"
                    }
                    onClicked: {
                        if (modelData[1].indexOf("Page") >= 0)
                            pageStack.push(Qt.resolvedUrl(modelData[1] + ".qml"))
                        else
                            page.openCollection(modelData[1], modelData[0])
                    }
                }
            }
        }
        VerticalScrollDecorator {}
    }
    PlayerBar { id: bar; width: parent.width; anchors.bottom: parent.bottom }
}
