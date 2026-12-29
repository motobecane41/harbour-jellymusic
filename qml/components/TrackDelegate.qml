import QtQuick 2.6
import Sailfish.Silica 1.0

// One track row: album artwork, title (with the "now playing" note) and the
// artist — album subtitle. Shared by TracksPage and SearchPage.
ListItem {
    id: root
    contentHeight: Math.max(Theme.itemSizeSmall, Math.max(art.height, details.height) + 2 * Theme.paddingSmall)

    property var track
    property bool offline: false
    property bool saved: track ? downloads.ids.indexOf(track.trackId) >= 0 : false
    menu: ContextMenu {
        MenuItem {
            text: qsTr("Lire ensuite")
            onClicked: player.enqueue(root.track, true)
        }
        MenuItem {
            text: qsTr("Ajouter à la file")
            onClicked: player.enqueue(root.track, false)
        }
        MenuItem {
            visible: !root.offline
            text: root.track && root.track.favorite ? qsTr("Retirer des favoris") : qsTr("Ajouter aux favoris")
            onClicked: jellyfin.favorite(root.track.trackId, !root.track.favorite)
        }
        MenuItem {
            text: root.saved ? qsTr("Supprimer du téléphone") : qsTr("Télécharger")
            onClicked: {
                if (root.saved) {
                    var idToRemove = root.track.trackId
                    root.remorseAction(qsTr("Suppression locale"), function() {
                        downloads.remove(idToRemove)
                    })
                } else {
                    downloads.add([root.track])
                }
            }
        }
    }

    property string trackTitle: ""
    property string trackArtist: ""
    property string trackAlbum: ""
    property string imageId: ""
    property bool isCurrent: false

    CoverArt {
        id: art
        x: Theme.horizontalPageMargin
        anchors.verticalCenter: parent.verticalCenter
        width: 96
        height: 96
        imageId: root.imageId
    }

    Column {
        id: details
        x: art.x + art.width + Theme.paddingMedium
        anchors.verticalCenter: parent.verticalCenter
        width: parent.width - x - Theme.horizontalPageMargin
        spacing: Theme.paddingSmall / 2

        Label {
            width: parent.width
            text: (root.isCurrent ? "♪ " : "") + (root.saved && !root.offline ? "↓ " : "") + (root.track && root.track.favorite ? "♥ " : "") + root.trackTitle
            font.pixelSize: Theme.fontSizeSmall
            elide: Text.ElideRight
            color: root.isCurrent ? Theme.highlightColor : Theme.primaryColor
        }
        Label {
            width: parent.width
            visible: root.trackArtist.length > 0 || root.trackAlbum.length > 0
            text: root.trackArtist.length > 0
                  ? (root.trackAlbum.length > 0
                     ? root.trackArtist + " — " + root.trackAlbum
                     : root.trackArtist)
                  : root.trackAlbum
            font.pixelSize: Theme.fontSizeExtraSmall
            color: Theme.secondaryColor
            elide: Text.ElideRight
        }
    }
}