import QtQuick 2.6
import Sailfish.Silica 1.0
import "pages"

ApplicationWindow {
    id: window

    // Keep the UI usable even on devices without the optional MPRIS plugin.
    Loader { active: player.currentIndex >= 0; source: "components/SystemPlayer.qml" }

    initialPage: Component { ServerPage { } }
    cover: Qt.resolvedUrl("cover/CoverPage.qml")
    allowedOrientations: defaultAllowedOrientations

    Connections {
        target: jellyfin
        onConnectedChanged: {
            if (!jellyfin.connected)
                pageStack.replaceAbove(null, Qt.resolvedUrl("pages/ServerPage.qml"))
        }
    }

    // A stored session goes directly to the library
    Component.onCompleted: {
        if (jellyfin.connected)
            pageStack.replace(Qt.resolvedUrl("pages/LibraryPage.qml"))
    }
}