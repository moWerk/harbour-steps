import QtQuick 2.6
import Sailfish.Silica 1.0

// A row of the history page: the start page's history row with a label, a
// sum and the bar behind them, relative to `target` (the goal times the
// period's days).
ListItem {
    id: row

    property string label
    property int total
    property int target: 1

    contentHeight: Theme.itemSizeSmall
    readonly property real share: target > 0 ? Math.min(total / target, 1) : 0
    readonly property bool reached: total >= target

    // goal bar behind the text
    Rectangle {
        anchors { left: parent.left; leftMargin: Theme.horizontalPageMargin; verticalCenter: parent.verticalCenter }
        width: (parent.width - 2 * Theme.horizontalPageMargin) * row.share
        height: parent.height - 2 * Theme.paddingMedium
        radius: Theme.paddingSmall
        color: Theme.rgba(row.reached ? Theme.highlightColor : Theme.primaryColor, row.reached ? Theme.opacityLow : Theme.opacityFaint)
    }
    Label {
        anchors {
            left: parent.left; leftMargin: Theme.horizontalPageMargin + Theme.paddingMedium
            right: sum.left; rightMargin: Theme.paddingMedium
            verticalCenter: parent.verticalCenter
        }
        text: row.label
        truncationMode: TruncationMode.Fade
        color: row.highlighted ? Theme.highlightColor : Theme.primaryColor
    }
    Label {
        id: sum
        anchors { right: parent.right; rightMargin: Theme.horizontalPageMargin + Theme.paddingMedium; verticalCenter: parent.verticalCenter }
        text: Number(row.total).toLocaleString(Qt.locale(), "f", 0)
        color: row.reached ? Theme.highlightColor : Theme.secondaryColor
        font.pixelSize: Theme.fontSizeMedium
    }
}
