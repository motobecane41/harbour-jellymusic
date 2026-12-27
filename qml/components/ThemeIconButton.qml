import QtQuick 2.6
import Sailfish.Silica 1.0

// The touch target stays larger than the glyph. Draw in a 24-unit square
// so all controls share the same stroke, including on older Sailfish themes.
Item {
    id: root
    property string glyph
    property string description
    property bool active: false
    property bool primary: false
    readonly property bool skip: glyph === "previous" || glyph === "next"
    property color accent: "#79e5ce"
    property color ink: primary ? "#11222b" : active ? accent : "#f1f6fc"
    signal clicked()
    width: Theme.itemSizeSmall
    height: width
    opacity: enabled ? 1 : 0.4
    Accessible.role: Accessible.Button
    Accessible.name: description
    Accessible.onPressAction: if (enabled) clicked()

    Rectangle {
        anchors.centerIn: parent
        width: Math.min(parent.width, parent.height) * (root.primary ? 0.94 : 0.84)
        height: width
        radius: width / 2
        color: root.primary ? root.accent : hit.pressed ? "#40ffffff" : root.skip ? "#19ffffff" : "transparent"
        scale: hit.pressed ? 0.91 : 1
        Behavior on scale { NumberAnimation { duration: 90 } }
    }
    Canvas {
        id: icon
        anchors.centerIn: parent
        width: Math.min(root.width, root.height) * (root.primary || root.skip ? 0.54 : 0.46)
        height: width
        property string glyph: root.glyph
        property color ink: root.ink
        property bool filled: root.active
        onGlyphChanged: requestPaint()
        onInkChanged: requestPaint()
        onFilledChanged: requestPaint()
        onPaint: {
            var c = getContext("2d")
            c.clearRect(0, 0, width, height)
            c.save()
            c.scale(width / 24, height / 24)
            c.strokeStyle = ink.toString()
            c.fillStyle = ink.toString()
            c.lineWidth = 1.9
            c.lineJoin = "round"
            c.lineCap = "round"
            function line(points) {
                c.beginPath()
                c.moveTo(points[0], points[1])
                for (var i = 2; i < points.length; i += 2)
                    c.lineTo(points[i], points[i + 1])
                c.stroke()
            }
            function triangle(x, y, w, h) {
                c.beginPath()
                c.moveTo(x, y)
                c.lineTo(x + w, y + h/2)
                c.lineTo(x, y + h)
                c.closePath()
                c.fill()
            }
            switch (glyph) {
            case "play": triangle(6, 2, 15, 20); break
            case "pause":
                c.fillRect(5, 3, 5, 18)
                c.fillRect(14, 3, 5, 18)
                break
            case "previous":
            case "next":
                if (glyph === "previous") {
                    c.translate(24, 0)
                    c.scale(-1, 1)
                }
                triangle(4, 4, 13, 16)
                c.fillRect(17, 4, 3, 16)
                break
            case "queue":
                line([3,5,21,5])
                line([3,12,12,12])
                line([3,19,12,19])
                triangle(16, 10, 7, 10)
                break
            case "heart":
                c.beginPath()
                c.moveTo(12,21)
                c.bezierCurveTo(8,17,2,13,2,8)
                c.bezierCurveTo(2,2,9,1,12,6)
                c.bezierCurveTo(15,1,22,2,22,8)
                c.bezierCurveTo(22,13,16,17,12,21)
                if (filled) c.fill()
                else c.stroke()
                break
            case "shuffle":
                line([2,6,6,6,15,18,22,18])
                line([2,18,6,18,9,14])
                line([13,9,15,6,22,6])
                line([19,3,22,6,19,9])
                line([19,15,22,18,19,21])
                break
            case "repeat":
            case "one":
                line([3,12,3,8,6,5,18,5])
                line([15,2,18,5,15,8])
                line([21,12,21,16,18,19,6,19])
                line([9,16,6,19,9,22])
                if (glyph === "one") line([9.5,10,12,8.5,12,15.5])
                break
            }
            c.restore()
        }
    }
    Rectangle {
        visible: root.active && root.glyph !== "heart"
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: parent.height * 0.08
        width: Math.max(4, parent.height * 0.07)
        height: width
        radius: width/2
        color: root.accent
    }
    MouseArea {
        id: hit
        anchors.fill: parent
        onClicked: root.clicked()
    }
}
