import QtQuick
import QtQuick.Controls

Rectangle {
    id: detail

    property string mediaId
    property string absolutePath
    property string captureTime
    property int mediaKind
    property var session: null
    property var metadataDetails: ({})
    property bool metadataLoading: false
    property var resolvedConflictIds: []
    onMediaIdChanged: {
        metadataDetails = ({})
        metadataLoading = true
        resolvedConflictIds = []
    }
    property int thumbnailStatus
    property url thumbnailSource
    // Whether holding an arrow key jumps progressively further.
    property bool keyRepeatAcceleration: true
    signal closeRequested()
    // Asks the view that owns this preview to move by delta items in its own
    // order, so the preview always follows what the grid is showing.
    signal stepRequested(int delta)

    objectName: "detailView"
    color: "#ee1b1b1b"
    visible: false
    focus: visible

    // A held arrow key steps further per repeat, but more gently than in the
    // grid: each step here decodes another full-size image, so the ceiling is
    // low enough that the preview keeps up with the keyboard.
    readonly property int maximumKeyStep: 4
    property int keyRepeatCount: 0
    property int lastNavigationKey: 0

    function navigationStep(event) {
        if (event.key !== lastNavigationKey) {
            lastNavigationKey = event.key
            keyRepeatCount = 0
        }
        if (!event.isAutoRepeat) {
            keyRepeatCount = 0
            return 1
        }
        keyRepeatCount = keyRepeatCount + 1
        if (!keyRepeatAcceleration)
            return 1
        return Math.min(maximumKeyStep, 1 + Math.floor(keyRepeatCount / 4))
    }

    function endKeyRepeat() {
        keyRepeatCount = 0
        lastNavigationKey = 0
    }

    function accessFor(field) {
        const propertyId = metadataDetails.propertyIds
              ? metadataDetails.propertyIds[field] : ""
        return propertyId && metadataDetails.access
               ? metadataDetails.access[propertyId] : null
    }

    function canWrite(field) {
        const access = accessFor(field)
        return !!access && (access.embeddedWritable || access.sidecarWritable)
    }

    function accessReason(field) {
        const access = accessFor(field)
        if (!access)
            return metadataDetails.accessError || qsTr("Checking metadata capability…")
        if (access.embeddedWritable || access.sidecarWritable)
            return ""
        return access.embeddedReason || access.sidecarReason || qsTr("Read-only")
    }

    function canWriteForProperty(propertyId) {
        const access = metadataDetails.access ? metadataDetails.access[propertyId] : null
        return !!access && (access.embeddedWritable || access.sidecarWritable)
    }

    function unavailableReasons() {
        const fields = ["title", "description", "keywords", "rating",
                        "creator", "dateCreated", "location"]
        return fields.filter(field => !detail.canWrite(field))
                     .map(field => qsTr("%1: %2").arg(field, detail.accessReason(field)))
                     .join("; ")
    }

    function stageMetadata() {
        const edits = {}
        if (titleEditor.text !== (metadataDetails.title || ""))
            edits.title = titleEditor.text
        if (descriptionEditor.text !== (metadataDetails.description || ""))
            edits.description = descriptionEditor.text
        const keywords = keywordsEditor.text.split(",").map(
            value => value.trim()).filter(value => value.length > 0)
        if (JSON.stringify(keywords) !== JSON.stringify(metadataDetails.keywords || []))
            edits.keywords = keywords
        if (ratingEditor.value !== (metadataDetails.rating || 0))
            edits.rating = ratingEditor.value
        if (creatorEditor.text !== (metadataDetails.creator || ""))
            edits.creator = creatorEditor.text
        if (dateCreatedEditor.text !== (metadataDetails.dateCreated || ""))
            edits.dateCreated = dateCreatedEditor.text
        if (locationEditor.text !== (metadataDetails.location || ""))
            edits.location = locationEditor.text

        if (Object.keys(edits).length > 0 && detail.session
            && detail.session.stageMetadataEdit(detail.mediaId, edits)) {
            metadataDetails = Object.assign({}, metadataDetails, edits)
        }
    }

    onVisibleChanged: if (!visible) endKeyRepeat()

    Connections {
        target: detail.session
        enabled: detail.session !== null
        function onMetadataDetailsReady(mediaId, details) {
            if (mediaId !== detail.mediaId)
                return
            detail.metadataDetails = details
            detail.metadataLoading = false
        }
    }

    Keys.onEscapePressed: closeRequested()

    Keys.onPressed: function(event) {
        const step = detail.navigationStep(event)
        if (event.key === Qt.Key_Left) {
            detail.stepRequested(-step)
        } else if (event.key === Qt.Key_Right) {
            detail.stepRequested(step)
        } else {
            return
        }
        event.accepted = true
    }

    Keys.onReleased: function(event) {
        if (!event.isAutoRepeat)
            detail.endKeyRepeat()
    }

    // When the full-resolution original is an image format Qt cannot decode
    // (for example a WebP or AVIF build without the matching image plugin),
    // fall back to the thumbnail the renderer already produced so the detail
    // view still shows the picture instead of an empty pane. Latched (rather
    // than derived from preview.status) so switching the source to the
    // thumbnail cannot flip this back and cause a binding loop.
    property bool fullResFailed: false

    // Reset the fallback latch whenever the item being shown changes.
    onAbsolutePathChanged: fullResFailed = false

    Image {
        id: preview
        objectName: "detailPreview"

        readonly property bool fullResRequested:
            detail.mediaKind === 1 && detail.absolutePath !== "" && !detail.fullResFailed

        anchors {
            fill: parent
            margins: 48
            bottomMargin: editPanel.height + 72
        }
        asynchronous: true
        cache: false
        fillMode: Image.PreserveAspectFit
        source: fullResRequested
                ? "file:" + (detail.absolutePath.startsWith("/") ? "" : "/")
                  + detail.absolutePath
                : detail.thumbnailStatus === 2 ? detail.thumbnailSource : ""
        onStatusChanged: {
            if (status === Image.Error && fullResRequested) {
                detail.fullResFailed = true;
            }
        }
    }

    BusyIndicator {
        anchors.centerIn: preview
        running: preview.status === Image.Loading
        visible: running
    }

    Label {
        anchors.centerIn: preview
        color: "#aaaaaa"
        // Shown when neither the original nor the thumbnail could be displayed:
        // an unrenderable video, or an image whose full-resolution decode failed
        // and which has no usable thumbnail to fall back to.
        visible: preview.status !== Image.Ready && preview.status !== Image.Loading
                 && (detail.mediaKind === 2 || detail.fullResFailed)
        text: detail.thumbnailStatus === 3
              ? qsTr("Preview unavailable")
              : qsTr("Loading preview…")
    }

    Label {
        id: mediaDescription
        anchors {
            left: parent.left
            right: parent.right
            bottom: editPanel.top
            margins: 24
        }
        color: "#ffffff"
        elide: Text.ElideMiddle
        horizontalAlignment: Text.AlignHCenter
        text: detail.captureTime === ""
              ? detail.absolutePath
              : detail.absolutePath + "\n" + detail.captureTime
    }

    Label {
        anchors {
            right: parent.right
            bottom: editPanel.top
            margins: 16
        }
        color: "#ffffff"
        text: detail.session ? detail.session.saveStatus : ""
        visible: text !== ""
    }

    Row {
        id: editPanel
        anchors {
            left: parent.left
            right: parent.right
            bottom: parent.bottom
            margins: 16
        }
        Column {
            width: parent.width
            spacing: 6

            Row {
                width: parent.width
                spacing: 6
                TextField {
                    id: titleEditor
                    objectName: "canonicalTitleEditor"
                    width: parent.width * 0.34
                    placeholderText: qsTr("Title")
                    text: detail.metadataDetails.title || ""
                    enabled: detail.canWrite("title")
                }
                TextField {
                    id: descriptionEditor
                    objectName: "canonicalDescriptionEditor"
                    width: parent.width * 0.33
                    placeholderText: qsTr("Description")
                    text: detail.metadataDetails.description || ""
                    enabled: detail.canWrite("description")
                }
                TextField {
                    id: keywordsEditor
                    objectName: "canonicalKeywordsEditor"
                    width: parent.width * 0.31
                    placeholderText: qsTr("Keywords, comma separated")
                    text: (detail.metadataDetails.keywords || []).join(", ")
                    enabled: detail.canWrite("keywords")
                }
            }
            Row {
                width: parent.width
                spacing: 6
                TextField {
                    id: creatorEditor
                    objectName: "canonicalCreatorEditor"
                    width: parent.width * 0.25
                    placeholderText: qsTr("Creator")
                    text: detail.metadataDetails.creator || ""
                    enabled: detail.canWrite("creator")
                }
                SpinBox {
                    id: ratingEditor
                    objectName: "canonicalRatingEditor"
                    from: 0
                    to: 5
                    value: detail.metadataDetails.rating || 0
                    editable: true
                    enabled: detail.canWrite("rating")
                }
                TextField {
                    id: dateCreatedEditor
                    objectName: "canonicalDateCreatedEditor"
                    width: parent.width * 0.25
                    placeholderText: qsTr("Date created (ISO-8601)")
                    text: detail.metadataDetails.dateCreated || ""
                    enabled: detail.canWrite("dateCreated")
                }
                TextField {
                    id: locationEditor
                    objectName: "canonicalLocationEditor"
                    width: parent.width * 0.3
                    placeholderText: qsTr("Location: latitude, longitude")
                    text: detail.metadataDetails.location || ""
                    enabled: detail.canWrite("location")
                }
            }
            Row {
                spacing: 8
                Button {
                    objectName: "stageMetadataButton"
                    text: qsTr("Stage")
                    enabled: detail.session !== null && !detail.metadataLoading
                    onClicked: detail.stageMetadata()
                }
                Button {
                    text: qsTr("Rotate")
                    enabled: detail.session !== null && detail.mediaKind === 1
                    onClicked: detail.session.stageRotation(detail.mediaId, 90)
                }
                Button {
                    text: qsTr("Save")
                    enabled: detail.session !== null && detail.session.hasUnsavedEdits
                    onClicked: detail.session.saveEdits(qsTr("Save metadata and image edits"))
                }
                Button {
                    text: qsTr("Cancel")
                    enabled: detail.session !== null && detail.session.hasUnsavedEdits
                    onClicked: detail.session.cancelEdits()
                }
                ToolButton {
                    objectName: "allMetadataButton"
                    text: expandedMetadata.visible
                          ? qsTr("Hide all metadata") : qsTr("All metadata")
                    onClicked: expandedMetadata.visible = !expandedMetadata.visible
                }
                Label {
                    color: "#ffffff"
                    text: detail.session ? detail.session.saveStatus : ""
                    visible: text !== ""
                }
            }

            Label {
                color: "#cccccc"
                text: detail.metadataLoading ? qsTr("Loading metadata…")
                      : detail.metadataDetails.error || detail.metadataDetails.accessError || ""
                visible: text !== ""
                wrapMode: Text.Wrap
            }

            Label {
                objectName: "metadataAccessReasons"
                width: parent.width
                color: "#aaaaaa"
                text: detail.metadataLoading ? "" : detail.unavailableReasons()
                visible: text !== ""
                wrapMode: Text.Wrap
            }

            Column {
                id: expandedMetadata
                objectName: "allMetadataInspector"
                width: parent.width
                visible: false
                spacing: 4
                Repeater {
                    model: detail.metadataDetails.conflicts || []
                    delegate: Column {
                        id: conflictDelegate
                        required property var modelData
                        width: expandedMetadata.width
                        visible: !detail.resolvedConflictIds.includes(modelData.propertyId)
                        Label {
                            color: "#ffcc66"
                            text: qsTr("Conflict: %1").arg(modelData.propertyId)
                        }
                        Row {
                            spacing: 6
                            Repeater {
                                model: modelData.sources
                                delegate: Button {
                                    objectName: "chooseConflictValueButton"
                                    required property var modelData
                                    required property int index
                                    text: qsTr("Choose %1: %2")
                                          .arg(modelData.origin, modelData.value)
                                    enabled: detail.session !== null
                                             && detail.canWriteForProperty(
                                                 conflictDelegate.modelData.propertyId)
                                    onClicked: {
                                        const propertyId =
                                            conflictDelegate.modelData.propertyId
                                        if (detail.session.stageConflictValue(
                                                detail.mediaId, propertyId, index)) {
                                            detail.resolvedConflictIds =
                                                detail.resolvedConflictIds.concat([propertyId])
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
                Repeater {
                    model: detail.metadataDetails.families || []
                    delegate: Column {
                        required property var modelData
                        width: expandedMetadata.width
                        Label {
                            color: "#ffffff"
                            font.bold: true
                            text: modelData.family
                        }
                        Repeater {
                            model: modelData.entries
                            delegate: Row {
                                required property var modelData
                                width: expandedMetadata.width
                                Label {
                                    width: 180
                                    color: "#dddddd"
                                    text: modelData.key
                                    elide: Text.ElideRight
                                }
                                TextField {
                                    objectName: "unmappedEntryValue"
                                    width: Math.max(100, parent.width - 190)
                                    readOnly: true
                                    selectByMouse: true
                                    text: modelData.value
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    ToolButton {
        objectName: "closeDetailButton"
        anchors {
            top: parent.top
            right: parent.right
            margins: 12
        }
        text: qsTr("Close")
        onClicked: detail.closeRequested()
    }
}
