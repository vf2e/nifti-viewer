import QtQuick 2.15
import QtQuick.Controls 2.15

TextField {
    id: root

    implicitHeight: typeof windowRoot2 !== "undefined" && windowRoot2 !== null
        ? windowRoot2.pxToActual(38, 'y') : 38

    property color fieldBg: "#F8FAFC"
    property color fieldBorder: "#CBD5E1"
    property color textColor: "#334155"
    property color hintColor: "#94A3B8"
    property bool hasError: false

    color: textColor
    placeholderTextColor: hintColor
    selectByMouse: true
    font.pixelSize: typeof windowRoot2 !== "undefined" && windowRoot2 !== null
        ? windowRoot2.pxToActual(14) : 14

    background: Rectangle {
        radius: typeof windowRoot2 !== "undefined" && windowRoot2 !== null
            ? windowRoot2.pxToActual(8) : 8
        color: root.hasError ? "#FEF2F2" : root.fieldBg
        border.width: 1
        border.color: root.hasError
            ? (root.activeFocus ? "#EF4444" : "#FCA5A5")
            : (root.activeFocus ? "#93C5FD" : root.fieldBorder)
    }
}
