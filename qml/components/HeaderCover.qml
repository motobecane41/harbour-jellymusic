import QtQuick 2.6
import Sailfish.Silica 1.0

// Fixed top bar for drill-down pages: page title right-aligned, hugging
// the left side of the parent item's artwork on the right; the left of
// the bar stays empty. The pages anchor their list below it, so the bar
// stays put while the list scrolls.
Item {
    id: root

    property string imageId: ""
    property string title: ""
    property int pageOrientation: Orientation.Portrait

    // Silica already reserves the side cutout in landscape. The list below
    // follows this header via heroHeader.bottom.
    y: pageOrientation === Orientation.Portrait ? Screen.topCutout.height : 0

    height: cover.height + 2 * Theme.paddingMedium

    Label {
        id: titleLabel
        anchors {
            right: cover.left
            rightMargin: Theme.paddingMedium
            verticalCenter: parent.verticalCenter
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
        }
        width: 120
        height: 120
        imageId: root.imageId
    }
}