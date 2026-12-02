import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import CT

ApplicationWindow {
    minimumWidth: 296
    minimumHeight: 458
    maximumWidth: 296
    maximumHeight: 458
    visible: true
    title: qsTr("Main")

    id: main_window

    property bool working : false
    property bool intook: false
    property bool segmented: false
    property double rel_value : .8
    property int morph_value : 5
    property url selected_folder : ""
    property string status_text : "Please choose a folder that directly contains your TIFF time series files (only).\n The program will segment and track all cells across frames and display them to you."


    BackendEntry {
        id: entry
    }

    Connections {
        target: entry
        function onStatusUpdate(activity, msg) {
            main_window.working = false;
            main_window.status_text = msg;

            if (activity === 1) {
                main_window.segmented = true;
            }
        }
    }

    Rectangle {
        anchors.fill: parent
        color: "#282529"

        Column {
            anchors.fill: parent
            anchors.centerIn: parent
            spacing: 12
            Label {
                id: status_label
                width: .8 * parent.width
                height: 120
                y: 30
                anchors.horizontalCenter: parent.horizontalCenter
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
                elide: Text.ElideRight
                wrapMode: Text.WordWrap
                text: main_window.status_text
                color: "ivory"
            }

            Button {
                id: control
                text: "Choose Folder..."
                enabled: !main_window.working
                anchors.horizontalCenter: parent.horizontalCenter
                hoverEnabled: false
                background: Rectangle {
                    implicitWidth: 56
                    implicitHeight: 26
                    color: !main_window.working
                        ? (control.down ? "mediumturquoise" : "aquamarine")
                        : "gray"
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

            Button {
                id: seg_button
                enabled: !main_window.working && main_window.intook
                text: "Start Segmentation"
                anchors.horizontalCenter: parent.horizontalCenter
                hoverEnabled: false
                background: Rectangle {
                    implicitWidth: 56
                    implicitHeight: 26
                    color: !main_window.working && main_window.intook
                        ? (seg_button.down ? "mediumturquoise" : "aquamarine")
                        : "gray"
                    border.width: 2
                    border.color: "springgreen"
                    radius: 6
                }

                contentItem: Text {
                    text: seg_button.text
                    font: seg_button.font
                    color: "black"
                }

                onClicked: {
                    main_window.working = true
                    main_window.status_text = "Performing Segmentation..."
                    entry.try_segment(main_window.selected_folder)
                }
            }

            Button {
                id: start_button
                enabled: !main_window.working && main_window.segmented
                text: "Start Tracking"
                anchors.horizontalCenter: parent.horizontalCenter
                hoverEnabled: false
                background: Rectangle {
                    implicitWidth: 56
                    implicitHeight: 26
                    color: !main_window.working && main_window.segmented
                        ? (start_button.down ? "mediumturquoise" : "aquamarine")
                        : "gray"
                    border.width: 2
                    border.color: "springgreen"
                    radius: 6
                }

                contentItem: Text {
                    text: start_button.text
                    font: start_button.font
                    color: "black"
                }

                onClicked: {
                    main_window.working = true
                    main_window.status_text = "Performing Tracking..."
                    entry.start_tracking()
                }
            }

            Label {
                width: .8 * parent.width
                height: 20
                anchors.horizontalCenter: parent.horizontalCenter
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
                elide: Text.ElideRight
                text: "Relative Threshold Value: " + main_window.rel_value
                color: "ivory"
            }

            Slider {
                id: rel_slider
                anchors.horizontalCenter: parent.horizontalCenter
                width: .8 * parent.width
                from: 1
                value: 80
                to: 150

                onMoved : {
                    main_window.rel_value = Math.round(value)/100.0;
                }
            }

            Label {
                width: .8 * parent.width
                height: 20
                anchors.horizontalCenter: parent.horizontalCenter
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
                elide: Text.ElideRight
                text: "Morphological Kernel Size: " + main_window.morph_value
                color: "ivory"
            }

            Slider {
                id: morph_slider
                anchors.horizontalCenter: parent.horizontalCenter
                width: .8 * parent.width
                from: 2
                value: 5
                to: 10

                onMoved : {
                    main_window.morph_value = value;
                }
            }
        }
    }

    FolderDialog {
        id: folderDialog
        onAccepted: {
            main_window.intook = true
            main_window.segmented = false
            main_window.selected_folder = folderDialog.selectedFolder;
            main_window.status_text = "Adjust the sliders for segmentation. You can start segmentation multiple times with different slider values before starting tracking."
        }
    }
}