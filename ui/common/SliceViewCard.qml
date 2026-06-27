import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15
import QtGraphicalEffects 1.15

Rectangle {
    id: root

    property string title: ""
    property string sliceText: ""
    property color accentColor: "#3B82F6"
    default property alias content: imageContent.data

    color: windowRoot2.clrCard
    radius: windowRoot2.pxToActual(12)
    border.color: windowRoot2.clrBorder
    border.width: 1

    layer.enabled: true
    layer.effect: DropShadow {
        transparentBorder: true
        radius: 10
        samples: 18
        color: "#12000000"
        verticalOffset: 2
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: windowRoot2.pxToActual(12)
        spacing: windowRoot2.pxToActual(8)

        RowLayout {
            Layout.fillWidth: true
            spacing: windowRoot2.pxToActual(8)

            Rectangle {
                width: 4
                height: windowRoot2.pxToActual(18, 'y')
                radius: 2
                color: root.accentColor
            }

            Label {
                text: root.title
                font.bold: true
                font.pixelSize: windowRoot2.pxToActual(14)
                color: windowRoot2.clrTitle
            }

            Item { Layout.fillWidth: true }

            Label {
                text: root.sliceText
                visible: sliceText.length > 0
                font.bold: true
                font.pixelSize: windowRoot2.pxToActual(13)
                color: root.accentColor
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            color: "#000000"
            radius: windowRoot2.pxToActual(8)
            border.color: windowRoot2.clrBorder
            border.width: 1
            clip: true

            Item {
                id: imageContent
                anchors.fill: parent
            }
        }
    }
}
