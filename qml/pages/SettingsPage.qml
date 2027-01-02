import QtQuick 2.6
import Sailfish.Silica 1.0

// The daily goal, the app's only setting; kept in dconf and read by the ring,
// the cover and the top menu item.
Page {
    id: page

    SilicaFlickable {
        anchors.fill: parent
        contentHeight: column.height

        Column {
            id: column
            width: parent.width

            PageHeader { title: qsTr("Settings") }

            Slider {
                id: goalSlider
                width: parent.width
                minimumValue: app.goalMin
                maximumValue: app.goalMax
                stepSize: app.goalStep
                value: app.goal
                label: qsTr("Daily goal")
                valueText: Number(sliderValue).toLocaleString(Qt.locale(), "f", 0) + " " + qsTr("steps")
                          + " (" + Math.round(100 * app.today / sliderValue) + " %)"
                onReleased: app.goal = sliderValue
            }
        }

        VerticalScrollDecorator { }
    }
}
