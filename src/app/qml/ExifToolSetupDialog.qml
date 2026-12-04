import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Dialog {
    id: dialog

    property var settings: null
    property var runtime: null
    signal continueRequested()

    objectName: "exifToolSetupDialog"
    title: qsTr("Configure ExifTool")
    modal: true
    closePolicy: Popup.NoAutoClose

    contentItem: ColumnLayout {
        spacing: 12

        Label {
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            text: qsTr("ExifTool enables metadata for video, HEIC/HEIF, and other formats. "
                       + "Install it from the included libumm helper or provide its executable path.")
        }

        Label {
            objectName: "exifToolSetupStatus"
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            text: dialog.runtime && dialog.runtime.exifToolAvailable
                  ? qsTr("ExifTool %1 is ready.").arg(dialog.runtime.exifToolVersion)
                  : (dialog.runtime && dialog.runtime.exifToolReason
                     ? dialog.runtime.exifToolReason
                     : qsTr("ExifTool has not been detected."))
        }

        TextField {
            id: executablePath
            objectName: "exifToolExecutablePath"
            Layout.fillWidth: true
            placeholderText: qsTr("ExifTool executable path (empty uses PATH)")
            text: dialog.settings ? dialog.settings.exifToolPath : ""
            onEditingFinished: if (dialog.settings)
                                   dialog.settings.exifToolPath = text.trim()
        }

        Label {
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            text: qsTr("The helpers are in tools/get-exiftool. Windows users may also use "
                       + "the standalone ExifTool executable.")
        }

        RowLayout {
            Layout.fillWidth: true
            Item { Layout.fillWidth: true }

            Button {
                objectName: "continueWithoutExifToolButton"
                text: dialog.runtime && dialog.runtime.exifToolAvailable
                      ? qsTr("Continue with ExifTool")
                      : qsTr("Continue without ExifTool")
                onClicked: {
                    if (dialog.settings) {
                        dialog.settings.exifToolPath = executablePath.text.trim()
                        dialog.settings.exifToolSetupAcknowledged = true
                    }
                    dialog.close()
                    dialog.continueRequested()
                }
            }
        }
    }
}
