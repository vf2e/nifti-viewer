import QtQuick 2.15
import QtQuick.Controls 2.15

Item {
    id: root

    property string axisLabel: "R"
    property string value: ""
    signal valueEdited(string text)
    signal editingFinished()

    implicitWidth: windowRoot2.pxToActual(96)
    implicitHeight: windowRoot2.pxToActual(38, 'y')

    Rectangle {
        anchors.fill: parent
        radius: windowRoot2.pxToActual(8)
        color: windowRoot2.clrFieldBg
        border.width: 1
        border.color: fieldInput.activeFocus ? windowRoot2.clrFocusBorder : windowRoot2.clrFieldBorder

        Text {
            id: axisText
            anchors.left: parent.left
            anchors.leftMargin: windowRoot2.pxToActual(10)
            anchors.verticalCenter: parent.verticalCenter
            text: root.axisLabel
            font.bold: true
            font.pixelSize: windowRoot2.pxToActual(13)
            color: "#2563EB"
        }

        TextField {
            id: fieldInput
            anchors.fill: parent
            anchors.leftMargin: windowRoot2.pxToActual(24)
            text: root.value
            color: windowRoot2.clrText
            horizontalAlignment: Text.AlignHCenter
            selectByMouse: true
            font.pixelSize: windowRoot2.pxToActual(14)
            background: null
            onTextEdited: root.valueEdited(text)
            onEditingFinished: root.editingFinished()
        }
    }
}
