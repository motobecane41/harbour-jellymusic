import QtQuick 2.6
import Sailfish.Silica 1.0
import "../components"

Page {
    id: page
    allowedOrientations: defaultAllowedOrientations
    SilicaFlickable {
        anchors.fill: parent
        anchors.bottomMargin: bar.height
        clip: true
        contentHeight: column.height + Theme.paddingLarge
        PullDownMenu {
            MenuItem {
                text: qsTr("Paroles")
                enabled: !player.local && player.currentIndex >= 0
                onClicked: pageStack.push(Qt.resolvedUrl("LyricsPage.qml"))
            }
            MenuItem {
                text: player.favorite ? qsTr("Retirer des favoris") : qsTr("Ajouter aux favoris")
                enabled: !player.local && player.currentIndex >= 0
                onClicked: jellyfin.favorite(player.currentId, !player.favorite)
            }
            MenuItem {
                text: qsTr("File d’attente")
                onClicked: pageStack.push(Qt.resolvedUrl("QueuePage.qml"))
            }
        }
        Column {
            id: column
            width: parent.width
            spacing: Theme.paddingMedium
            PageHeader { title: qsTr("En lecture") }
            CoverArt {
                anchors.horizontalCenter: parent.horizontalCenter
                width: Math.min(page.width * 0.77, page.height * 0.39)
                height: width
                imageId: player.currentImageId
                requestWidth: 800
            }
            Repeater {
                model: [player.currentTitle, player.currentArtist, player.currentAlbum]
                Label {
                    x: Theme.horizontalPageMargin
                    width: column.width - 2*x
                    horizontalAlignment: Text.AlignHCenter
                    text: modelData
                    color: index === 0 ? Theme.highlightColor : Theme.primaryColor
                    font.pixelSize: index === 0 ? Theme.fontSizeLarge : Theme.fontSizeSmall
                    wrapMode: Text.WordWrap
                }
            }
            Button {
                anchors.horizontalCenter: parent.horizontalCenter
                visible: !player.local && player.currentIndex >= 0
                enabled: downloads.ids.indexOf(player.currentId) < 0
                text: enabled ? qsTr("Télécharger") : qsTr("Déjà téléchargé")
                onClicked: downloads.add([player.queue[player.currentIndex]])
            }
            Button {
                anchors.horizontalCenter: parent.horizontalCenter
                visible: !player.local && player.currentIndex >= 0
                text: qsTr("Paroles")
                onClicked: pageStack.push(Qt.resolvedUrl("LyricsPage.qml"))
            }
            Button {
                anchors.horizontalCenter: parent.horizontalCenter
                enabled: player.currentIndex >= 0
                text: player.sleepMinutes === -1 ? qsTr("Arrêt en fin de titre")
                    : player.sleepMinutes > 0 ? qsTr("Minuterie activée · %1 min").arg(player.sleepMinutes)
                    : qsTr("Minuterie de sommeil")
                onClicked: pageStack.push(Qt.resolvedUrl("SleepPage.qml"))
            }
        }
    }
    PlayerBar { id: bar; expanded: true; width: parent.width; anchors.bottom: parent.bottom }
}
