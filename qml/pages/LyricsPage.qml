import QtQuick 2.6
import Sailfish.Silica 1.0
import "../components"

Page {
    id: page
    allowedOrientations: defaultAllowedOrientations
    function refresh() { jellyfin.loadLyrics(player.local ? "" : player.currentId) }
    function follow() {
        var lines = jellyfin.lyrics
        for (var i = lines.length - 1; i >= 0; --i) {
            if (lines[i].ms >= 0 && lines[i].ms <= player.position) {
                if (list.currentIndex !== i) {
                    list.currentIndex = i
                    list.positionViewAtIndex(i, ListView.Center)
                }
                return
            }
        }
        list.currentIndex = -1
    }
    Component.onCompleted: refresh()
    Connections {
        target: player
        onCurrentTitleChanged: page.refresh()
        onPositionChanged: page.follow()
    }
    SilicaListView {
        id: list
        anchors.fill: parent
        anchors.bottomMargin: bar.height
        clip: true
        model: jellyfin.lyrics
        onCountChanged: if (count > 0) initialFollow.restart()
        Timer {
            id: initialFollow
            interval: 0
            onTriggered: page.follow()
        }
        header: PageHeader { title: player.currentTitle }
        delegate: Label {
            x: Theme.horizontalPageMargin
            width: list.width - 2*x
            height: implicitHeight + Theme.paddingMedium
            wrapMode: Text.WordWrap
            textFormat: Text.PlainText
            text: modelData.text
            color: list.currentIndex === index && modelData.ms >= 0 ? Theme.highlightColor : Theme.primaryColor
        }
        ViewPlaceholder { enabled: !list.count && !jellyfin.busy; text: qsTr("Paroles indisponibles") }
    }
    PlayerBar { id: bar; expanded: true; width: parent.width; anchors.bottom: parent.bottom }
}
