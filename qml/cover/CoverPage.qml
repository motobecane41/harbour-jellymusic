import QtQuick 2.6
import Sailfish.Silica 1.0

import "../components"

CoverBackground {
    CoverArt {
        width: parent.width
        height: parent.height
        opacity: 0.3
        imageId: player.currentImageId
        requestWidth: 320
    }
    Column {
        anchors.centerIn: parent
        width: parent.width - 2 * Theme.horizontalPageMargin
        spacing: Theme.paddingMedium

        Label {
            width: parent.width
            text: player.currentTitle.length > 0 ? player.currentTitle : "JellyMusic"
            wrapMode: Text.WordWrap
            horizontalAlignment: Text.AlignHCenter
            font.pixelSize: Theme.fontSizeSmall
            elide: Text.ElideRight
        }
        Label {
            width: parent.width
            visible: player.currentArtist.length > 0
            text: player.currentArtist
            horizontalAlignment: Text.AlignHCenter
            font.pixelSize: Theme.fontSizeExtraSmall
            color: Theme.secondaryColor
            elide: Text.ElideRight
        }
        Label {
            width: parent.width
            text: player.playing ? qsTr("En lecture") : qsTr("En pause")
            horizontalAlignment: Text.AlignHCenter
            font.pixelSize: Theme.fontSizeExtraSmall
            color: Theme.secondaryColor
        }
    }

    CoverActionList {
        enabled: player.currentTitle.length > 0
        CoverAction {
            iconSource: player.playing ? "image://theme/icon-cover-pause"
                                       : "image://theme/icon-cover-play"
            onTriggered: player.togglePlay()
        }
        CoverAction {
            iconSource: "image://theme/icon-cover-next-song"
            onTriggered: player.next()
        }
    }
}