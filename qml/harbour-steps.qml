import QtQuick 2.6
import Sailfish.Silica 1.0
import Nemo.Configuration 1.0
import org.asteroid.sensorlogd 1.0
import "pages"
import "cover"

ApplicationWindow {
    id: app

    // The daily goal, shared with the cover and the top menu item through dconf.
    property alias goal: goalConf.value
    readonly property int goalMin: 5000
    readonly property int goalMax: 20000
    readonly property int goalStep: 1000

    // Today's steps, live from sensorfw through sensorlogd's loader; the
    // per-day history comes from the daemon's log files.
    property alias steps: stepsLoader

    ConfigurationValue {
        id: goalConf
        key: "/apps/harbour-steps/goal"
        defaultValue: 8000
    }

    StepsDataLoader {
        id: stepsLoader
    }

    // todayTotal notifies on step events and when the daemon writes a record or starts a new
    // day's file, so a plain binding follows midnight
    property int today: testValue.value > 0 ? testValue.value : stepsLoader.todayTotal
    // debug: a non-zero value is shown instead of the live count
    ConfigurationValue {
        id: testValue
        key: "/apps/harbour-steps/testValue"
        defaultValue: 0
    }

    initialPage: Component { MainPage { } }
    cover: Component { CoverPage { } }
    allowedOrientations: defaultAllowedOrientations
}
