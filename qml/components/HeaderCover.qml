import QtQuick 2.6
import Sailfish.Silica 1.0

// Inline list header. ListView controls its position during pull-down.
Item {
    id: root

    property string imageId: ""
    property string title: ""
    property int pageOrientation: Orientation.Portrait

    readonly property real topInset: pageOrientation === Orientation.Portrait ? Screen.topCutout.height : 0
    height: topInset + Math.max(cover.height, titleLabel.height) + 2 * Theme.paddingMedium

    Label {
        id: titleLabel
        anchors {
            right: cover.left
            rightMargin: Theme.paddingMedium
            verticalCenter: parent.verticalCenter
            verticalCenterOffset: root.topInset / 2
        }
        width: parent.width - cover.width - Theme.paddingMedium
               - 2 * Theme.horizontalPageMargin
        text: root.title
        font.pixelSize: Theme.fontSizeLarge
        color: Theme.primaryColor
        horizontalAlignment: Text.AlignRight
        elide: Text.ElideLeft
    }

    CoverArt {
        id: cover
        anchors {
            right: parent.right
            rightMargin: Theme.horizontalPageMargin
            verticalCenter: parent.verticalCenter
            verticalCenterOffset: root.topInset / 2
        }
        width: 120
        height: 120
        imageId: root.imageId
    }
}