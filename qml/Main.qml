import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts

ApplicationWindow {
    id: window
    width: 1520
    height: 940
    visible: true
    title: "Crash ANALYZER Android"
    color: "#f4f1ec"

    property bool detailsCollapsed: false
    readonly property int focusedReportCardHeight: Math.max(620, flickArea.height - pageHeaderRow.implicitHeight - contentColumn.spacing)

    readonly property color bgTop: "#f7f4ef"
    readonly property color bgBottom: "#efebe4"
    readonly property color cardColor: "#fbfaf7"
    readonly property color cardBorder: "#ded8cf"
    readonly property color textColor: "#18212c"
    readonly property color mutedColor: "#6f7a88"
    readonly property color accent: "#0f6d68"
    readonly property color accentStrong: "#0b5b57"
    readonly property color reportColor: "#1a1f24"
    readonly property color reportBorder: "#28313a"
    readonly property color reportTextColor: "#d8e0ea"
    readonly property color crashFill: "#583033"
    readonly property color missingFill: "#4b3d24"
    readonly property color resolvedFill: "#1f3b35"
    readonly property color sectionFill: "#232a31"
    readonly property color statusInfoFill: "#edf4ff"
    readonly property color statusInfoBorder: "#cddcf3"
    readonly property color statusInfoText: "#36506e"
    readonly property color statusSuccessFill: "#eaf6ef"
    readonly property color statusSuccessBorder: "#cfe1d3"
    readonly property color statusSuccessText: "#2f6a47"
    readonly property color statusWarningFill: "#fff5e8"
    readonly property color statusWarningBorder: "#edd9b8"
    readonly property color statusWarningText: "#8d651e"
    readonly property color statusErrorFill: "#fff0ef"
    readonly property color statusErrorBorder: "#efcfcb"
    readonly property color statusErrorText: "#9f423f"

    function moduleStripe(category) {
        if (category === "business")
            return "#d05a45"
        if (category === "system")
            return "#c59a42"
        return "#4a9777"
    }

    function reportLineFill(category, lineText) {
        if (category === "crash")
            return crashFill
        if (category === "missing")
            return missingFill
        if (category === "resolved")
            return resolvedFill
        if (lineText.startsWith("Operating system:")
                || lineText.startsWith("CPU:")
                || lineText.startsWith("Crash reason:")
                || lineText.startsWith("Crash address:")
                || lineText.startsWith("Thread ")
                || lineText.startsWith("Loaded modules:")) {
            return sectionFill
        }
        return "transparent"
    }

    function reportLineText(category, lineText) {
        if (category === "crash")
            return "#ffe5e5"
        if (category === "missing")
            return "#efd8a6"
        if (category === "resolved")
            return "#c8ece1"
        if (lineText.startsWith("Operating system:")
                || lineText.startsWith("CPU:")
                || lineText.startsWith("Crash reason:")
                || lineText.startsWith("Crash address:")
                || lineText.startsWith("Thread ")
                || lineText.startsWith("Loaded modules:")) {
            return "#eef4fb"
        }
        return reportTextColor
    }

    function summaryStripText() {
        var parts = []
        if (controller.crashedThread && controller.crashedThread !== "Not analyzed")
            parts.push(controller.crashedThread)
        if (controller.likelyFrame && controller.likelyFrame !== "Not analyzed")
            parts.push(controller.likelyFrame)
        if (controller.missingSummary)
            parts.push(controller.missingSummary)
        return parts.length > 0 ? parts.join(" / ") : "Load a report preview or start an analysis."
    }

    function normalizeLocalPath(value) {
        if (value === undefined || value === null)
            return ""

        if (typeof value === "string") {
            if (value.startsWith("file:///"))
                return decodeURIComponent(value.substring(8))
            if (value.startsWith("file://"))
                return decodeURIComponent(value.substring(7))
            return value
        }

        if (value.toLocalFile)
            return value.toLocalFile()

        if (value.toString)
            return normalizeLocalPath(value.toString())

        return ""
    }

    function selectedFilePath(dialog) {
        if (dialog.selectedFile !== undefined) {
            const singlePath = normalizeLocalPath(dialog.selectedFile)
            if (singlePath.length > 0)
                return singlePath
        }

        if (dialog.selectedFiles !== undefined && dialog.selectedFiles.length > 0)
            return normalizeLocalPath(dialog.selectedFiles[0])

        return ""
    }

    function statusFill(kind) {
        if (kind === "error")
            return statusErrorFill
        if (kind === "warning")
            return statusWarningFill
        if (kind === "success")
            return statusSuccessFill
        return statusInfoFill
    }

    function statusBorder(kind) {
        if (kind === "error")
            return statusErrorBorder
        if (kind === "warning")
            return statusWarningBorder
        if (kind === "success")
            return statusSuccessBorder
        return statusInfoBorder
    }

    function statusText(kind) {
        if (kind === "error")
            return statusErrorText
        if (kind === "warning")
            return statusWarningText
        if (kind === "success")
            return statusSuccessText
        return statusInfoText
    }

    component ActionButton : Button {
        id: actionButton
        property bool primary: false

        implicitHeight: 42
        implicitWidth: 122
        padding: 0

        contentItem: Text {
            text: actionButton.text
            color: actionButton.primary ? "#ffffff" : window.textColor
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            font.pixelSize: 14
            font.bold: true
        }

        background: Rectangle {
            radius: 14
            color: actionButton.primary ? window.accent : "#ffffff"
            border.width: 1
            border.color: actionButton.primary ? "#0d756f" : "#d6d0c7"
        }
    }

    component CardToolButton : Button {
        id: cardToolButton
        property bool emphasized: false

        implicitHeight: 34
        implicitWidth: Math.max(104, buttonText.implicitWidth + 28)
        padding: 0

        contentItem: Text {
            id: buttonText
            text: cardToolButton.text
            color: cardToolButton.emphasized ? "#ffffff" : window.accentStrong
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            font.pixelSize: 12
            font.bold: true
        }

        background: Rectangle {
            radius: 17
            color: cardToolButton.emphasized ? window.accent : "#eef5f3"
            border.width: 1
            border.color: cardToolButton.emphasized ? "#0d756f" : "#cfe2dd"
        }
    }

    component ChevronButton : Button {
        id: chevronButton

        implicitWidth: 40
        implicitHeight: 40
        padding: 0

        contentItem: Text {
            text: chevronButton.text
            color: window.accentStrong
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            font.pixelSize: 16
            font.bold: true
        }

        background: Rectangle {
            radius: 20
            color: "#eef5f3"
            border.width: 1
            border.color: "#cfe2dd"
        }
    }

    component FilterButton : Button {
        id: filterButton
        property bool active: false

        implicitHeight: 38
        implicitWidth: 118
        padding: 0

        contentItem: Text {
            text: filterButton.text
            color: filterButton.active ? "#ffffff" : window.textColor
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            font.pixelSize: 13
            font.bold: true
        }

        background: Rectangle {
            radius: 19
            color: filterButton.active ? window.accent : "#ffffff"
            border.width: 1
            border.color: filterButton.active ? "#0d756f" : "#dad5cc"
        }
    }

    component StatusPill : Rectangle {
        id: statusPill
        property string labelText: ""
        property color fillColor: "#eef3f2"
        property color strokeColor: "#d5dfdc"
        property color textFill: "#2d6157"

        radius: 22
        color: fillColor
        border.width: 1
        border.color: strokeColor
        implicitHeight: 44
        implicitWidth: label.implicitWidth + 28

        Label {
            id: label
            anchors.centerIn: parent
            text: statusPill.labelText
            color: statusPill.textFill
            font.pixelSize: 14
            font.bold: true
        }
    }

    component PathCard : Rectangle {
        id: pathCard
        property string titleText: ""
        property string descriptionText: ""
        property string pathText: ""
        property string primaryText: ""
        property string secondaryText: ""
        property var primaryHandler: null
        property var secondaryHandler: null

        radius: 18
        color: window.cardColor
        border.width: 1
        border.color: window.cardBorder
        implicitHeight: Math.max(176, cardLayout.implicitHeight + 28)

        ColumnLayout {
            id: cardLayout
            anchors.fill: parent
            anchors.margins: 14
            spacing: 8

            Label {
                text: pathCard.titleText
                color: window.textColor
                font.pixelSize: 17
                font.bold: true
            }

            Label {
                text: pathCard.descriptionText
                color: window.mutedColor
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
            }

            Rectangle {
                Layout.fillWidth: true
                implicitHeight: Math.max(58, pathValueLabel.implicitHeight + 22)
                radius: 12
                color: "#f2eee7"
                border.width: 1
                border.color: "#e2dbcf"

                Label {
                    id: pathValueLabel
                    anchors.fill: parent
                    anchors.margins: 10
                    text: pathCard.pathText.length > 0 ? pathCard.pathText : "Not selected"
                    color: pathCard.pathText.length > 0 ? "#47505d" : "#8a92a0"
                    font.family: "Cascadia Code"
                    font.pixelSize: 12
                    wrapMode: Text.WrapAnywhere
                    verticalAlignment: Text.AlignTop
                }
            }

            RowLayout {
                spacing: 8

                CardToolButton {
                    visible: pathCard.primaryText.length > 0
                    text: pathCard.primaryText
                    emphasized: true
                    onClicked: if (pathCard.primaryHandler) pathCard.primaryHandler()
                }

                CardToolButton {
                    visible: pathCard.secondaryText.length > 0
                    text: pathCard.secondaryText
                    onClicked: if (pathCard.secondaryHandler) pathCard.secondaryHandler()
                }
            }
        }
    }

    component SummaryCard : Rectangle {
        id: summaryCard
        property string titleText: ""
        property string valueText: ""
        property string detailText: ""
        property color stripeColor: "#c95d47"
        property color fillColor: "#fff8f6"

        radius: 18
        color: fillColor
        border.width: 1
        border.color: window.cardBorder

        Rectangle {
            anchors.left: parent.left
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            width: 6
            radius: 18
            color: summaryCard.stripeColor
        }

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 14
            anchors.leftMargin: 20
            spacing: 4

            Label {
                text: summaryCard.titleText
                color: window.mutedColor
                font.pixelSize: 12
                font.letterSpacing: 1.2
            }

            Label {
                text: summaryCard.valueText
                color: window.textColor
                font.pixelSize: 19
                font.bold: true
                wrapMode: Text.WrapAnywhere
                Layout.fillWidth: true
            }

            Label {
                text: summaryCard.detailText
                color: window.mutedColor
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
            }
        }
    }

    Rectangle {
        anchors.fill: parent
        gradient: Gradient {
            orientation: Gradient.Vertical
            GradientStop { position: 0.0; color: window.bgTop }
            GradientStop { position: 1.0; color: window.bgBottom }
        }
    }

    FileDialog {
        id: dmpDialog
        title: "Select DMP File"
        nameFilters: ["Dump Files (*.dmp)", "All Files (*)"]
        fileMode: FileDialog.OpenFile
        onAccepted: controller.dmpFile = window.selectedFilePath(dmpDialog)
    }

    FileDialog {
        id: packageFileDialog
        title: "Select APK or SO File"
        nameFilters: ["APK or SO (*.apk *.so)", "APK Files (*.apk)", "Shared Libraries (*.so)", "All Files (*)"]
        fileMode: FileDialog.OpenFile
        onAccepted: controller.packagePath = window.selectedFilePath(packageFileDialog)
    }

    FolderDialog {
        id: soFolderDialog
        title: "Select SO Folder"
        onAccepted: controller.packagePath = window.normalizeLocalPath(selectedFolder)
    }

    FolderDialog {
        id: symbolsDirDialog
        title: "Select symbols Folder"
        onAccepted: controller.symbolsDir = window.normalizeLocalPath(selectedFolder)
    }

    FileDialog {
        id: exportDialog
        title: "Export report.txt"
        fileMode: FileDialog.SaveFile
        currentFile: "report.txt"
        nameFilters: ["Text Files (*.txt)", "All Files (*)"]
        onAccepted: controller.exportReport(window.selectedFilePath(exportDialog))
    }

    Flickable {
        id: flickArea
        anchors.fill: parent
        anchors.margins: 24
        contentWidth: width
        contentHeight: contentColumn.implicitHeight + 24
        clip: true
        boundsBehavior: Flickable.StopAtBounds

        ScrollBar.vertical: ScrollBar { }

        ColumnLayout {
            id: contentColumn
            width: parent.width
            spacing: 18

            RowLayout {
                id: pageHeaderRow
                Layout.fillWidth: true
                spacing: 16

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 4

                    Label {
                        text: "Android Crash Report Viewer"
                        color: window.mutedColor
                        font.pixelSize: 12
                        font.letterSpacing: 2
                    }

                    Label {
                        text: "Crash ANALYZER Android"
                        color: window.textColor
                        font.pixelSize: 34
                        font.bold: true
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        implicitHeight: statusLabel.implicitHeight + 20
                        radius: 14
                        color: window.statusFill(controller.statusKind)
                        border.width: 1
                        border.color: window.statusBorder(controller.statusKind)

                        Label {
                            id: statusLabel
                            anchors.fill: parent
                            anchors.margins: 10
                            text: controller.statusMessage
                            color: window.statusText(controller.statusKind)
                            font.pixelSize: 13
                            wrapMode: Text.WordWrap
                            verticalAlignment: Text.AlignVCenter
                        }
                    }
                }

                RowLayout {
                    spacing: 10

                    ActionButton {
                        text: "Export Report"
                        enabled: controller.hasReport
                        onClicked: exportDialog.open()
                    }

                    ActionButton {
                        text: controller.analyzing ? "Analyzing..." : "Start Analysis"
                        primary: true
                        enabled: !controller.analyzing
                        onClicked: controller.analyze()
                    }

                    BusyIndicator {
                        running: controller.analyzing
                        visible: controller.analyzing
                        Layout.alignment: Qt.AlignVCenter
                    }
                }
            }

            Rectangle {
                id: reportCard
                Layout.fillWidth: true
                Layout.preferredHeight: window.detailsCollapsed
                                        ? window.focusedReportCardHeight
                                        : Math.max(
                                              420,
                                              reportHeaderRow.implicitHeight
                                              + reportSummaryBar.implicitHeight
                                              + reportToolbarRow.implicitHeight
                                              + reportCardLayout.spacing * 3
                                              + 220
                                              + 40)
                radius: 26
                color: window.cardColor
                border.width: 1
                border.color: window.cardBorder
                clip: true

                ColumnLayout {
                    id: reportCardLayout
                    anchors.fill: parent
                    anchors.margins: 20
                    spacing: 16

                    RowLayout {
                        id: reportHeaderRow
                        Layout.fillWidth: true
                        spacing: 14

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 4

                            Label {
                                text: "REPORT VIEWER"
                                color: window.mutedColor
                                font.pixelSize: 13
                                font.letterSpacing: 3
                                font.bold: true
                            }

                            Label {
                                text: "\u5b8c\u6574\u5d29\u6e83\u62a5\u544a"
                                color: window.textColor
                                font.pixelSize: 24
                                font.bold: true
                            }
                        }

                        Item {
                            Layout.fillWidth: true
                            implicitHeight: pillFlow.implicitHeight

                            Flow {
                                id: pillFlow
                                anchors.right: parent.right
                                width: parent.width
                                layoutDirection: Qt.RightToLeft
                                spacing: 10

                                StatusPill {
                                    labelText: "Crash thread"
                                    fillColor: "#f8ecea"
                                    strokeColor: "#edd3cf"
                                    textFill: "#b1464b"
                                }

                                StatusPill {
                                    labelText: "Missing modules"
                                    fillColor: "#f8f1e4"
                                    strokeColor: "#ead9b5"
                                    textFill: "#966f1d"
                                }

                                StatusPill {
                                    labelText: "Resolved business frames"
                                    fillColor: "#edf4ef"
                                    strokeColor: "#d6e1d8"
                                    textFill: "#2f7758"
                                }
                            }
                        }
                    }

                    Rectangle {
                        id: reportSummaryBar
                        Layout.fillWidth: true
                        implicitHeight: summaryText.implicitHeight + 24
                        radius: 18
                        color: "#ffffff"
                        border.width: 1
                        border.color: "#dad4cb"

                        Label {
                            id: summaryText
                            anchors.fill: parent
                            anchors.margins: 12
                            text: window.summaryStripText()
                            color: window.textColor
                            font.pixelSize: 16
                            font.bold: true
                            wrapMode: Text.WrapAnywhere
                            verticalAlignment: Text.AlignVCenter
                        }
                    }

                    RowLayout {
                        id: reportToolbarRow
                        Layout.fillWidth: true
                        spacing: 12

                        Item {
                            Layout.fillWidth: true
                            implicitHeight: filterFlow.implicitHeight

                            Flow {
                                id: filterFlow
                                width: parent.width
                                spacing: 10

                                FilterButton {
                                    text: "All"
                                    active: controller.reportFilter === "all"
                                    onClicked: controller.reportFilter = "all"
                                }

                                FilterButton {
                                    text: "Only crash"
                                    active: controller.reportFilter === "crash"
                                    onClicked: controller.reportFilter = "crash"
                                }

                                FilterButton {
                                    text: "Only missing"
                                    active: controller.reportFilter === "missing"
                                    onClicked: controller.reportFilter = "missing"
                                }

                                FilterButton {
                                    text: "Only resolved"
                                    active: controller.reportFilter === "resolved"
                                    onClicked: controller.reportFilter = "resolved"
                                }
                            }
                        }

                        ChevronButton {
                            text: window.detailsCollapsed ? "\u25bc" : "\u25b2"
                            Layout.alignment: Qt.AlignVCenter
                            onClicked: window.detailsCollapsed = !window.detailsCollapsed
                            ToolTip.visible: hovered
                            ToolTip.text: window.detailsCollapsed ? "Show lower panels" : "Hide lower panels"
                        }
                    }

                    Rectangle {
                        id: reportPanel
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        Layout.preferredHeight: Math.max(
                                                    window.detailsCollapsed ? 340 : 220,
                                                    reportCard.height
                                                    - reportHeaderRow.implicitHeight
                                                    - reportSummaryBar.implicitHeight
                                                    - reportToolbarRow.implicitHeight
                                                    - reportCardLayout.spacing * 3
                                                    - 40)
                        Layout.minimumHeight: 0
                        radius: 22
                        color: window.reportColor
                        border.width: 1
                        border.color: window.reportBorder
                        clip: true

                        ListView {
                            id: reportList
                            anchors.fill: parent
                            anchors.margins: 14
                            clip: true
                            spacing: 4
                            reuseItems: true
                            cacheBuffer: 1200
                            model: controller.reportLinesModel

                            ScrollBar.vertical: ScrollBar { }

                            delegate: Item {
                                id: reportRow
                                required property string text
                                required property string category

                                width: Math.max(0, (ListView.view ? ListView.view.width : 0) - 6)
                                clip: true
                                property color fillColor: window.reportLineFill(category, text)
                                property color lineColor: window.reportLineText(category, text)
                                implicitHeight: lineLabel.implicitHeight + (fillColor === "transparent" ? 6 : 10)

                                Rectangle {
                                    anchors.fill: parent
                                    radius: 10
                                    color: reportRow.fillColor
                                    visible: reportRow.fillColor !== "transparent"
                                }

                                Text {
                                    id: lineLabel
                                    anchors.left: parent.left
                                    anchors.right: parent.right
                                    anchors.top: parent.top
                                    anchors.margins: 6
                                    text: reportRow.text
                                    color: reportRow.lineColor
                                    font.family: "Cascadia Code"
                                    font.pixelSize: 13
                                    wrapMode: Text.WrapAnywhere
                                }
                            }

                            Rectangle {
                                anchors.centerIn: parent
                                width: 420
                                height: 112
                                radius: 16
                                color: "#232a31"
                                border.width: 1
                                border.color: "#34404c"
                                visible: controller.reportLinesModel.count === 0

                                Label {
                                    anchors.fill: parent
                                    anchors.margins: 16
                                    text: "No lines are available for the current filter."
                                    color: "#d8e0ea"
                                    wrapMode: Text.WordWrap
                                    verticalAlignment: Text.AlignVCenter
                                }
                            }
                        }
                    }
                }
            }

            ColumnLayout {
                Layout.fillWidth: true
                Layout.preferredHeight: visible ? implicitHeight : 0
                spacing: 18
                visible: !window.detailsCollapsed

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 14

                    PathCard {
                        Layout.fillWidth: true
                        Layout.alignment: Qt.AlignTop
                        titleText: "DMP File"
                        descriptionText: "A single .dmp used for crash report generation."
                        pathText: controller.dmpFile
                        primaryText: "Select DMP"
                        primaryHandler: function() { dmpDialog.open() }
                    }

                    PathCard {
                        Layout.fillWidth: true
                        Layout.alignment: Qt.AlignTop
                        titleText: "APK / SO / SO Folder"
                        descriptionText: "APK extraction and direct SO input are both supported."
                        pathText: controller.packagePath
                        primaryText: "Select APK / SO"
                        secondaryText: "Select Folder"
                        primaryHandler: function() { packageFileDialog.open() }
                        secondaryHandler: function() { soFolderDialog.open() }
                    }

                    PathCard {
                        Layout.fillWidth: true
                        Layout.alignment: Qt.AlignTop
                        titleText: "symbols Folder"
                        descriptionText: "Generated .sym files are stored by module name and debugId."
                        pathText: controller.symbolsDir
                        primaryText: "Select Symbols"
                        primaryHandler: function() { symbolsDirDialog.open() }
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 12

                    SummaryCard {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 112
                        titleText: "Crash Reason"
                        valueText: controller.crashReason
                        detailText: "Current crash type"
                        stripeColor: "#cc5a50"
                        fillColor: "#fff6f6"
                    }

                    SummaryCard {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 112
                        titleText: "Crashed Thread"
                        valueText: controller.crashedThread
                        detailText: "Read this first"
                        stripeColor: "#de8b3b"
                        fillColor: "#fffaf4"
                    }

                    SummaryCard {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 112
                        titleText: "Likely Business Frame"
                        valueText: controller.likelyFrame
                        detailText: "First resolved business frame"
                        stripeColor: "#4b9b75"
                        fillColor: "#f5fbf8"
                    }

                    SummaryCard {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 112
                        titleText: "Missing Symbols"
                        valueText: controller.missingSummary
                        detailText: "Modules worth fixing first"
                        stripeColor: "#c39a44"
                        fillColor: "#fffaf3"
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 300
                    radius: 24
                    color: window.cardColor
                    border.width: 1
                    border.color: window.cardBorder

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 18
                        spacing: 14

                        RowLayout {
                            Layout.fillWidth: true

                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 4

                                Label {
                                    text: "Priority Missing Modules"
                                    color: window.textColor
                                    font.pixelSize: 22
                                    font.bold: true
                                }

                                Label {
                                    text: controller.missingModulesModel.count > 0
                                          ? "These modules still block a cleaner stack trace."
                                          : "No missing-symbol modules were detected yet."
                                    color: window.mutedColor
                                    wrapMode: Text.WordWrap
                                    Layout.fillWidth: true
                                }
                            }

                            Rectangle {
                                radius: 999
                                color: "#fff0e8"
                                border.width: 1
                                border.color: "#f0cabd"
                                implicitWidth: 74
                                implicitHeight: 36

                                Label {
                                    anchors.centerIn: parent
                                    text: controller.missingModulesModel.count
                                    color: "#a54a2f"
                                    font.pixelSize: 16
                                    font.bold: true
                                }
                            }
                        }

                        Rectangle {
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            radius: 18
                            color: "#f7f3ec"
                            border.width: 1
                            border.color: "#e2dacd"

                            ListView {
                                anchors.fill: parent
                                anchors.margins: 10
                                clip: true
                                spacing: 10
                                reuseItems: true
                                cacheBuffer: 400
                                model: controller.missingModulesModel

                                ScrollBar.vertical: ScrollBar { }

                                delegate: Rectangle {
                                    id: moduleRow
                                    required property string name
                                    required property string detail
                                    required property string category

                                    width: ListView.view.width
                                    height: moduleColumn.implicitHeight + 24
                                    radius: 16
                                    color: "#ffffff"
                                    border.width: 1
                                    border.color: "#e1dbd2"

                                    Rectangle {
                                        anchors.left: parent.left
                                        anchors.top: parent.top
                                        anchors.bottom: parent.bottom
                                        width: 6
                                        radius: 16
                                        color: window.moduleStripe(moduleRow.category)
                                    }

                                    Column {
                                        id: moduleColumn
                                        anchors.left: parent.left
                                        anchors.right: parent.right
                                        anchors.top: parent.top
                                        anchors.margins: 12
                                        anchors.leftMargin: 20
                                        spacing: 6

                                        Label {
                                            width: parent.width
                                            text: moduleRow.name
                                            color: window.textColor
                                            font.pixelSize: 15
                                            font.bold: true
                                            wrapMode: Text.WrapAnywhere
                                        }

                                        Label {
                                            width: parent.width
                                            text: moduleRow.category === "business" ? "Business" : "System / Runtime"
                                            color: moduleRow.category === "business" ? "#b84c40" : "#9a751f"
                                            font.pixelSize: 12
                                            font.bold: true
                                        }

                                        Label {
                                            width: parent.width
                                            text: moduleRow.detail
                                            color: window.mutedColor
                                            wrapMode: Text.WordWrap
                                        }
                                    }
                                }

                                Rectangle {
                                    anchors.centerIn: parent
                                    width: 420
                                    height: 112
                                    radius: 16
                                    color: "#f4efe7"
                                    border.width: 1
                                    border.color: "#e2dacd"
                                    visible: controller.missingModulesModel.count === 0

                                    Label {
                                        anchors.fill: parent
                                        anchors.margins: 16
                                        text: "This section will fill after preview or analysis finds modules with missing symbols."
                                        color: window.mutedColor
                                        wrapMode: Text.WordWrap
                                        verticalAlignment: Text.AlignVCenter
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}
