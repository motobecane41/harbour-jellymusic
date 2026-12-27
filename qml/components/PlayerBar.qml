import QtQuick 2.6
import Sailfish.Silica 1.0

Rectangle {
    id: bar
    property bool expanded: false
    property bool queuePage: false
    readonly property bool loaded: player.currentIndex >= 0
    readonly property color accent: "#79e5ce"
    readonly property color secondary: "#b3c5d3"
    // Give the three transport controls their own row. Wide screens have
    // room for the same targets beside the track information.
    readonly property bool wide: parent && width > parent.height && width > 10.3 * Theme.itemSizeSmall
    readonly property real unit: Math.min(Theme.itemSizeSmall * 1.17, info.width / 5)
    readonly property real gutter: Theme.paddingMedium
    readonly property real inset: Theme.paddingMedium
    readonly property bool narrow: info.width < 7.4 * Theme.itemSizeSmall
    readonly property string subtitle: [player.currentArtist, player.currentAlbum]
        .filter(function(s) { return s.length > 0 }).join("  ·  ")
    visible: loaded || downloads.pending > 0 || downloadNotice.running || player.failed
    height: visible ? content.height + 2 * inset : 0
    gradient: Gradient {
        GradientStop { position: 0; color: "#203342" }
        GradientStop { position: 1; color: "#111c29" }
    }
    // Consume taps between controls instead of playing a row behind the bar.
    MouseArea { anchors.fill: parent }
    Rectangle { width: parent.width; height: 1; color: "#40ffffff" }

    function fmt(ms) {
        var s = Math.max(0, Math.floor(ms / 1000))
        var minutes = Math.floor(s / 60)
        return (minutes >= 60 ? Math.floor(minutes / 60) + ":" + ("0" + minutes % 60).slice(-2)
                              : minutes) + ":" + ("0" + s % 60).slice(-2)
    }

    Timer { id: downloadNotice; interval: 4500 }
    Connections {
        target: downloads
        onStatusChanged: {
            if (!downloads.pending && downloads.status.length) downloadNotice.restart()
            else downloadNotice.stop()
        }
    }

    Column {
        id: content
        x: Theme.horizontalPageMargin
        y: bar.inset
        width: parent.width - 2*x
        spacing: Theme.paddingSmall / 2

        Label {
            visible: player.failed
            width: parent.width
            wrapMode: Text.WordWrap
            color: "#ffb8ad"
            font.pixelSize: Theme.fontSizeSmall
            text: qsTr("Lecture impossible. Appuyez sur Lecture pour réessayer.")
        }
        Label {
            id: notice
            visible: downloads.pending > 0 || downloadNotice.running
            width: parent.width
            text: downloads.status
            elide: Text.ElideRight
            font.pixelSize: Theme.fontSizeExtraSmall
            color: bar.accent
        }

        Item {
            visible: bar.loaded
            width: parent.width
            height: bar.wide ? Math.max(info.height, transport.height)
                             : info.height + bar.gutter + transport.height
            Column {
                id: info
                width: bar.wide ? parent.width - transport.width - bar.gutter : parent.width
                y: bar.wide ? (parent.height - height) / 2 : 0
                spacing: Theme.paddingSmall
                Item {
                    visible: !bar.expanded
                    width: parent.width
                    height: Math.max(bar.unit, metadata.height)
                    CoverArt {
                        id: cover
                        width: bar.unit
                        height: width
                        anchors.verticalCenter: parent.verticalCenter
                        imageId: player.currentImageId
                    }
                    Column {
                        id: metadata
                        anchors.left: cover.right
                        anchors.leftMargin: bar.narrow ? Theme.paddingSmall : Theme.paddingMedium
                        anchors.right: actions.left
                        anchors.verticalCenter: parent.verticalCenter
                        Label {
                            width: parent.width
                            color: "#ffffff"
                            text: player.currentTitle
                            textFormat: Text.PlainText
                            font.pixelSize: bar.narrow ? Theme.fontSizeSmall : Theme.fontSizeMedium
                            font.bold: true
                            elide: Text.ElideRight
                        }
                        Label {
                            width: parent.width
                            visible: text.length > 0
                            text: bar.subtitle
                            textFormat: Text.PlainText
                            font.pixelSize: Theme.fontSizeExtraSmall
                            color: bar.secondary
                            elide: Text.ElideRight
                        }
                    }
                    MouseArea {
                        anchors.fill: parent
                        anchors.rightMargin: actions.width
                        property real pressY
                        onPressed: pressY = mouse.y
                        onReleased: {
                            if (mouse.y < pressY - Theme.paddingLarge || containsMouse)
                                pageStack.push(Qt.resolvedUrl("../pages/NowPlayingPage.qml"))
                        }
                    }
                    Row {
                        id: actions
                        anchors.right: parent.right
                        anchors.verticalCenter: parent.verticalCenter
                        ThemeIconButton {
                            visible: !player.local && (!bar.narrow || bar.queuePage)
                            width: bar.unit
                            glyph: "heart"
                            active: player.favorite
                            accent: "#ff94aa"
                            description: active ? qsTr("Retirer des favoris") : qsTr("Ajouter aux favoris")
                            onClicked: jellyfin.favorite(player.currentId, !player.favorite)
                        }
                        ThemeIconButton {
                            visible: !bar.queuePage
                            width: bar.unit
                            glyph: "queue"
                            description: qsTr("File d’attente")
                            onClicked: pageStack.push(Qt.resolvedUrl("../pages/QueuePage.qml"))
                        }
                    }
                }

                Item {
                    width: parent.width
                    id: timeline
                    readonly property bool stacked: width < 7.4 * Theme.itemSizeSmall || player.duration >= 3600000
                    height: bar.unit
                    ThemeIconButton {
                        id: shuffleButton
                        anchors.left: parent.left
                        width: bar.unit
                        anchors.verticalCenter: parent.verticalCenter
                        glyph: "shuffle"
                        description: qsTr("Lecture aléatoire")
                        active: player.shuffle
                        onClicked: player.setShuffle(!player.shuffle)
                    }
                    ThemeIconButton {
                        id: repeatButton
                        anchors.right: parent.right
                        width: bar.unit
                        anchors.verticalCenter: parent.verticalCenter
                        glyph: player.repeat === 1 ? "one" : "repeat"
                        active: player.repeat !== 0
                        description: [qsTr("Sans répétition"), qsTr("Répéter le titre"), qsTr("Répéter la file")][player.repeat]
                        onClicked: player.setRepeat((player.repeat + 1) % 3)
                    }
                    Label {
                        id: elapsed
                        anchors.left: shuffleButton.right
                        anchors.leftMargin: Theme.paddingSmall
                        anchors.verticalCenter: parent.verticalCenter
                        anchors.verticalCenterOffset: timeline.stacked ? timeline.height * 0.22 : 0
                        text: bar.fmt(scrub.pressed ? scrub.preview : player.position)
                        color: scrub.pressed ? bar.accent : bar.secondary
                        font.pixelSize: Theme.fontSizeExtraSmall
                    }
                    Label {
                        id: total
                        anchors.right: repeatButton.left
                        anchors.rightMargin: Theme.paddingSmall
                        anchors.verticalCenter: parent.verticalCenter
                        anchors.verticalCenterOffset: timeline.stacked ? timeline.height * 0.22 : 0
                        text: player.duration > 0 ? bar.fmt(player.duration) : "–:––"
                        color: bar.secondary
                        font.pixelSize: Theme.fontSizeExtraSmall
                    }
                    MouseArea {
                        id: scrub
                        anchors.left: timeline.stacked ? shuffleButton.right : elapsed.right
                        anchors.right: timeline.stacked ? repeatButton.left : total.left
                        anchors.margins: Theme.paddingSmall
                        height: parent.height
                        enabled: player.duration > 0
                        preventStealing: true
                        property real preview: player.duration * Math.min(1, Math.max(0, mouseX / width))
                        onReleased: player.seek(preview)
                        Rectangle {
                            id: rail
                            anchors.verticalCenterOffset: timeline.stacked ? -timeline.height * 0.18 : 0
                            width: parent.width
                            height: Math.max(5, Theme.paddingSmall * 0.8)
                            radius: height / 2
                            anchors.verticalCenter: parent.verticalCenter
                            color: "#405b6b"
                            Rectangle {
                                id: progress
                                height: parent.height
                                width: parent.width * Math.min(1, (scrub.pressed ? scrub.preview : player.position)
                                                               / Math.max(1, player.duration))
                                radius: parent.radius
                                color: bar.accent
                            }
                            Rectangle {
                                visible: scrub.enabled
                                anchors.horizontalCenter: progress.right
                                anchors.verticalCenter: rail.verticalCenter
                                width: rail.height * (scrub.pressed ? 4 : 2.6)
                                height: width
                                radius: width / 2
                                color: scrub.pressed ? "white" : bar.accent
                                Behavior on width { NumberAnimation { duration: 90 } }
                            }
                        }
                    }
                }
            }

            Row {
                id: transport
                readonly property real target: Math.min(2.15 * Theme.itemSizeSmall,
                        ((bar.wide ? parent.width * 0.49 : parent.width) - 2 * spacing) / 3)
                readonly property real touchHeight: Math.min(2 * Theme.itemSizeSmall,
                        Math.max(1.7 * Theme.itemSizeSmall, target))
                spacing: bar.gutter
                x: bar.wide ? parent.width - width : (parent.width - width) / 2
                y: bar.wide ? (parent.height - height) / 2 : info.height + bar.gutter
                ThemeIconButton {
                    width: transport.target
                    height: transport.touchHeight
                    glyph: "previous"
                    description: qsTr("Précédent")
                    onClicked: player.previous()
                }
                ThemeIconButton {
                    width: transport.target
                    height: transport.touchHeight
                    primary: true
                    glyph: player.playing ? "pause" : "play"
                    description: player.playing ? qsTr("Pause") : qsTr("Lecture")
                    onClicked: player.togglePlay()
                }
                ThemeIconButton {
                    width: transport.target
                    height: transport.touchHeight
                    glyph: "next"
                    description: qsTr("Suivant")
                    onClicked: player.next()
                }
            }
        }
    }
}
