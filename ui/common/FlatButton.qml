import QtQuick 2.15
import QtQuick.Controls 2.15

Button {
    id: root

    property string tone: "secondary"
    property color primaryColor: "#3B82F6"
    property color primaryHoverColor: "#2563EB"
    property color primaryPressedColor: "#1D4ED8"
    property color secondaryColor: "#FFFFFF"
    property color secondaryHoverColor: "#F1F5F9"
    property color secondaryPressedColor: "#E2E8F0"
    property color dangerTextColor: "#EF4444"
    property color dangerBorderColor: "#FCA5A5"
    property color dangerHoverColor: "#FFF1F2"
    property color dangerPressedColor: "#FEE2E2"
    property color borderColor: "#E2E8F0"
    property bool textBold: tone !== "secondary"
    property int textPixelSize: 0

    readonly property int resolvedFontSize: textPixelSize > 0
        ? textPixelSize
        : (typeof windowRoot2 !== "undefined" && windowRoot2 !== null ? windowRoot2.pxToActual(14) : 14)

    implicitHeight: typeof windowRoot2 !== "undefined" && windowRoot2 !== null
        ? windowRoot2.pxToActual(38, 'y') : 38
    hoverEnabled: true

    HoverHandler {
        cursorShape: root.enabled ? Qt.PointingHandCursor : Qt.ForbiddenCursor
    }

    scale: down ? 0.98 : 1.0
    Behavior on scale { NumberAnimation { duration: 100; easing.type: Easing.OutQuad } }

    background: Rectangle {
        id: bgRect
        radius: typeof windowRoot2 !== "undefined" && windowRoot2 !== null
            ? windowRoot2.pxToActual(8) : 8
        border.width: root.tone === "primary" ? 0 : 1
        Behavior on color { ColorAnimation { duration: 150 } }
        Behavior on border.color { ColorAnimation { duration: 150 } }
    }

    contentItem: Text {
        id: labelText
        text: root.text
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        font.pixelSize: root.resolvedFontSize
        font.bold: root.textBold
        Behavior on color { ColorAnimation { duration: 150 } }
    }

    states: [
        State {
            name: "disabled"
            when: !root.enabled
            PropertyChanges { target: bgRect; color: "#F8FAFC"; border.color: root.borderColor }
            PropertyChanges { target: labelText; color: "#94A3B8" }
        },
        State {
            name: "primary_pressed"
            when: root.enabled && root.tone === "primary" && root.down
            PropertyChanges { target: bgRect; color: root.primaryPressedColor }
            PropertyChanges { target: labelText; color: "#FFFFFF" }
        },
        State {
            name: "primary_hover"
            when: root.enabled && root.tone === "primary" && root.hovered
            PropertyChanges { target: bgRect; color: root.primaryHoverColor }
            PropertyChanges { target: labelText; color: "#FFFFFF" }
        },
        State {
            name: "primary"
            when: root.enabled && root.tone === "primary"
            PropertyChanges { target: bgRect; color: root.primaryColor }
            PropertyChanges { target: labelText; color: "#FFFFFF" }
        },
        State {
            name: "danger_pressed"
            when: root.enabled && root.tone === "danger" && root.down
            PropertyChanges { target: bgRect; color: root.dangerPressedColor; border.color: root.dangerBorderColor }
            PropertyChanges { target: labelText; color: root.dangerTextColor }
        },
        State {
            name: "danger_hover"
            when: root.enabled && root.tone === "danger" && root.hovered
            PropertyChanges { target: bgRect; color: root.dangerHoverColor; border.color: root.dangerBorderColor }
            PropertyChanges { target: labelText; color: root.dangerTextColor }
        },
        State {
            name: "danger"
            when: root.enabled && root.tone === "danger"
            PropertyChanges { target: bgRect; color: "#FFFFFF"; border.color: root.dangerBorderColor }
            PropertyChanges { target: labelText; color: root.dangerTextColor }
        },
        State {
            name: "secondary_pressed"
            when: root.enabled && root.down
            PropertyChanges { target: bgRect; color: root.secondaryPressedColor; border.color: root.borderColor }
            PropertyChanges { target: labelText; color: "#334155" }
        },
        State {
            name: "secondary_hover"
            when: root.enabled && root.hovered
            PropertyChanges { target: bgRect; color: root.secondaryHoverColor; border.color: root.borderColor }
            PropertyChanges { target: labelText; color: "#334155" }
        },
        State {
            name: "secondary"
            when: root.enabled
            PropertyChanges { target: bgRect; color: root.secondaryColor; border.color: root.borderColor }
            PropertyChanges { target: labelText; color: "#334155" }
        }
    ]
}
