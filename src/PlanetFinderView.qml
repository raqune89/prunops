import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: root
    signal planCreated()

    property int selectedRow: 0
    property string sortKey: ""
    property bool sortAsc: true
    readonly property alias normalEnvChecked: normalCheck.checked

    function resetNormalEnv() {
        normalCheck.checked = false
        runSearch()
    }

    readonly property var sortedPlanets: {
        const list = backend.planetSearchResults || []
        if (list.length === 0 || !root.sortKey) return list
        const key = root.sortKey
        const asc = root.sortAsc
        const copy = list.slice()
        copy.sort(function(a, b) {
            if (key === "jumps") {
                const ja = Number(a.jumps) < 0 ? 9999 : Number(a.jumps)
                const jb = Number(b.jumps) < 0 ? 9999 : Number(b.jumps)
                return asc ? (ja - jb) : (jb - ja)
            }
            if (key === "fertilityPct") {
                const fa = a.fertile ? Number(a.fertilityPct) : -9999
                const fb = b.fertile ? Number(b.fertilityPct) : -9999
                return asc ? (fa - fb) : (fb - fa)
            }
            if (key === "normalEnv") {
                const ea = a.normalEnv ? 0 : 1
                const eb = b.normalEnv ? 0 : 1
                return asc ? (ea - eb) : (eb - ea)
            }
            const sa = String(a[key] || "").toLowerCase()
            const sb = String(b[key] || "").toLowerCase()
            return asc ? sa.localeCompare(sb) : sb.localeCompare(sa)
        })
        return copy
    }

    readonly property var selectedPlanet: {
        const list = root.sortedPlanets || []
        if (list.length === 0) return null
        return list[Math.min(root.selectedRow, list.length - 1)]
    }

    function focusSearch() { queryField.forceActiveFocus() }

    function openPlanet(query) {
        resField.text = ""
        minConcField.text = ""
        fertileCheck.checked = false
        normalCheck.checked = false
        maxJumpsBox.currentIndex = 0
        cogcBox.currentIndex = 0
        queryField.text = String(query || "")
        root.sortKey = ""
        runSearch()
        root.selectedRow = 0
    }

    function runSearch() {
        root.selectedRow = 0
        const jumpsVal = maxJumpsBox.currentIndex === 0 ? 99 : parseInt(maxJumpsBox.currentText)
        const cogcVal = cogcBox.currentIndex === 0 ? "" : cogcBox.currentText
        backend.searchPlanets(
            queryField.text,
            resField.text,
            parseFloat(minConcField.text) || 0,
            fertileCheck.checked,
            normalCheck.checked,
            cogcVal,
            isNaN(jumpsVal) ? 99 : jumpsVal
        )
    }

    function fmtDec(v, d) {
        const _lang = translator.language
        return Number(v || 0).toLocaleString(Qt.locale(), 'f', d)
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 4
        spacing: 4

        // Top Filter Tile
        ApexTile {
            objectName: "finderFilterTile"
            Layout.fillWidth: true
            implicitHeight: filterBody.implicitHeight + 34
            cmd: "PLI"
            title: qsTr("Galaxy Planet Finder")
            metaText: qsTr("%1 planets indexed · Hub %2").arg(backend.galaxyPlanetCount).arg(backend.exchange)
            metaColor: backend.galaxyPlanetCount > 100 ? theme.green : theme.yellow

            ColumnLayout {
                id: filterBody
                anchors.fill: parent
                anchors.margins: 6
                spacing: 6

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 6

                    ApexInput { id: queryField; Layout.preferredWidth: 160; placeholderText: qsTr("Planet name or ID..."); onTextChanged: root.runSearch() }
                    ApexInput { id: resField; Layout.preferredWidth: 96; placeholderText: qsTr("Res (H2O, FEO)"); onTextChanged: root.runSearch() }
                    ApexInput { id: minConcField; Layout.preferredWidth: 64; placeholderText: qsTr("Min %"); inputMethodHints: Qt.ImhFormattedNumbersOnly; onTextChanged: root.runSearch() }
                    Label { text: qsTr("Jumps ≤"); font.pixelSize: 10; color: theme.muted }
                    ApexSelect { id: maxJumpsBox; Layout.preferredWidth: 64; model: ["Any", "1", "2", "3", "4", "5", "8", "12"]; onActivated: root.runSearch() }
                    Label { text: qsTr("COGC"); font.pixelSize: 10; color: theme.muted }
                    ApexSelect {
                        id: cogcBox
                        Layout.preferredWidth: 144
                        model: ["Any", "AGRICULTURE", "FOOD_INDUSTRIES", "RESOURCE_EXTRACTION", "METALLURGY", "MANUFACTURING", "CHEMISTRY", "CONSTRUCTION", "ELECTRONICS", "FUEL_REFINING"]
                        onActivated: root.runSearch()
                    }
                    CheckBox { id: fertileCheck; implicitHeight: 22; text: qsTr("Fertile"); font.pixelSize: 10; onToggled: root.runSearch() }
                    CheckBox { id: normalCheck; objectName: "finderNormalEnvCheck"; implicitHeight: 22; text: qsTr("Normal Env"); font.pixelSize: 10; onToggled: root.runSearch() }

                    Item { Layout.fillWidth: true }

                    ApexButton {
                        primary: true
                        enabled: !backend.syncingGalaxy
                        text: backend.syncingGalaxy ? qsTr("SYNCING GALAXY...") : qsTr("SYNC 4,576 PLANETS")
                        onClicked: backend.syncGalaxy()
                    }
                }
            }
        }

        // Results Table Tile
        ApexTile {
            Layout.fillWidth: true
            Layout.fillHeight: true
            cmd: "RES"
            title: qsTr("Matching Planets")
            metaText: qsTr("%1 shown (ranked by jumps to %2)").arg(backend.planetSearchResults.length).arg(backend.exchange)
            metaColor: theme.cyan

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 6
                spacing: 0

                RowLayout {
                    Layout.fillWidth: true
                    implicitHeight: 20
                    spacing: 8
                    SortHeader { Layout.preferredWidth: 68; text: qsTr("ID"); sortKey: "naturalId"; currentKey: root.sortKey; ascending: root.sortAsc; defaultAsc: true; toolTip: qsTr("Planet natural identifier (double-click any row to open its PLI Inspector buffer)."); onToggled: function(k, a) { root.sortKey = k; root.sortAsc = a; root.selectedRow = 0 } }
                    SortHeader { Layout.preferredWidth: 120; text: qsTr("Planet"); sortKey: "name"; currentKey: root.sortKey; ascending: root.sortAsc; defaultAsc: true; toolTip: qsTr("Planet name (click to sort alphabetically)."); onToggled: function(k, a) { root.sortKey = k; root.sortAsc = a; root.selectedRow = 0 } }
                    SortHeader { Layout.preferredWidth: 44; text: qsTr("Jmp"); sortKey: "jumps"; currentKey: root.sortKey; ascending: root.sortAsc; defaultAsc: true; horizontalAlignment: Text.AlignRight; toolTip: qsTr("Exact shortest-path FTL jump count from your active CX hub."); onToggled: function(k, a) { root.sortKey = k; root.sortAsc = a; root.selectedRow = 0 } }
                    SortHeader { Layout.preferredWidth: 56; text: qsTr("Fert %"); sortKey: "fertilityPct"; currentKey: root.sortKey; ascending: root.sortAsc; horizontalAlignment: Text.AlignRight; toolTip: qsTr("Agricultural fertility bonus for FRM / ORC buildings (— if barren)."); onToggled: function(k, a) { root.sortKey = k; root.sortAsc = a; root.selectedRow = 0 } }
                    SortHeader { Layout.preferredWidth: 60; text: qsTr("Env"); sortKey: "normalEnv"; currentKey: root.sortKey; ascending: root.sortAsc; defaultAsc: true; horizontalAlignment: Text.AlignHCenter; toolTip: qsTr("NORM = Normal environment (no extra construction mats). HARSH = Needs extra gravity/temp/pressure mats."); onToggled: function(k, a) { root.sortKey = k; root.sortAsc = a; root.selectedRow = 0 } }
                    SortHeader { Layout.preferredWidth: 138; text: qsTr("G / T / P"); toolTip: qsTr("Surface Gravity (g), Temperature (°C), and Atmospheric Pressure (bar).") }
                    SortHeader { Layout.preferredWidth: 128; text: qsTr("Active COGC"); sortKey: "cogc"; currentKey: root.sortKey; ascending: root.sortAsc; defaultAsc: true; toolTip: qsTr("Active Chamber of Global Commerce program (+25% efficiency for the matching industry)."); onToggled: function(k, a) { root.sortKey = k; root.sortAsc = a; root.selectedRow = 0 } }
                    SortHeader { Layout.fillWidth: true; text: qsTr("Deposits"); toolTip: qsTr("Extractable planetary resource deposits and daily concentration %.") }
                    Item { Layout.preferredWidth: 66 }
                }
                Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: theme.divider }

                ListView {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    spacing: 0
                    model: root.sortedPlanets
                    delegate: Rectangle {
                        id: plRow
                        required property int index
                        required property var modelData
                        readonly property bool sel: index === root.selectedRow
                        width: ListView.view.width
                        height: 25
                        color: sel ? "#332a17" : (index % 2 === 1 ? theme.rowAlt : "transparent")

                        Rectangle { anchors.left: parent.left; anchors.right: parent.right; anchors.bottom: parent.bottom; height: 1; color: "#28292c" }

                        MouseArea {
                            anchors.fill: parent
                            onClicked: root.selectedRow = plRow.index
                            onDoubleClicked: backend.requestInspect("PLI", plRow.modelData.naturalId)
                        }

                        RowLayout {
                            anchors.fill: parent
                            spacing: 8
                            Label { Layout.preferredWidth: 68; text: plRow.modelData.naturalId; font.pixelSize: 11; font.bold: true; color: theme.cyan }
                            Label { Layout.preferredWidth: 120; text: plRow.modelData.name; font.pixelSize: 11; elide: Text.ElideRight }
                            Label {
                                Layout.preferredWidth: 44
                                text: Number(plRow.modelData.jumps) >= 0 ? String(plRow.modelData.jumps) : "—"
                                font.pixelSize: 11; font.bold: true; horizontalAlignment: Text.AlignRight
                                color: Number(plRow.modelData.jumps) >= 0 && Number(plRow.modelData.jumps) <= 2 ? theme.green : theme.accent
                            }
                            Label {
                                Layout.preferredWidth: 56
                                text: plRow.modelData.fertile ? (root.fmtDec(plRow.modelData.fertilityPct, 0) + "%") : "—"
                                font.pixelSize: 11; horizontalAlignment: Text.AlignRight
                                color: plRow.modelData.fertile ? theme.green : theme.muted
                            }
                            Label {
                                Layout.preferredWidth: 60
                                text: plRow.modelData.normalEnv ? qsTr("NORMAL") : qsTr("HARSH")
                                font.pixelSize: 9; font.bold: true; horizontalAlignment: Text.AlignHCenter
                                color: plRow.modelData.normalEnv ? theme.green : theme.yellow
                            }
                            Label {
                                Layout.preferredWidth: 138
                                text: root.fmtDec(plRow.modelData.gravity, 2) + "g · " + root.fmtDec(plRow.modelData.temperature, 0) + "°C · " + root.fmtDec(plRow.modelData.pressure, 1) + "b"
                                font.pixelSize: 10; color: theme.muted
                            }
                            Label {
                                Layout.preferredWidth: 128
                                text: plRow.modelData.cogc
                                font.pixelSize: 10; elide: Text.ElideRight
                                color: plRow.modelData.cogc !== "None" ? theme.accent : theme.muted
                            }
                            Label { Layout.fillWidth: true; text: plRow.modelData.resources; font.pixelSize: 10; color: theme.foreground; elide: Text.ElideRight }
                            ApexButton {
                                Layout.preferredWidth: 64
                                primary: true
                                text: qsTr("+ PLAN")
                                onClicked: {
                                    backend.createPlan(plRow.modelData.name + " Plan", plRow.modelData.naturalId)
                                    root.planCreated()
                                }
                            }
                        }
                    }
                }

                // Helpful inline banner when full 4,576 galaxy cache isn't downloaded yet
                Rectangle {
                    Layout.fillWidth: true
                    Layout.topMargin: 6
                    visible: backend.galaxyPlanetCount <= 10
                    implicitHeight: 34
                    color: "#2a2417"
                    border.width: 1
                    border.color: theme.accent

                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 10
                        anchors.rightMargin: 10
                        spacing: 10
                        Label {
                            Layout.fillWidth: true
                            text: qsTr("Only your synced base planet(s) are cached locally. Click 'SYNC 4,576 PLANETS' once to index the entire galaxy (~2 MB cache) for instant scouting.")
                            font.pixelSize: 11
                            color: theme.foreground
                            elide: Text.ElideRight
                        }
                        ApexButton {
                            primary: true
                            enabled: !backend.syncingGalaxy
                            text: qsTr("DOWNLOAD GALAXY INDEX")
                            onClicked: backend.syncGalaxy()
                        }
                    }
                }
            }
        }

        // Bottom Selected Planet Detail Inspector (eliminates empty void & shows square deposit chips!)
        ApexTile {
            Layout.fillWidth: true
            implicitHeight: 156
            cmd: "PLI"
            title: root.selectedPlanet ? qsTr("Planet Details — %1 (%2)").arg(root.selectedPlanet.name).arg(root.selectedPlanet.naturalId) : qsTr("Planet Details")
            metaText: root.selectedPlanet ? (root.selectedPlanet.surface + " · " + root.selectedPlanet.cogc) : ""
            metaColor: theme.accent

            RowLayout {
                anchors.fill: parent
                anchors.margins: 10
                spacing: 18
                visible: root.selectedPlanet !== null

                // Environment & Build Reqs
                ColumnLayout {
                    Layout.preferredWidth: 320
                    spacing: 4
                    Label { text: qsTr("ENVIRONMENT & BUILD REQUIREMENTS"); font.pixelSize: 10; font.bold: true; color: theme.muted }
                    Label {
                        text: root.selectedPlanet
                              ? qsTr("Gravity: %1g  ·  Temp: %2°C  ·  Pressure: %3 bar")
                                .arg(root.fmtDec(root.selectedPlanet.gravity, 2))
                                .arg(root.fmtDec(root.selectedPlanet.temperature, 1))
                                .arg(root.fmtDec(root.selectedPlanet.pressure, 2))
                              : ""
                        font.pixelSize: 11
                    }
                    Label {
                        text: root.selectedPlanet
                              ? qsTr("Fertility: %1  ·  Jumps to %2: %3")
                                .arg(root.selectedPlanet.fertile ? (root.fmtDec(root.selectedPlanet.fertilityPct, 1) + "%") : "Infertile")
                                .arg(backend.exchange)
                                .arg(Number(root.selectedPlanet.jumps) >= 0 ? root.selectedPlanet.jumps : "—")
                              : ""
                        font.pixelSize: 11; color: theme.cyan
                    }
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 6
                        Label {
                            Layout.fillWidth: true
                            text: root.selectedPlanet ? qsTr("Extra Build Mats: %1").arg(root.selectedPlanet.envMats || "MCG") : ""
                            font.pixelSize: 11; color: root.selectedPlanet && root.selectedPlanet.normalEnv ? theme.green : theme.yellow
                            elide: Text.ElideRight
                        }
                        ApexButton {
                            compact: true
                            text: qsTr("OPEN BUFFER")
                            onClicked: if (root.selectedPlanet) backend.requestInspect("PLI", root.selectedPlanet.naturalId)
                        }
                    }
                }

                Rectangle { Layout.preferredWidth: 1; Layout.fillHeight: true; color: theme.divider }

                // Resource Deposits as 36x36 square PrUn tiles!
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 6
                    Label { text: qsTr("EXTRACTABLE RESOURCE DEPOSITS"); font.pixelSize: 10; font.bold: true; color: theme.muted }
                    Flow {
                        Layout.fillWidth: true
                        spacing: 10
                        Repeater {
                            model: root.selectedPlanet ? (root.selectedPlanet.resourceItems || []) : []
                            delegate: RowLayout {
                                required property var modelData
                                spacing: 6
                                TickerChip { ticker: modelData.ticker; tileSize: 36 }
                                ColumnLayout {
                                    spacing: 1
                                    Label { text: root.fmtDec(modelData.pct, 1) + "%"; font.pixelSize: 11; font.bold: true; color: theme.accent }
                                    Label { text: modelData.type; font.pixelSize: 9; color: theme.muted }
                                }
                            }
                        }
                    }
                }

                ApexButton {
                    primary: true
                    text: qsTr("+ PLAN BASE HERE")
                    onClicked: {
                        if (root.selectedPlanet) {
                            backend.createPlan(root.selectedPlanet.name + " Plan", root.selectedPlanet.naturalId)
                            root.planCreated()
                        }
                    }
                }
            }
        }
    }
}
