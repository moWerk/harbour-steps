import QtQuick 2.6
import Sailfish.Silica 1.0
import "../components"

Page {
    id: page

    // The history below the ring: a week's days (the current week at start),
    // a month's weeks, or the year view with every recorded month, newest
    // first. The button left of "History" names the view; a long press on it
    // goes up to the month or the year, a tap on a row goes down again.
    property string period: "week"
    property string weekStart: stepLog.periodOf("week", isoDate(new Date())).start
    property string monthStart: stepLog.periodOf("month", isoDate(new Date())).start
    // the week and month that hold today, so a view of them moves on at midnight
    property string todayWeek: weekStart
    property string todayMonth: monthStart
    readonly property var week: stepLog.periodOf("week", weekStart)

    function isoDate(d) {
        return Qt.formatDate(d, "yyyy-MM-dd")
    }

    function parseDate(iso) {
        var p = iso.split("-")
        return new Date(Number(p[0]), Number(p[1]) - 1, Number(p[2]))
    }

    function monthName(iso) {
        return Qt.locale().standaloneMonthName(parseDate(iso).getMonth(), Locale.LongFormat)
    }

    function yearOf(iso) {
        return iso.substring(0, 4)
    }

    function viewTitle() {
        if (period === "year") return yearOf(monthStart)
        if (period === "month") return monthName(monthStart)
        return qsTr("Week %1").arg(week.week)
    }

    function dayLabel(d) {
        var today = new Date()
        var diff = Math.round((new Date(today.getFullYear(), today.getMonth(), today.getDate()) - new Date(d.getFullYear(), d.getMonth(), d.getDate())) / 86400000)
        if (diff === 0) return qsTr("Today")
        if (diff === 1) return qsTr("Yesterday")
        return Qt.formatDate(d, diff < 7 ? "dddd" : "ddd d MMM")
    }

    function rowLabel(entry) {
        if (period === "year") return monthName(entry.start)
        if (period === "month") {
            return qsTr("Week %1").arg(entry.week) + ", " + Qt.formatDate(parseDate(entry.start), "d MMM")
                    + " – " + Qt.formatDate(parseDate(entry.end), "d MMM")
        }
        return dayLabel(parseDate(entry.start))
    }

    // Rebuilt when the view or its set of rows changes; otherwise only the sums
    // are updated, so the list keeps its place while today's count moves.
    function reloadHistory() {
        var now = isoDate(new Date())
        var thisWeek = stepLog.periodOf("week", now).start
        var thisMonth = stepLog.periodOf("month", now).start
        if (thisWeek !== todayWeek) {
            if (weekStart === todayWeek) weekStart = thisWeek
            todayWeek = thisWeek
        }
        if (thisMonth !== todayMonth) {
            if (monthStart === todayMonth) monthStart = thisMonth
            todayMonth = thisMonth
        }
        var list
        if (period === "year") {
            list = stepLog.periods("month", "", "", app.today)
        } else if (period === "month") {
            list = stepLog.periods("week", monthStart, stepLog.periodOf("month", monthStart).end, app.today)
        } else {
            list = stepLog.periods("day", week.start, week.end, app.today)
        }
        var same = list.length === history.count
        for (var i = 0; same && i < list.length; i++) {
            same = history.get(i).start === list[i].start
        }
        if (same) {
            for (var j = 0; j < list.length; j++) {
                history.setProperty(j, "total", list[j].total)
            }
            return
        }
        history.clear()
        for (var k = 0; k < list.length; k++) {
            var e = list[k]
            // the first month of each previous year carries its year as a mark
            var mark = period === "year" && k > 0 && yearOf(e.start) !== yearOf(list[k - 1].start)
                    ? yearOf(e.start) : ""
            history.append({ start: e.start, end: e.end, days: e.days, total: e.total,
                             label: rowLabel(e), yearMark: mark })
        }
    }

    function show(newPeriod) {
        period = newPeriod
        history.clear()
        reloadHistory()
    }

    Component.onCompleted: reloadHistory()

    Connections {
        target: app.steps
        onDataChanged: page.reloadHistory()
    }
    Connections {
        target: app
        onTodayChanged: page.reloadHistory()
    }

    ListModel { id: history }

    Component {
        id: viewMenu
        ContextMenu {
            MenuItem {
                text: page.monthName(page.monthStart)
                visible: page.period === "week"
                onClicked: page.show("month")
            }
            MenuItem {
                text: page.yearOf(page.monthStart)
                onClicked: page.show("year")
            }
        }
    }

    SilicaListView {
        id: list
        anchors.fill: parent
        model: history

        // Settings is the main entry, nearest the content
        PullDownMenu {
            MenuItem {
                text: qsTr("Export")
                onClicked: pageStack.push(Qt.resolvedUrl("ExportPage.qml"))
            }
            MenuItem {
                text: qsTr("Settings")
                onClicked: pageStack.push(Qt.resolvedUrl("SettingsPage.qml"))
            }
        }

        header: Column {
            width: parent.width

            PageHeader { title: qsTr("Steps") }

            StepBadge {
                width: parent.width
                size: Math.min(page.width, page.height) * 0.55
                lineWidth: Theme.paddingLarge
                value: app.today
                goal: app.goal
                numberSize: Theme.fontSizeHuge * 1.3
                labelSize: Theme.fontSizeLarge
            }

            Item { width: 1; height: Theme.paddingLarge }

            // "History" on the right, the view's button in line on the left
            Item {
                width: parent.width
                height: viewButton.height

                SectionHeader {
                    id: historyHeader
                    text: qsTr("History")
                }

                ListItem {
                    id: viewButton
                    width: viewLabel.width + 2 * Theme.horizontalPageMargin
                    contentHeight: historyHeader.height
                    // only the long press does something
                    menu: page.period === "year" ? null : viewMenu

                    Label {
                        id: viewLabel
                        x: Theme.horizontalPageMargin
                        // on the baseline of "History"
                        y: historyHeader.y + historyHeader.baselineOffset - baselineOffset
                        text: page.viewTitle()
                        font.pixelSize: historyHeader.font.pixelSize
                        color: viewButton.highlighted ? Theme.highlightColor : Theme.primaryColor
                    }
                }
            }
        }

        // in the year view, the previous years are marked by their number
        section.property: "yearMark"
        section.delegate: Item {
            width: parent.width
            height: section !== "" ? yearHeader.height : 0
            visible: section !== ""
            SectionHeader {
                id: yearHeader
                text: section
            }
        }

        delegate: HistoryRow {
            label: model.label
            total: model.total
            target: app.goal * model.days
            // a day is the end of the drill-down
            enabled: page.period !== "week"
            onClicked: {
                if (page.period === "year") {
                    page.monthStart = model.start
                    page.show("month")
                } else {
                    page.weekStart = model.start
                    page.show("week")
                }
            }
        }

        VerticalScrollDecorator { }
    }
}
