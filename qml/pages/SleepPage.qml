import QtQuick 2.6
import Sailfish.Silica 1.0

Page {
    allowedOrientations: defaultAllowedOrientations
    SilicaListView {
        anchors.fill: parent
        header: PageHeader { title: qsTr("Minuterie de sommeil") }
        model: [0, -1, 15, 30, 45, 60]
        delegate: BackgroundItem {
            width: ListView.view.width
            Label {
                x: Theme.horizontalPageMargin
                anchors.verticalCenter: parent.verticalCenter
                text: modelData === 0 ? qsTr("Désactivée")
                    : modelData === -1 ? qsTr("À la fin du titre")
                    : qsTr("%1 minutes").arg(modelData)
                color: player.sleepMinutes === modelData ? Theme.highlightColor : Theme.primaryColor
            }
            onClicked: {
                player.setSleep(modelData)
                pageStack.pop()
            }
        }
        VerticalScrollDecorator {}
    }
}
