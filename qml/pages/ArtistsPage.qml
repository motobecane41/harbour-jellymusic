import QtQuick 2.6
import Sailfish.Silica 1.0
import "../components"

Page {
    id: page
    property string sortBy: "SortName"
    allowedOrientations: defaultAllowedOrientations

    SilicaListView {
        id: view
        PullDownMenu {
            MenuItem {
                text: page.sortBy === "SortName" ? qsTr("Plus récents") : qsTr("Nom")
                onClicked: {
                    page.sortBy = page.sortBy === "SortName" ? "DateCreated" : "SortName"
                    page.reload()
                }
            }
        }
        anchors.fill: parent
        clip: true
        model: jellyfin.artistsModel
        header: PageHeader { title: qsTr("Artistes") }
        footer: Item { width: parent.width; height: playerBar.height }

        delegate: ListItem {
            width: ListView.view.width
            CoverArt {
                id: art
                x: Theme.horizontalPageMargin
                anchors.verticalCenter: parent.verticalCenter
                imageId: rowData.itemId
            }
            Label {
                x: art.x + art.width + Theme.paddingMedium
                anchors.verticalCenter: parent.verticalCenter
                text: rowData.name
                font.pixelSize: Theme.fontSizeMedium
                elide: Text.ElideRight
                width: parent.width - x - Theme.horizontalPageMargin
            }
            onClicked: pageStack.push(Qt.resolvedUrl("AlbumsPage.qml"),
                                      { artistId: rowData.itemId,
                                        artistName: rowData.name })
        }

        VerticalScrollDecorator {}
    }

    BusyIndicator {
        anchors.centerIn: parent
        running: jellyfin.busy
        visible: running
        size: BusyIndicatorSize.Large
    }

    PlayerBar {
        id: playerBar
        anchors {
            left: parent.left
            right: parent.right
            bottom: parent.bottom
        }
    }

    Component.onCompleted: reload()
    function reload() {
        jellyfin.loadArtists(sortBy)
    }
}
