// SPDX-License-Identifier: GPL-2.0-or-later
import QtQuick 2.0

Item {
    id: root
    width: 768; height: 1024
    // set by the kit's host
    property int placeX: 0
    property int placeY: 0
    property int placeWidth: 0
    property int placeHeight: 0
    property int banner: 0
    property int full: 0
    // set by host/app.c
    property int pictureHeight: 0
    property int running: 0
    property int playing: 0
    property int fps: 0
    property int padThere: 0
    property string message: ""               // why the game has ended
    property int gate: 6                      // 0 plays, 1 asking, 2 is it parked?, 3 drives, 4 waits, 5 no data, 6 a tile (host/app.c)
    signal act(int what)                      // 1 it is parked, 2 it is not, 3 go on, 4 start again
    signal wantsFullScreen()
    signal stick(int x, int y)
    signal look(int dx, int dy)
    signal keys(int bits)

    Rectangle { x: root.placeX; y: root.placeY - root.banner; width: root.placeWidth; height: root.placeHeight + root.banner; color: "#0c0d0e" }
    Text { x: root.placeX + 26; y: root.placeY - root.banner; height: root.banner; visible: root.banner > 0; verticalAlignment: Text.AlignVCenter; text: "Quake II"; color: "#ffffff"; font.pixelSize: 44 }
    MouseArea { x: root.placeX; y: root.placeY; width: root.placeWidth; height: root.placeHeight; visible: !root.full; onClicked: root.wantsFullScreen() }
    Text {
        visible: !root.full && !root.running
        x: root.placeX + 26; y: root.placeY + 40; width: root.placeWidth - 52
        text: root.message || "Tap to play. Only while parked"; color: "#e0e0e0"; font.pixelSize: 30; wrapMode: Text.WordWrap
    }

    // ---- the controls, below the picture ----
    Item {
        id: panel
        x: root.placeX; y: root.placeY + root.pictureHeight; width: root.placeWidth; height: root.placeHeight - root.pictureHeight
        visible: root.full && root.running && root.gate === 0 && !root.padThere && height > 150
        property int sent: 0
        property var home: null            // the finger on the stick
        property var eye: null             // the finger that looks
        property real eyeX: 0
        property real eyeY: 0
        property var buttons: [fire, jump, duck, use, next, menu]
        function over(b, x, y) { return x >= b.x && x < b.x + b.width && y >= b.y && y < b.y + b.height }
        function begun(list) {
            for (var i = 0; i < list.length; i++) {
                var f = list[i], hit = false
                for (var k = 0; k < buttons.length; k++) if (over(buttons[k], f.x, f.y)) hit = true
                if (hit) continue
                if (f.x < ring.x + ring.width) home = f
                else { eye = f; eyeX = f.x; eyeY = f.y }
            }
            work([])
        }
        function work(gone) {
            var all = [f0, f1, f2, f3, f4], bits = 0
            for (var i = 0; i < all.length; i++) {
                var f = all[i]
                if (gone.indexOf(f) >= 0) { if (home === f) home = null; if (eye === f) eye = null; continue }
                if (!f.pressed) continue
                for (var k = 0; k < buttons.length; k++) if (over(buttons[k], f.x, f.y)) bits |= buttons[k].bit
            }
            if (home) {
                var r = ring.width / 2, dx = (home.x - ring.x - r) / r, dy = (home.y - ring.y - r) / r, l = Math.sqrt(dx * dx + dy * dy)
                if (l > 1) { dx /= l; dy /= l }
                knob.dx = dx; knob.dy = dy
                root.stick(Math.round(dx * 100), Math.round(-dy * 100))
            } else if (knob.dx || knob.dy) { knob.dx = 0; knob.dy = 0; root.stick(0, 0) }
            if (eye) {
                var mx = Math.round(eye.x - eyeX), my = Math.round(eye.y - eyeY)
                if (mx || my) { eyeX += mx; eyeY += my; root.look(mx, my) }
            }
            if (bits !== sent) { sent = bits; root.keys(bits) }
        }
        Rectangle { id: ring; x: 16; anchors.verticalCenter: parent.verticalCenter; width: Math.min(240, parent.height - 24); height: width; radius: width / 2; color: "#1c1f22"; border.color: "#4a5056"; border.width: 2 }
        Rectangle { id: knob; property real dx: 0; property real dy: 0; width: 84; height: 84; radius: 42; color: "#5c646c"; x: ring.x + ring.width / 2 * (1 + dx * 0.7) - 42; y: ring.y + ring.height / 2 * (1 + dy * 0.7) - 42 }
        Key { id: fire; bit: 1; label: "FIRE"; x: parent.width - 196; y: parent.height - 148; width: 180; height: 132; tint: "#7a2a1c"; down: panel.sent & 1 }
        Key { id: jump; bit: 2; label: "JUMP"; x: parent.width - 320; y: parent.height - 84; width: 112; height: 68; down: panel.sent & 2 }
        Key { id: duck; bit: 4; label: "DUCK"; x: parent.width - 444; y: parent.height - 84; width: 112; height: 68; down: panel.sent & 4 }
        Key { id: menu; bit: 64; label: "MENU"; x: parent.width - 112; y: 12; width: 96; height: 60; down: panel.sent & 64 }
        Key { id: next; bit: 16; label: "WEAPON"; x: parent.width - 236; y: 12; width: 112; height: 60; down: panel.sent & 16 }
        Key { id: use; bit: 8; label: root.playing ? "USE" : "OK"; x: parent.width - 348; y: 12; width: 100; height: 60; down: panel.sent & 8 }
        Text { x: ring.x + ring.width + 20; y: 24; text: root.fps + " fps"; color: "#5c646c"; font.pixelSize: 20 }
        MultiPointTouchArea {
            anchors.fill: parent
            minimumTouchPoints: 1; maximumTouchPoints: 5
            touchPoints: [TouchPoint { id: f0 }, TouchPoint { id: f1 }, TouchPoint { id: f2 }, TouchPoint { id: f3 }, TouchPoint { id: f4 }]
            onPressed: panel.begun(touchPoints)
            onUpdated: panel.work([])
            onReleased: panel.work(touchPoints)
            onCanceled: panel.work(touchPoints)
        }
    }

    // ---- why the game does not go on ----
    Column {
        x: root.placeX + 40; width: root.placeWidth - 80
        y: root.placeY + (root.placeHeight - height) / 2
        visible: root.full && (root.gate !== 0 || !root.running)
        spacing: 24
        Text {
            objectName: "why"
            width: parent.width; horizontalAlignment: Text.AlignHCenter; wrapMode: Text.WordWrap; color: "#ffffff"; font.pixelSize: 36
            text: root.message || ["Quake II is starting", "Asking the car...", "Is the car parked?", "You can play when the car is parked", "The game waits", "Put in the USB stick with the game", ""][root.gate]
        }
        Text {
            objectName: "more"
            width: parent.width; horizontalAlignment: Text.AlignHCenter; wrapMode: Text.WordWrap; color: "#959595"; font.pixelSize: 24
            visible: text !== ""
            text: root.message ? (root.message.indexOf("stick") > 0 ? "Put it in, then start again" : " ") : ["This can take a minute", "", "It does not tell the app. Never play while driving", "", "Play only while parked", "The file baseq2/pak0.pak has to be on it. Leave the stick in while you play", ""][root.gate]
        }
        Row {
            anchors.horizontalCenter: parent.horizontalCenter
            spacing: 20
            visible: root.message !== "" || root.gate === 2 || root.gate === 4
            Button { objectName: "notParked"; visible: !root.message && root.gate === 2; width: 200; label: "No"; onTapped: root.act(2) }
            Button { objectName: "parked"; visible: !root.message && root.gate === 2; width: 260; label: "Yes, it is parked"; onTapped: root.act(1) }
            Button { objectName: "goOn"; visible: !root.message && root.gate === 4; width: 200; label: "Go on"; onTapped: root.act(3) }
            Button { objectName: "again"; visible: root.message !== ""; width: 200; label: "Start again"; onTapped: root.act(4) }
        }
    }
}
