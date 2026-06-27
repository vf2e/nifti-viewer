import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15
import QtGraphicalEffects 1.15
import "./common"

Item {
    id: root

    property real crosshairX: 0.5
    property real crosshairY: 0.5
    property real crosshairZ: 0.5
    property int imgCounter: 0
    property bool isUpdatingFromRAS: false
    property bool isUpdatingFromIJK: false
    property var rasPos: [0, 0, 0]

    readonly property int ctlHeight: windowRoot2.pxToActual(38, 'y')

    ListModel {
        id: ras_model
        ListElement { value: "" }
        ListElement { value: "" }
        ListElement { value: "" }
    }

    ListModel {
        id: ijk_model
        ListElement { value: "" }
        ListElement { value: "" }
        ListElement { value: "" }
    }

    Timer {
        id: updateTimer
        interval: 500
        onTriggered: {
            isUpdatingFromRAS = false
            isUpdatingFromIJK = false
        }
    }

    Connections {
        target: itkViwer
        function onErrorOccurred(errorMessage) {
            errorDialog.text = errorMessage
            errorDialog.open()
        }
        function onAxialImageUpdated() {
            imgCounter++
            axialImage.source = "image://itk/axial/" + imgCounter
        }
        function onCoronalImageUpdated() {
            imgCounter++
            coronalImage.source = "image://itk/coronal/" + imgCounter
        }
        function onSagittalImageUpdated() {
            imgCounter++
            sagittalImage.source = "image://itk/sagittal/" + imgCounter
        }
        function onDataLoaded() {
            crosshairX = 0.5
            crosshairY = 0.5
            crosshairZ = 0.5
            updateAllSlicePositions(false)
        }
    }

    Connections {
        target: windowRoot2
        function onRequestSyncMriSlice(point) {
            var ijkPos = itkViwer.getIJKCoordinatesByMatrix(point.x, point.y, point.z)
            if (!itkViwer.hasData) return
            itkViwer.sagittalSlice = Math.round(ijkPos[0])
            itkViwer.coronalSlice = itkViwer.maxCoronalSlice - Math.round(ijkPos[1])
            itkViwer.axialSlice = Math.round(ijkPos[2])
            syncCrosshairFromSlices()
            updateAllSlicePositions(false)
        }
    }

    function syncCrosshairFromSlices() {
        if (itkViwer.maxSagittalSlice > 0)
            crosshairX = itkViwer.sagittalSlice / itkViwer.maxSagittalSlice
        if (itkViwer.maxCoronalSlice > 0)
            crosshairY = itkViwer.coronalSlice / itkViwer.maxCoronalSlice
        if (itkViwer.maxAxialSlice > 0)
            crosshairZ = itkViwer.axialSlice / itkViwer.maxAxialSlice
    }

    function jumpToRAS(r, a, s) {
        isUpdatingFromRAS = true
        ras_model.setProperty(0, "value", String(Math.round(r)))
        ras_model.setProperty(1, "value", String(Math.round(a)))
        ras_model.setProperty(2, "value", String(Math.round(s)))
        updateTimer.restart()

        var vec = itkViwer.getIJKCoordinatesByMatrix(r, a, s)
        if (itkViwer.hasData) {
            itkViwer.sagittalSlice = Math.round(vec[0])
            itkViwer.coronalSlice = Math.round(vec[1])
            itkViwer.axialSlice = Math.round(vec[2])
            syncCrosshairFromSlices()
        }
        windowRoot2.requestAddSelectedPoint(Qt.vector3d(r, a, s))
    }

    function jumpToIJK(i, j, k) {
        isUpdatingFromIJK = true
        ijk_model.setProperty(0, "value", String(Math.round(i)))
        ijk_model.setProperty(1, "value", String(Math.round(j)))
        ijk_model.setProperty(2, "value", String(Math.round(k)))
        updateTimer.restart()

        if (!itkViwer.hasData) return
        itkViwer.sagittalSlice = Math.round(i)
        itkViwer.coronalSlice = itkViwer.maxCoronalSlice - Math.round(j)
        itkViwer.axialSlice = Math.round(k)
        syncCrosshairFromSlices()
        updateAllSlicePositions(false)
    }

    function checkAllRASFilled() {
        if (ras_model.get(0).value && ras_model.get(1).value && ras_model.get(2).value) {
            jumpToRAS(
                parseFloat(ras_model.get(0).value),
                parseFloat(ras_model.get(1).value),
                parseFloat(ras_model.get(2).value)
            )
        }
    }

    function checkAllIJKFilled() {
        if (ijk_model.get(0).value && ijk_model.get(1).value && ijk_model.get(2).value) {
            jumpToIJK(
                parseFloat(ijk_model.get(0).value),
                parseFloat(ijk_model.get(1).value),
                parseFloat(ijk_model.get(2).value)
            )
        }
    }

    // 十字线与光标标记（复用逻辑）
    component CrosshairOverlay: Item {
        property real imgX: 0
        property real imgY: 0
        property real paintedWidth: 0
        property real paintedHeight: 0
        property color lineColor: windowRoot2.clrPrimary
        property real normX: 0.5
        property real normY: 0.5
        property bool flipX: false
        property bool flipY: false

        readonly property real cx: imgX + (flipX ? (1.0 - normX) : normX) * paintedWidth
        readonly property real cy: imgY + (flipY ? (1.0 - normY) : normY) * paintedHeight

        Rectangle {
            width: 1; height: parent.paintedHeight; color: parent.lineColor
            x: parent.cx; y: parent.imgY; visible: itkViwer.hasData
        }
        Rectangle {
            width: parent.paintedWidth; height: 1; color: parent.lineColor
            x: parent.imgX; y: parent.cy; visible: itkViwer.hasData
        }
        Rectangle {
            width: 8; height: 8; radius: 4
            color: "transparent"
            border.color: windowRoot2.clrPrimary
            border.width: 2
            visible: itkViwer.hasData
            x: parent.cx - width / 2
            y: parent.cy - height / 2
        }
    }

    Rectangle {
        anchors.fill: parent
        color: windowRoot2.clrCard
        radius: windowRoot2.pxToActual(12)
        border.color: windowRoot2.clrBorder
        border.width: 1

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: windowRoot2.pxToActual(16)
            spacing: windowRoot2.pxToActual(12)

            // 图例
            Row {
                Layout.alignment: Qt.AlignHCenter
                spacing: windowRoot2.pxToActual(8)
                Rectangle {
                    width: windowRoot2.pxToActual(14); height: width
                    radius: width / 2
                    border.color: windowRoot2.clrPrimary
                    border.width: 1
                    anchors.verticalCenter: parent.verticalCenter
                }
                Text {
                    text: "光标位置"
                    color: windowRoot2.clrSubText
                    font.pixelSize: windowRoot2.pxToActual(13)
                    anchors.verticalCenter: parent.verticalCenter
                }
            }

            GridLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                columns: 2
                rows: 2
                columnSpacing: windowRoot2.pxToActual(12)
                rowSpacing: windowRoot2.pxToActual(12)

                // 左上：矢状面
                SliceViewCard {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    title: "矢状面"
                    accentColor: windowRoot2.colSagittal
                    sliceText: itkViwer.hasData
                        ? ((itkViwer.sagittalSlice + 1) + "/" + (itkViwer.maxSagittalSlice + 1)) : ""

                    Image {
                        id: sagittalImage
                        anchors.centerIn: parent
                        width: Math.min(parent.width, parent.height)
                        height: width
                        fillMode: Image.PreserveAspectFit
                        cache: false

                        property real imgX: (width - paintedWidth) / 2
                        property real imgY: (height - paintedHeight) / 2

                        CrosshairOverlay {
                            imgX: sagittalImage.imgX
                            imgY: sagittalImage.imgY
                            paintedWidth: sagittalImage.paintedWidth
                            paintedHeight: sagittalImage.paintedHeight
                            lineColor: windowRoot2.colSagittal
                            normX: crosshairY
                            normY: crosshairZ
                            flipX: true
                        }

                        MouseArea {
                            anchors.fill: parent
                            enabled: itkViwer.hasData
                            cursorShape: Qt.CrossCursor
                            function updatePos(mx, my) {
                                var nx = (mx - parent.imgX) / parent.paintedWidth
                                var ny = (my - parent.imgY) / parent.paintedHeight
                                crosshairY = 1.0 - Math.max(0, Math.min(1, nx))
                                crosshairZ = Math.max(0, Math.min(1, ny))
                                updateAllSlicePositions()
                            }
                            onClicked: updatePos(mouse.x, mouse.y)
                            onPositionChanged: if (pressedButtons & Qt.LeftButton) updatePos(mouse.x, mouse.y)
                        }
                    }
                }

                // 右上：冠状面
                SliceViewCard {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    title: "冠状面"
                    accentColor: windowRoot2.colCoronal
                    sliceText: itkViwer.hasData
                        ? ((itkViwer.maxCoronalSlice - itkViwer.coronalSlice + 1) + "/" + (itkViwer.maxCoronalSlice + 1)) : ""

                    Image {
                        id: coronalImage
                        anchors.centerIn: parent
                        width: Math.min(parent.width, parent.height)
                        height: width
                        fillMode: Image.PreserveAspectFit
                        cache: false

                        property real imgX: (width - paintedWidth) / 2
                        property real imgY: (height - paintedHeight) / 2

                        CrosshairOverlay {
                            imgX: coronalImage.imgX
                            imgY: coronalImage.imgY
                            paintedWidth: coronalImage.paintedWidth
                            paintedHeight: coronalImage.paintedHeight
                            lineColor: windowRoot2.colCoronal
                            normX: crosshairX
                            normY: crosshairZ
                            flipX: true
                        }

                        MouseArea {
                            anchors.fill: parent
                            enabled: itkViwer.hasData
                            cursorShape: Qt.CrossCursor
                            function updatePos(mx, my) {
                                var nx = (mx - parent.imgX) / parent.paintedWidth
                                var ny = (my - parent.imgY) / parent.paintedHeight
                                crosshairX = 1.0 - Math.max(0, Math.min(1, nx))
                                crosshairZ = Math.max(0, Math.min(1, ny))
                                updateAllSlicePositions()
                            }
                            onClicked: updatePos(mouse.x, mouse.y)
                            onPositionChanged: if (pressedButtons & Qt.LeftButton) updatePos(mouse.x, mouse.y)
                        }
                    }
                }

                // 左下：横断面
                SliceViewCard {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    title: "横断面"
                    accentColor: windowRoot2.colAxial
                    sliceText: itkViwer.hasData
                        ? ((itkViwer.axialSlice + 1) + "/" + (itkViwer.maxAxialSlice + 1)) : ""

                    Image {
                        id: axialImage
                        anchors.centerIn: parent
                        width: Math.min(parent.width, parent.height)
                        height: width
                        fillMode: Image.PreserveAspectFit
                        cache: false

                        property real imgX: (width - paintedWidth) / 2
                        property real imgY: (height - paintedHeight) / 2

                        CrosshairOverlay {
                            imgX: axialImage.imgX
                            imgY: axialImage.imgY
                            paintedWidth: axialImage.paintedWidth
                            paintedHeight: axialImage.paintedHeight
                            lineColor: windowRoot2.colAxial
                            normX: crosshairX
                            normY: crosshairY
                            flipX: true
                            flipY: true
                        }

                        MouseArea {
                            anchors.fill: parent
                            enabled: itkViwer.hasData
                            cursorShape: Qt.CrossCursor
                            function updatePos(mx, my) {
                                var nx = (mx - parent.imgX) / parent.paintedWidth
                                var ny = (my - parent.imgY) / parent.paintedHeight
                                crosshairX = 1.0 - Math.max(0, Math.min(1, nx))
                                crosshairY = 1.0 - Math.max(0, Math.min(1, ny))
                                updateAllSlicePositions()
                            }
                            onClicked: updatePos(mouse.x, mouse.y)
                            onPositionChanged: if (pressedButtons & Qt.LeftButton) updatePos(mouse.x, mouse.y)
                        }
                    }
                }

                // 右下：坐标数据
                Rectangle {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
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
                        anchors.margins: windowRoot2.pxToActual(16)
                        spacing: windowRoot2.pxToActual(12)

                        Label {
                            text: "坐标数据"
                            font.bold: true
                            font.pixelSize: windowRoot2.pxToActual(18)
                            color: windowRoot2.clrTitle
                        }

                        Rectangle {
                            Layout.fillWidth: true
                            Layout.preferredHeight: windowRoot2.pxToActual(56, 'y')
                            radius: windowRoot2.pxToActual(8)
                            color: windowRoot2.clrInfoBg
                            border.color: windowRoot2.clrPrimarySoft
                            border.width: 1

                            ColumnLayout {
                                anchors.fill: parent
                                anchors.margins: windowRoot2.pxToActual(12)
                                spacing: windowRoot2.pxToActual(4)

                                Label {
                                    text: itkViwer.hasData ? itkViwer.patientInfo : "未加载图像"
                                    font.pixelSize: windowRoot2.pxToActual(13)
                                    color: windowRoot2.clrSubText
                                    elide: Text.ElideMiddle
                                    Layout.fillWidth: true
                                }

                                Label {
                                    text: itkViwer.hasData
                                          ? itkViwer.getRASCoordinatesString(crosshairX, 1.0 - crosshairY, crosshairZ)
                                          : "请通过顶部按钮打开 NIfTI 或 DICOM"
                                    font.pixelSize: windowRoot2.pxToActual(14)
                                    font.bold: true
                                    color: windowRoot2.clrText
                                    Layout.fillWidth: true
                                }
                            }
                        }

                        Rectangle {
                            Layout.fillWidth: true
                            Layout.preferredHeight: 1
                            color: windowRoot2.clrBorder
                        }

                        Label {
                            text: "RAS 坐标"
                            font.pixelSize: windowRoot2.pxToActual(13)
                            color: windowRoot2.clrSubText
                        }

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: windowRoot2.pxToActual(10)
                            Repeater {
                                model: ras_model
                                delegate: CoordinateAxisField {
                                    Layout.fillWidth: true
                                    axisLabel: ["R", "A", "S"][index]
                                    value: model.value
                                    onValueEdited: function(t) { model.value = t }
                                    onEditingFinished: {
                                        if (!isUpdatingFromIJK) checkAllRASFilled()
                                    }
                                }
                            }
                        }

                        Label {
                            text: "IJK 坐标"
                            font.pixelSize: windowRoot2.pxToActual(13)
                            color: windowRoot2.clrSubText
                            Layout.topMargin: windowRoot2.pxToActual(4)
                        }

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: windowRoot2.pxToActual(10)
                            Repeater {
                                model: ijk_model
                                delegate: CoordinateAxisField {
                                    Layout.fillWidth: true
                                    axisLabel: ["I", "J", "K"][index]
                                    value: model.value
                                    onValueEdited: function(t) { model.value = t }
                                    onEditingFinished: {
                                        if (!isUpdatingFromRAS) checkAllIJKFilled()
                                    }
                                }
                            }
                        }

                        Item { Layout.fillHeight: true }
                    }
                }
            }
        }
    }

    Dialog {
        id: errorDialog
        title: "加载错误"
        modal: true
        anchors.centerIn: parent
        property alias text: errorText.text
        standardButtons: Dialog.Ok
        Label {
            id: errorText
            wrapMode: Text.WordWrap
            font.pixelSize: windowRoot2.pxToActual(14)
            color: windowRoot2.clrText
        }
    }

    function updateAllSlicePositions(shouldPick) {
        if (shouldPick === undefined) shouldPick = true
        if (!itkViwer.hasData) return

        itkViwer.sagittalSlice = Math.round(crosshairX * itkViwer.maxSagittalSlice)
        itkViwer.coronalSlice = Math.round(crosshairY * itkViwer.maxCoronalSlice)
        itkViwer.axialSlice = Math.round(crosshairZ * itkViwer.maxAxialSlice)

        rasPos = itkViwer.getRASCoordinatesByMatrix(crosshairX, 1.0 - crosshairY, crosshairZ)

        if (rasPos && rasPos.length >= 3) {
            if (!isUpdatingFromRAS) {
                ras_model.setProperty(0, "value", String(Math.round(rasPos[0])))
                ras_model.setProperty(1, "value", String(Math.round(rasPos[1])))
                ras_model.setProperty(2, "value", String(Math.round(rasPos[2])))
            }
            if (!isUpdatingFromIJK) {
                ijk_model.setProperty(0, "value", String(Math.round(itkViwer.sagittalSlice)))
                ijk_model.setProperty(1, "value", String(Math.round(itkViwer.maxCoronalSlice - itkViwer.coronalSlice)))
                ijk_model.setProperty(2, "value", String(Math.round(itkViwer.axialSlice)))
            }
            updateTimer.restart()
        }

        if (shouldPick) {
            windowRoot2.requestAddSelectedPoint(Qt.vector3d(rasPos[0], rasPos[1], rasPos[2]))
        }
    }

    Component.onCompleted: {
        crosshairX = 0.5
        crosshairY = 0.5
        crosshairZ = 0.5
    }
}
