pragma ComponentBehavior: Bound

import QtQuick
import RenderMark

/**
 * @brief Image renderer.
 *
 * Standalone Markdown image blocks use this native Image component. Relative
 * URLs are resolved via MarkRenderHost.resolveImageUrl() (cross-platform
 * QUrl/file handling), remote images load asynchronously, and unsafe schemes
 * are never handed to the image loader.
 */
Item {
    id: root

    required property markNodeRow node
    required property MarkRenderHost renderMark

    readonly property var astStyle: renderMark.style
    property real availableWidth: -1
    readonly property string resolvedSource: {
        if (!root.node.url)
            return ""
        if (!root.renderMark.isSafeImageUrl(root.node.url))
            return ""
        var resolved = ""
        if (root.renderMark.resolveImageUrl) {
            resolved = root.renderMark.resolveImageUrl(root.node.url)
            resolved = resolved ? String(resolved) : ""
        } else {
            resolved = root.node.url
        }
        if (!resolved)
            return ""
        if (root.renderMark.allowRemoteImages === false
                && /^https?:/i.test(resolved))
            return ""
        return resolved
    }

    readonly property real maxImageWidth: {
        var configured = root.astStyle.imageStyle.maxWidth
        if (configured > 0)
            return configured
        if (root.availableWidth > 0)
            return root.availableWidth
        return 600
    }
    readonly property real maxImageHeight: {
        var configured = root.astStyle.imageStyle.maxHeight
        return configured > 0 ? configured : -1
    }

    readonly property real pictureWidth: {
        if (image.status === Image.Ready && image.implicitWidth > 0)
            return Math.min(image.implicitWidth, maxImageWidth)
        return Math.min(400, maxImageWidth)
    }

    readonly property real pictureHeight: {
        if (image.status === Image.Ready && image.implicitWidth > 0) {
            let height = image.implicitHeight * pictureWidth / image.implicitWidth
            if (maxImageHeight > 0)
                height = Math.min(height, maxImageHeight)
            return height
        }
        return Math.min(200, maxImageHeight > 0 ? maxImageHeight : 200)
    }

    width: pictureWidth
    height: pictureHeight

    Image {
        id: image
        anchors.fill: parent
        fillMode: Image.PreserveAspectFit
        asynchronous: true
        cache: true
        sourceSize.width: root.maxImageWidth > 0 ? root.maxImageWidth : 600
        source: root.resolvedSource

        onStatusChanged: {
            if (status === Image.Error)
                console.log("Failed to load image:", root.node.url)
        }
    }

    MouseArea {
        anchors.fill: parent
        enabled: image.status === Image.Ready
        cursorShape: Qt.PointingHandCursor
        onClicked: {
            if (root.renderMark.activateImage)
                root.renderMark.activateImage(root.node.url, root.node)
        }
    }

    Rectangle {
        id: placeholderRect
        visible: image.status !== Image.Ready
        anchors.fill: parent
        color: root.astStyle.imageStyle.placeholderBg
        border.color: root.astStyle.imageStyle.placeholderBorderColor
        border.width: 1
        radius: root.astStyle.imageStyle.radius

        Column {
            anchors.centerIn: parent
            spacing: 8
            width: Math.max(0, parent.width - 32)

            Text {
                text: image.status === Image.Loading ? qsTr("加载中...")
                                                     : qsTr("图片加载失败")
                color: root.astStyle.imageStyle.placeholderTextColor
                font.pixelSize: root.astStyle.imageStyle.placeholderFontSize
                anchors.horizontalCenter: parent.horizontalCenter
            }

            Text {
                text: root.node.url
                color: root.astStyle.imageStyle.placeholderTextColor
                font.pixelSize: root.astStyle.imageStyle.placeholderFontSize * 0.75
                opacity: 0.6
                anchors.horizontalCenter: parent.horizontalCenter
                width: parent.width
                wrapMode: Text.Wrap
                horizontalAlignment: Text.AlignHCenter
            }
        }
    }
}
