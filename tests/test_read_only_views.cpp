#include "CyberTraceApp.h"

#include <iostream>
#include <sstream>
#include <type_traits>

template <typename T, typename = void>
struct HasUndoSnapshot : std::false_type
{
};

template <typename T>
struct HasUndoSnapshot<T, std::void_t<decltype(T::undoSnapshot)>> : std::true_type
{
};

static_assert(!HasUndoSnapshot<InvestigationActionSummary>::value);

int main()
{
    int passed = 0;
    int failed = 0;
    const auto check = [&](bool success, const char* description)
    {
        ++(success ? passed : failed);
        std::cout << (success ? "PASS - " : "FAIL - ") << description << '\n';
    };

    using Result = CyberTraceApp::Result;
    CyberTraceApp app;
    const CyberTraceApp& view = app;
    const auto countsMatch = [&](std::size_t devices, std::size_t incidents,
                                 std::size_t alerts, std::size_t connections)
    {
        const auto counts = view.getDashboardCounts();
        return counts.devices == devices && counts.incidents == incidents &&
               counts.pendingAlerts == alerts && counts.connections == connections;
    };

    check(view.getDevices().empty() && view.getIncidents().empty() &&
              view.getPendingAlerts().empty() && view.getHistory().empty() &&
              view.getIncidentIdsInorder().empty() && view.getIncidentIdsPreorder().empty() &&
              view.getIncidentIdsPostorder().empty() && view.getConnectedDeviceIds(101).empty() &&
              countsMatch(0, 0, 0, 0),
          "Return empty collections and zero counts from a new application");

    const Device router{101, "Router", "Gateway", "192.0.2.1", "Online"};
    const Device server{102, "Server", "Host", "192.0.2.2", "Offline"};
    const Device laptop{103, "Laptop", "Endpoint", "192.0.2.3", "Online"};
    const Device isolated{104, "Printer", "Peripheral", "192.0.2.4", "Online"};
    const Incident first{205, 101, "Login", "High", "Failed sign-ins", "Open"};
    const Incident second{202, 102, "Link", "Medium", "Disconnected", "Open"};
    const Incident third{209, 103, "Config", "Low", "Changed settings", "Open"};
    check(app.addDevice(router) == Result::Recorded && app.addDevice(server) == Result::Recorded &&
              app.addDevice(laptop) == Result::Recorded && app.addDevice(isolated) == Result::Recorded &&
              app.addConnection(101, 102) == Result::Recorded &&
              app.addConnection(101, 103) == Result::Recorded &&
              app.addIncident(first) == Result::Recorded && app.addIncident(second) == Result::Recorded &&
              app.addIncident(third) == Result::Recorded &&
              app.addAlert(Alert{302, 101, "First arrival", "High"}) == Result::Recorded &&
              app.addAlert(Alert{301, 102, "Second arrival", "Low"}) == Result::Recorded,
          "Set up devices, connections, incidents, and FIFO alerts through the application");

    auto devices = view.getDevices();
    check(devices.size() == 4 && devices[0].id == 101 && devices[1].id == 102 &&
              devices[2].id == 103 && devices[3].id == 104 && devices[0].name == router.name &&
              devices[0].type == router.type && devices[0].ipAddress == router.ipAddress &&
              devices[0].status == router.status,
          "Copy complete device records in insertion order");
    auto incidents = view.getIncidents();
    check(incidents.size() == 3 && incidents[0].id == 205 && incidents[1].id == 202 &&
              incidents[2].id == 209 && incidents[0].affectedDeviceId == first.affectedDeviceId &&
              incidents[0].type == first.type && incidents[0].severity == first.severity &&
              incidents[0].description == first.description && incidents[0].status == first.status,
          "Copy complete incident records in insertion order");
    auto alerts = view.getPendingAlerts();
    check(alerts.size() == 2 && alerts[0].id == 302 && alerts[1].id == 301 &&
              alerts[0].deviceId == 101 && alerts[0].description == "First arrival" &&
              alerts[0].severity == "High",
          "Copy complete pending alerts in FIFO order");
    auto history = view.getHistory();
    bool descending = history.size() == 11;
    for (std::size_t i = 0; i < history.size() && descending; ++i)
    {
        descending = history[i].actionId == static_cast<int>(history.size() - i);
    }
    check(descending && history.front().recordId == 301 && history.front().actionType == "added" &&
              history.front().entityType == "Alert" && history.front().description == "Alert 301 added",
          "Return newest-first history summaries with display fields");
    check(view.getConnectedDeviceIds(101) == std::vector<int>{103, 102} &&
              view.getConnectedDeviceIds(102) == std::vector<int>{101},
          "Return direct neighbors in graph order at both ends");
    check(view.getConnectedDeviceIds(999).empty() && !view.deviceExists(999) &&
              view.getConnectedDeviceIds(104).empty() && view.deviceExists(104),
          "Distinguish a missing device from an isolated device with deviceExists");
    check(view.getIncidentIdsInorder() == std::vector<int>{202, 205, 209} &&
              view.getIncidentIdsPreorder() == std::vector<int>{205, 202, 209} &&
              view.getIncidentIdsPostorder() == std::vector<int>{202, 209, 205},
          "Return the actual BST traversal orders");
    check(countsMatch(4, 3, 2, 2), "Count records and each undirected connection once");

    if (!devices.empty() && !incidents.empty() && !alerts.empty() && !history.empty())
    {
        devices.front().name = "Edited copy";
        incidents.front().description = "Edited copy";
        alerts.front().description = "Edited copy";
        history.front().description = "Edited copy";
    }
    auto neighbors = view.getConnectedDeviceIds(101);
    neighbors.clear();
    Device storedDevice;
    Incident storedIncident;
    Alert next;
    InvestigationAction latest;
    check(view.searchDevice(101, storedDevice) && storedDevice.name == router.name &&
              view.searchIncident(205, storedIncident) && storedIncident.description == first.description &&
              view.peekNextAlert(next) && next.id == 302 && next.description == "First arrival" &&
              view.peekLatestAction(latest) && latest.description == "Alert 301 added" &&
              view.areConnected(101, 102),
          "Editing returned copies cannot change records, alerts, history, or the graph");
    const auto preorder = view.getIncidentIdsPreorder();
    view.getDevices();
    view.getIncidents();
    view.getPendingAlerts();
    view.getHistory();
    view.getConnectedDeviceIds(101);
    check(countsMatch(4, 3, 2, 2) && view.countActions() == 11 &&
              view.peekLatestAction(latest) && latest.actionId == 11 &&
              view.peekNextAlert(next) && next.id == 302 &&
              view.getIncidentIdsPreorder() == preorder &&
              view.getConnectedDeviceIds(101) == std::vector<int>{103, 102},
          "Repeated snapshots leave the queue, stack, BST, graph, and counts unchanged");

    Device updated = router;
    updated.name = "Core router";
    Incident revised = first;
    revised.status = "Closed";
    const auto devicesBefore = view.getDevices();
    const auto incidentsBefore = view.getIncidents();
    check(app.updateDevice(updated) == Result::Recorded && app.updateIncident(revised) == Result::Recorded &&
              view.searchDevice(101, storedDevice) && view.searchIncident(205, storedIncident) &&
              view.getDevices().at(0).name == updated.name && view.getIncidents().at(0).status == revised.status &&
              devicesBefore.at(0).name == router.name && incidentsBefore.at(0).status == first.status,
          "Reflect updates in fresh snapshots while earlier copies retain their values");
    check(app.undoLastAction() == CyberTraceApp::UndoResult::Undone &&
              app.undoLastAction() == CyberTraceApp::UndoResult::Undone &&
              view.getDevices().at(0).name == router.name && view.getIncidents().at(0).status == first.status &&
              view.getIncidentIdsPreorder() == preorder && view.countActions() == 11,
          "Keep Undo snapshots and behavior intact while viewing history summaries");
    check(app.deleteIncident(205) == Result::Recorded && view.getIncidents().size() == 2 &&
              view.getIncidentIdsInorder() == std::vector<int>{202, 209} &&
              !view.searchIncident(205, storedIncident),
          "Remove a deleted incident from both structured views");
    check(app.deleteDevice(101) == Result::Recorded && view.getDevices().size() == 3 &&
              !view.deviceExists(101) && !view.searchDevice(101, storedDevice) &&
              view.getConnectedDeviceIds(102).empty() && view.getConnectedDeviceIds(103).empty() &&
              countsMatch(3, 2, 2, 0),
          "Remove a deleted device and its edges from views and dashboard counts");
    const auto remaining = view.getPendingAlerts();
    check(remaining.size() == 2 && remaining[0].id == 302 &&
              !view.deviceExists(remaining[0].deviceId) && view.deviceExists(remaining[1].deviceId),
          "Keep pending alerts visible and identify a missing affected device");
    check(app.processNextAlert(next) == Result::Recorded && next.id == 302 &&
              view.getPendingAlerts().size() == 1 && view.peekNextAlert(next) && next.id == 301 &&
              countsMatch(3, 2, 1, 0),
          "Still process the missing-device alert first and refresh queue counts");

    std::cout << '\n' << passed << " passed, " << failed << " failed.\n";
    return failed == 0 ? 0 : 1;
}
