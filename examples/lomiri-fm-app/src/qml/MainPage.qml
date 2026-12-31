import QtMultimedia 5.8
import QtQuick 2.12
import QtQuick.Controls 2.12
import QtQuick.Layouts 1.3

Page {
    id: root

    property var radioControl: null

    title: qsTr("FM radio")
    property string tunerError: ""

    Connections {
        target: root.radioControl
        function onError(error) {
            root.tunerError = error === Radio.OpenError
                ? qsTr("Connect a wired headset and try again")
                : qsTr("FM radio could not complete the request")
        }
    }

    ColumnLayout {
        id: layout
        anchors.fill: parent
        anchors.margins: 18
        spacing: 12

        Item {
            Layout.fillWidth: true
            implicitWidth: frequencyLabel.implicitWidth
            implicitHeight: frequencyLabel.implicitHeight

            Label {
                id: frequencyLabel
                anchors.fill: parent
                text: qsTr("%1 MHz").arg(
                    ((root.radioControl.frequency || 89300000) / 1000000).toLocaleString(Qt.locale(), 'f', 1))
                textFormat: Text.RichText
                font.pointSize: 26
                horizontalAlignment: Text.AlignHCenter
                visible: !frequencyInput.visible
            }

            MouseArea {
                anchors.fill: parent
                onClicked: {
                    frequencyInput.visible = true; frequencyInput.forceActiveFocus()
                }
            }

            TextInput {
                id: frequencyInput
                anchors.fill: parent
                inputMethodHints: Qt.ImhFormattedNumbersOnly
                visible: false
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
                font.pointSize: 26
                onAccepted: focus = false
                onActiveFocusChanged: {
                    if (activeFocus) {
                        text = ((root.radioControl.frequency || 89300000) / 1000000).toFixed(1)
                        selectAll()
                    } else {
                        var mhz = Number(text.replace(",", "."))
                        if (mhz >= 87.5 && mhz <= 108.0)
                            root.radioControl.frequency = Math.round(mhz * 10) * 100000
                        visible = false
                    }
                }
            }
        }

        Label {
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
            text: fmRds.stationName
            font.pointSize: 18
            visible: text.length > 0
        }

        Label {
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
            text: fmRds.radioText
            visible: text.length > 0
        }

        Label {
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
            text: root.tunerError || (root.radioControl.antennaConnected ? "" : qsTr("Connect a wired headset"))
            visible: text.length > 0
        }

        Item { Layout.fillHeight: true }

        ToolBar {
            Layout.alignment: Qt.AlignHCenter | Qt.AlignBottom
            padding: 2

            RowLayout {
                anchors.fill: parent

                ToolButton {
                    icon.source: "qrc:/icons/previous"
                    icon.color: "transparent"
                    enabled: root.radioControl.state == Radio.ActiveState && !root.radioControl.searching
                    Accessible.name: qsTr("Previous station")
                    onClicked: root.radioControl.scanDown()
                }
                ToolButton {
                    visible: root.radioControl.state == Radio.StoppedState
                    icon.source: "qrc:/icons/play"
                    icon.color: "transparent"
                    Accessible.name: qsTr("Play")
                    onClicked: {
                        root.tunerError = ""
                        root.radioControl.start()
                    }
                }
                ToolButton {
                    visible: root.radioControl.state == Radio.ActiveState
                    icon.source: "qrc:/icons/stop"
                    icon.color: "transparent"
                    Accessible.name: qsTr("Stop")
                    onClicked: root.radioControl.stop()
                }
                ToolButton {
                    icon.source: "qrc:/icons/next"
                    icon.color: "transparent"
                    enabled: root.radioControl.state == Radio.ActiveState && !root.radioControl.searching
                    Accessible.name: qsTr("Next station")
                    onClicked: root.radioControl.scanUp()
                }

                VolumeControl {
                    value: root.radioControl.volume / 100.0
                    onVolumeRequested: root.radioControl.volume = volume * 100
                }
            }
        }
    }
}
