import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Type-to-search APEX autocomplete input with instant filtered suggestions.
Item {
    id: root
    property var items: []          // Array of { ticker, name, area } or strings
    property string placeholderText: qsTr("Type building...")
    property string selectedValue: ""
    property alias text: input.text
    property bool allowClear: true
    signal picked(string value)

    function clear() {
        input.text = ""
        root.selectedValue = ""
        suggestPopup.close()
    }

    implicitWidth: 180
    implicitHeight: 22

    function filteredItems() {
        const q = input.text.trim().toLowerCase()
        const out = []
        const src = root.items || []
        for (let i = 0; i < src.length; ++i) {
            const it = src[i]
            const t = typeof it === "string" ? it : (it.ticker || "")
            const n = typeof it === "string" ? "" : (it.name || "")
            const a = typeof it === "string" ? 0 : (it.area || 0)
            if (q.length === 0 || t.toLowerCase().indexOf(q) >= 0 || n.toLowerCase().indexOf(q) >= 0) {
                out.push({ ticker: t, name: n, area: a })
                if (out.length >= 25) break
            }
        }
        return out
    }

    function commitSelection(ticker) {
        root.selectedValue = ticker
        input.text = ticker
        suggestPopup.close()
        root.picked(ticker)
    }

    RowLayout {
        anchors.fill: parent
        spacing: 0

        ApexInput {
            id: input
            Layout.fillWidth: true
            Layout.fillHeight: true
            placeholderText: root.placeholderText
            onTextEdited: {
                if (text.trim() === "" && root.allowClear) {
                    root.selectedValue = ""
                    root.picked("")
                }
                suggestList.model = root.filteredItems()
                suggestList.currentIndex = 0
                if (!suggestPopup.opened && suggestList.count > 0)
                    suggestPopup.open()
            }
            onActiveFocusChanged: {
                if (activeFocus) {
                    suggestList.model = root.filteredItems()
                    suggestList.currentIndex = 0
                    if (suggestList.count > 0)
                        suggestPopup.open()
                }
            }
            Keys.onDownPressed: {
                if (!suggestPopup.opened) {
                    suggestList.model = root.filteredItems()
                    if (suggestList.count > 0) suggestPopup.open()
                } else {
                    suggestList.incrementCurrentIndex()
                }
            }
            Keys.onUpPressed: {
                if (suggestPopup.opened) suggestList.decrementCurrentIndex()
            }
            Keys.onReturnPressed: {
                const list = suggestList.model || []
                if (suggestPopup.opened && suggestList.currentIndex >= 0 && suggestList.currentIndex < list.length) {
                    root.commitSelection(list[suggestList.currentIndex].ticker)
                } else {
                    root.commitSelection(input.text.trim().toUpperCase())
                }
            }
            Keys.onEscapePressed: suggestPopup.close()
        }

        ApexButton {
            visible: root.allowClear && (input.text.length > 0 || root.selectedValue.length > 0)
            compact: true
            implicitWidth: 20
            implicitHeight: 22
            text: "×"
            onClicked: {
                input.text = ""
                root.selectedValue = ""
                suggestPopup.close()
                root.picked("")
            }
        }
    }

    Popup {
        id: suggestPopup
        x: 0
        y: root.height
        width: Math.max(root.width, 220)
        implicitHeight: Math.min(220, suggestList.contentHeight + 2)
        padding: 1
        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutsideParent
        background: Rectangle {
            color: theme.surface
            border.width: 1
            border.color: theme.accent
        }

        contentItem: ListView {
            id: suggestList
            clip: true
            implicitHeight: contentHeight
            highlightFollowsCurrentItem: true
            ScrollIndicator.vertical: ScrollIndicator {}
            delegate: Rectangle {
                id: sDel
                required property int index
                required property var modelData
                width: suggestList.width
                height: 22
                color: ListView.isCurrentItem ? "#332a17" : (sMouse.containsMouse ? "#2e3238" : theme.surface)

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 6
                    anchors.rightMargin: 6
                    spacing: 6
                    Label {
                        Layout.preferredWidth: 38
                        text: sDel.modelData.ticker
                        font.pixelSize: 11
                        font.bold: true
                        color: theme.accent
                    }
                    Label {
                        Layout.fillWidth: true
                        text: sDel.modelData.name
                        font.pixelSize: 10
                        color: theme.foreground
                        elide: Text.ElideRight
                    }
                    Label {
                        visible: Number(sDel.modelData.area || 0) > 0
                        text: sDel.modelData.area + "A"
                        font.pixelSize: 9
                        color: theme.muted
                    }
                }
                MouseArea {
                    id: sMouse
                    anchors.fill: parent
                    hoverEnabled: true
                    onClicked: root.commitSelection(sDel.modelData.ticker)
                }
            }
        }
    }
}
