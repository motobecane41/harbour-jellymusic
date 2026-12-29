import QtQuick 2.6
import Sailfish.Silica 1.0
import "../components"

Page {
    allowedOrientations: defaultAllowedOrientations
    SilicaListView {
        id: list
        anchors.fill: parent
        anchors.bottomMargin: bar.height
        clip: true
        model: player.queue
        header: PageHeader { title: qsTr("File d’attente") + " · " + list.count }
        PullDownMenu {
            MenuItem {
                text: qsTr("Télécharger la file")
                enabled: list.count > 0
                onClicked: downloads.add(player.queue.filter(function(track) {
                    return String(track.url).indexOf("file:") !== 0
                }))
            }
            MenuItem { text: qsTr("Vider la file"); onClicked: player.clear() }
            MenuItem {
                text: qsTr("Morceau en cours")
                enabled: player.currentIndex >= 0
                onClicked: list.positionViewAtIndex(player.currentIndex, ListView.Center)
            }
        }
        delegate: ListItem {
            width: list.width
            Label {
                x: Theme.horizontalPageMargin
                anchors.verticalCenter: parent.verticalCenter
                width: parent.width - 2*x
                text: (index + 1) + "   " + modelData.trkTitle + " — " + modelData.trkArtist
                color: index === player.currentIndex ? Theme.highlightColor : Theme.primaryColor
                elide: Text.ElideRight
            }
            menu: ContextMenu {
                MenuItem {
                    text: qsTr("Télécharger")
                    visible: String(modelData.url).indexOf("file:") !== 0
                             && downloads.ids.indexOf(modelData.trackId) < 0
                    onClicked: downloads.add([modelData])
                }
                MenuItem { text: qsTr("Monter"); enabled: index > 0; onClicked: player.move(index, index-1) }
                MenuItem { text: qsTr("Descendre"); enabled: index+1 < list.count; onClicked: player.move(index, index+1) }
                MenuItem { text: qsTr("Retirer"); onClicked: player.removeAt(index) }
            }
            onClicked: player.select(index)
        }
        ViewPlaceholder { enabled: !list.count; text: qsTr("File vide") }
        VerticalScrollDecorator {}
    }
    PlayerBar { id: bar; queuePage: true; width: parent.width; anchors.bottom: parent.bottom }
}
