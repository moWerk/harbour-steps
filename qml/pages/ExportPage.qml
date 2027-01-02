import QtQuick 2.6
import Sailfish.Silica 1.0
import Sailfish.Share 1.0
import Nemo.Notifications 1.0

// One option per place that can import a step file. A tap or a long press
// opens the menu: Share hands the file to Sailfish OS's share page, Save
// writes it to Documents. Every export covers all logged days.
Page {
    id: page

    function save(format) {
        var path = stepLog.exportFile(format, "documents")
        if (path !== "") {
            notification.previewSummary = qsTr("Saved to Documents")
            notification.previewBody = path.substring(path.lastIndexOf("/") + 1)
        } else {
            notification.previewSummary = qsTr("Could not save to Documents")
            notification.previewBody = ""
        }
        notification.publish()
    }

    function share(format, title) {
        var path = stepLog.exportFile(format, "share")
        if (path === "") return
        shareAction.title = title
        shareAction.resources = [ path ]
        shareAction.trigger()
    }

    ShareAction {
        id: shareAction
        mimeType: "text/csv"
    }

    Notification {
        id: notification
        isTransient: true
        appName: qsTr("Steps")
    }

    ListModel {
        id: formats
        ListElement {
            format: "intervals-icu"
            title: "intervals.icu"
            description: QT_TR_NOOP("Upload on intervals.icu: Calendar > Options > Wellness > Upload CSV")
        }
        ListElement {
            format: "garmin-connect"
            title: "Garmin Connect"
            description: QT_TR_NOOP("Upload on connect.garmin.com (web): Import Data. Imported days do not count for badges, and days a Garmin device recorded stay as they were.")
        }
        ListElement {
            format: "daily"
            title: QT_TR_NOOP("CSV, daily totals")
            description: QT_TR_NOOP("For spreadsheets and backups")
        }
        ListElement {
            format: "10-minute-intervals"
            title: QT_TR_NOOP("CSV, 10-minute intervals")
            description: QT_TR_NOOP("Shows your day's rhythm: share it only where you want that")
        }
    }

    SilicaListView {
        anchors.fill: parent
        model: formats

        header: PageHeader { title: qsTr("Export") }

        delegate: ListItem {
            id: item
            contentHeight: texts.height + 2 * Theme.paddingMedium
            onClicked: openMenu()

            Column {
                id: texts
                anchors {
                    left: parent.left; right: parent.right
                    leftMargin: Theme.horizontalPageMargin; rightMargin: Theme.horizontalPageMargin
                    verticalCenter: parent.verticalCenter
                }
                Label {
                    width: parent.width
                    text: qsTr(model.title)
                    color: item.highlighted ? Theme.highlightColor : Theme.primaryColor
                }
                Label {
                    width: parent.width
                    text: qsTr(model.description)
                    wrapMode: Text.Wrap
                    font.pixelSize: Theme.fontSizeExtraSmall
                    color: item.highlighted ? Theme.secondaryHighlightColor : Theme.secondaryColor
                }
            }

            menu: ContextMenu {
                MenuItem {
                    text: qsTr("Share")
                    onClicked: page.share(model.format, qsTr(model.title))
                }
                MenuItem {
                    text: qsTr("Save")
                    onClicked: page.save(model.format)
                }
            }
        }

        VerticalScrollDecorator { }
    }
}
