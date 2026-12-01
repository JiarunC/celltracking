import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import CT

ApplicationWindow {
    minimumWidth: 256
    minimumHeight: 358
    maximumWidth: 256
    maximumHeight: 358
    visible: true
    title: qsTr("Main")

    id: main_window

    property bool working : false
    property string status_text : "Please choose a folder that directly contains your TIFF time series files (only).\n The program will segment and track all cells across frames and display them to you."


    BackendEntry {
        id: entry
    }

    Connections {
        target: entry
        function onStatusUpdate(fin, msg) {
            if (fin) {
                main_window.working = false;
            }
            main_window.status_text = msg;
        }
    }

    Rectangle {
        anchors.fill: parent
        color: "#282529"

        Label {
            id: status_label
            width: .8 * parent.width
            height: 120
            y: 30
            anchors.horizontalCenter: parent.horizontalCenter
            horizontalAlignment: Text.AlignHCenter
            elide: Text.ElideRight
            wrapMode: Text.WordWrap
            text: main_window.status_text
            color: "ivory"
        }

        Button {
            id: control
            text: "Choose Folder..."
            anchors.centerIn: parent
            enabled: !main_window.working
            hoverEnabled: false
            background: Rectangle {
                implicitWidth: 56
                implicitHeight: 26
                color: control.down ? "mediumturquoise" : "aquamarine"
                border.width: 2
                border.color: "springgreen"
                radius: 6
            }

            contentItem: Text {
                text: control.text
                font: control.font
                color: "black"
            }

            onClicked: folderDialog.open()
        }
    }

    FolderDialog {
        id: folderDialog
        onAccepted: {
            main_window.working = true
            main_window.status_text = "Working..."
            entry.start(folderDialog.selectedFolder)
        }
    }
}