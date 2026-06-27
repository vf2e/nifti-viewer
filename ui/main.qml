import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15
import QtGraphicalEffects 1.15
import "./common"

ApplicationWindow {
    id: windowRoot2
    visible: true
    width: 1280
    height: 900
    minimumWidth: 1024
    minimumHeight: 720
    title: "nifti-viewer"
    color: clrBg

    readonly property real designWidth: 1280.0
    readonly property real designHeight: 900.0

    // 设计规范色板 §2
    readonly property color clrBg: "#F5F8FD"
    readonly property color clrCard: "#FFFFFF"
    readonly property color clrBorder: "#E2E8F0"
    readonly property color clrTitle: "#0F172A"
    readonly property color clrText: "#334155"
    readonly property color clrSubText: "#64748B"
    readonly property color clrMuted: "#94A3B8"
    readonly property color clrPrimary: "#3B82F6"
    readonly property color clrPrimarySoft: "#DBEAFE"
    readonly property color clrInfoBg: "#EFF6FF"
    readonly property color clrFieldBg: "#F8FAFC"
    readonly property color clrFieldBorder: "#CBD5E1"
    readonly property color clrFocusBorder: "#93C5FD"

    // 视图标识色（功能区分，保留参考工程色相）
    readonly property color colAxial: "#EF4444"
    readonly property color colCoronal: "#16A34A"
    readonly property color colSagittal: "#3B82F6"

    function pxToActual(px, axis) {
        var scale = axis === 'y' ? (height / designHeight) : (width / designWidth)
        return px * Math.max(scale, 0.92)
    }

    signal loadDicomFolder(string url)
    signal requestAddSelectedPoint(vector3d point)
    signal requestSyncMriSlice(vector3d point)

    function openNiftiFile() {
        var path = fileDialogHelper.openNiftiFile()
        if (path && path.length > 0) {
            loadDicomFolder(path)
            itkViwer.loadDicomFolder(path)
        }
    }

    function openDicomDirectory() {
        var path = fileDialogHelper.openDicomDirectory()
        if (path && path.length > 0) {
            loadDicomFolder(path)
            itkViwer.loadDicomFolder(path)
        }
    }

    header: ToolBar {
        implicitHeight: windowRoot2.pxToActual(64, 'y')
        background: Rectangle {
            color: "#F2FFFFFF"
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
        }

        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: windowRoot2.pxToActual(20)
            anchors.rightMargin: windowRoot2.pxToActual(20)
            spacing: windowRoot2.pxToActual(12)

            Label {
                text: "nifti-viewer"
                font.bold: true
                font.pixelSize: windowRoot2.pxToActual(18)
                color: windowRoot2.clrTitle
            }

            Item { Layout.fillWidth: true }

            FlatButton {
                text: "打开 NIfTI"
                tone: "primary"
                Layout.preferredWidth: windowRoot2.pxToActual(120)
                onClicked: windowRoot2.openNiftiFile()
            }

            FlatButton {
                text: "打开 DICOM 目录"
                tone: "secondary"
                Layout.preferredWidth: windowRoot2.pxToActual(148)
                onClicked: windowRoot2.openDicomDirectory()
            }
        }
    }

    Operation {
        anchors.fill: parent
        anchors.margins: windowRoot2.pxToActual(16)
    }

    Connections {
        target: windowRoot2
        function onLoadDicomFolder(url) {
            itkViwer.loadDicomFolder(url)
        }
    }
}
