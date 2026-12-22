import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Popup {
    id: pop

    parent: Overlay.overlay
    anchors.centerIn: parent
    width: Math.min(440, (parent ? parent.width : 480) - 24)
    modal: true
    focus: true
    padding: 0
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

    property string ticker: ""
    property string sourceTag: "MANUAL"
    property int priority: 2
    property int suggestedQty: 10
    property var info: ({})
    property int inShopping: 0

    function fmtInt(v) { return Math.round(Number(v || 0)).toLocaleString() }
    function fmtDec(v, d) { return Number(v || 0).toFixed(d === undefined ? 1 : d) }

    function openFor(t, suggested, src, prio) {
        const clean = (t || "").trim().toUpperCase()
        if (clean.length === 0)
            return
        ticker = clean
        sourceTag = (src || "MANUAL").trim().toUpperCase()
        priority = prio === undefined ? 2 : Number(prio)
        suggestedQty = Math.max(0, Math.round(Number(suggested || 0)))
        info = backend.materialQuickInfo(clean)
        inShopping = Math.max(0, Math.round(Number(info.inShopping || 0)))
        qtyStepper.minValue = inShopping > 0 ? -inShopping : 0
        qtyStepper.setDisplayValue(suggestedQty > 0 ? suggestedQty : 10)
        open()
        qtyStepper.focusInput()
    }

    function confirm() {
        const delta = qtyStepper.value
        if (delta === 0)
            return
        backend.adjustShoppingTicker(ticker, delta, sourceTag, priority)
        close()
    }

    Overlay.modal: Rectangle {
        color: "#88000000"
    }

    background: Rectangle {
        color: "#1b1d20"
        border.width: 1
        border.color: theme.accent
        radius: 0
    }

    contentItem: ColumnLayout {
        spacing: 0

        // APEX Header Bar
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 28
            color: theme.header

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 10
                anchors.rightMargin: 6
                spacing: 8

                Label {
                    text: "SHOP"
                    font.pixelSize: 10; font.bold: true; color: theme.accent
                }
                Label {
                    Layout.fillWidth: true
                    text: qsTr("ADD / ADJUST 06. TRIP SHOPPING LIST")
                    font.pixelSize: 10; font.bold: true; color: "#eef2f6"
                    elide: Text.ElideRight
                }
                ApexButton {
                    compact: true; implicitWidth: 20
                    text: "×"
                    onClicked: pop.close()
                }
            }
        }

        // Body
        ColumnLayout {
            Layout.fillWidth: true
            Layout.margins: 12
            spacing: 10

            // Material summary strip
            RowLayout {
                Layout.fillWidth: true
                spacing: 10

                TickerChip {
                    ticker: pop.ticker
                    category: pop.info.category || ""
                    tileSize: 40
                    clickable: false
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 2

                    Label {
                        Layout.fillWidth: true
                        text: pop.ticker + " — " + (pop.info.name || pop.ticker)
                        font.pixelSize: 12; font.bold: true; color: "#f0f3f6"
                        elide: Text.ElideRight
                    }
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 10
                        Label {
                            text: Number(pop.info.ask || 0) > 0
                                  ? qsTr("%1 Ask: %2 %3")
                                    .arg(pop.info.exchange || "AI1")
                                    .arg(pop.fmtDec(pop.info.ask, 1))
                                    .arg(pop.info.currency || "AIC")
                                  : qsTr("No CX Ask")
                            font.pixelSize: 10; color: theme.accent
                        }
                        Label {
                            text: pop.inShopping > 0
                                  ? qsTr("In 06. TRIP: %1").arg(pop.fmtInt(pop.inShopping))
                                  : qsTr("Not in 06. TRIP yet")
                            font.pixelSize: 10
                            font.bold: pop.inShopping > 0
                            color: pop.inShopping > 0 ? theme.cyan : theme.muted
                        }
                    }
                }
            }

            Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: theme.divider }

            // Quantity Stepper + Custom Amount
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 6

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 6
                    Label {
                        Layout.fillWidth: true
                        text: qsTr("Custom amount or quick adjust:")
                        font.pixelSize: 10; color: theme.muted
                    }
                    ApexButton {
                        visible: pop.suggestedQty > 0 && qtyStepper.value !== pop.suggestedQty
                        compact: true
                        text: qsTr("Suggested (%1)").arg(pop.fmtInt(pop.suggestedQty))
                        onClicked: qtyStepper.setDisplayValue(pop.suggestedQty)
                    }
                    ApexButton {
                        visible: qtyStepper.value !== 0
                        compact: true
                        text: qsTr("0")
                        onClicked: qtyStepper.setDisplayValue(0)
                    }
                }

                QtyStepper {
                    id: qtyStepper
                    Layout.alignment: Qt.AlignHCenter
                    inputWidth: 74
                    onAccepted: pop.confirm()
                }
            }

            // Live Cost & Hold Preview
            Rectangle {
                Layout.fillWidth: true
                implicitHeight: previewLbl.implicitHeight + 12
                color: "#15171b"
                border.width: 1; border.color: theme.border

                Label {
                    id: previewLbl
                    anchors.left: parent.left; anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter
                    anchors.leftMargin: 8; anchors.rightMargin: 8
                    font.pixelSize: 10
                    wrapMode: Text.Wrap
                    color: qtyStepper.value > 0 ? "#d9e1e8"
                         : (qtyStepper.value < 0 ? theme.red : theme.muted)
                    text: {
                        const d = qtyStepper.value
                        if (d === 0)
                            return qsTr("Enter a custom amount or click +1 / +10 / +100 or -1 / -10 / -100.")
                        const ask = Number(pop.info.ask || 0)
                        const w = Number(pop.info.weight || 0)
                        const v = Number(pop.info.volume || 0)
                        const nextTotal = Math.max(0, pop.inShopping + d)
                        if (d > 0) {
                            const cost = d * ask
                            return qsTr("Adds +%1 → Total in 06. TRIP: %2  ·  ~%3 %4  ·  %5 t / %6 m³")
                                   .arg(pop.fmtInt(d))
                                   .arg(pop.fmtInt(nextTotal))
                                   .arg(pop.fmtInt(cost))
                                   .arg(pop.info.currency || "AIC")
                                   .arg(pop.fmtDec(d * w, 1))
                                   .arg(pop.fmtDec(d * v, 1))
                        }
                        if (nextTotal === 0)
                            return qsTr("Removes %1 completely from 06. TRIP shopping list.").arg(pop.ticker)
                        return qsTr("Removes %1 → Remaining in 06. TRIP: %2")
                               .arg(pop.fmtInt(-d))
                               .arg(pop.fmtInt(nextTotal))
                    }
                }
            }

            // Footer Confirm / Cancel
            RowLayout {
                Layout.fillWidth: true
                spacing: 8
                Item { Layout.fillWidth: true }
                ApexButton {
                    text: qsTr("CANCEL")
                    onClicked: pop.close()
                }
                ApexButton {
                    objectName: "shopPopupConfirmBtn"
                    primary: qtyStepper.value > 0
                    danger: qtyStepper.value < 0
                    enabled: qtyStepper.value !== 0
                    text: qtyStepper.value > 0
                          ? qsTr("+ ADD %1 %2").arg(pop.fmtInt(qtyStepper.value)).arg(pop.ticker)
                          : (qtyStepper.value < 0
                             ? qsTr("− REMOVE %1 %2").arg(pop.fmtInt(-qtyStepper.value)).arg(pop.ticker)
                             : qsTr("CONFIRM"))
                    onClicked: pop.confirm()
                }
            }
        }
    }
}
