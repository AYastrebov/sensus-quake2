// SPDX-License-Identifier: GPL-2.0-or-later
import QtQuick 2.0
Rectangle {
    property int bit: 0
    property string label: ""
    property color tint: "#2a2e32"
    property bool down: false
    radius: 10
    color: down ? "#c8cdd2" : tint
    Text { anchors.centerIn: parent; text: parent.label; color: parent.down ? "#101214" : "#ffffff"; font.pixelSize: 22 }
}
