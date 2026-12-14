#include "CyberTraceApp.h"

#include <iostream>
#include <sstream>
#include <type_traits>

static_assert(!std::is_copy_constructible_v<CyberTraceApp>);
static_assert(!std::is_move_constructible_v<CyberTraceApp>);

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
    using Undo = CyberTraceApp::UndoResult;
    CyberTraceApp app;
    const Device router{101, "Router", "Gateway", "192.0.2.1", "Online"};
    const Device server{102, "Server", "Host", "192.0.2.2", "Online"};
    const Device updatedRouter{101, "Core router", "Switch", "192.0.2.10", "Offline"};
    const Incident incident{201, 101, "Login", "High", "Failed sign-ins", "Open"};
    const Incident updatedIncident{201, 102, "Review", "Low", "Reviewed sign-ins", "Closed"};
    const Alert first{302, 101, "Sign-in failures", "High"};
    const Alert second{301, 102, "Link interrupted", "Low"};
    const Alert remaining{303, 101, "Configuration changed", "Medium"};
    Device device;
    Incident record;
    Alert alert;
    InvestigationAction action;

    check(app.countDevices() == 0 && app.countIncidents() == 0 &&
              app.countPendingAlerts() == 0 && app.countActions() == 0 &&
              !app.peekLatestAction(action) && app.undoLastAction() == Undo::EmptyHistory,
          "Start with empty application state");
    check(app.addDevice(router) == Result::Recorded && app.addDevice(server) == Result::Recorded &&
              app.searchDevice(101, device) && device.name == router.name && app.countDevices() == 2,
          "Add and retrieve multiple devices");
    std::ostringstream deviceOutput;
    app.displayDevices(deviceOutput);
    check(deviceOutput.str().find("ID: 101, Name: Router") == 0 &&
              deviceOutput.str().find("ID: 102, Name: Server") != std::string::npos &&
              app.countActions() == 2,
          "Display device records without recording a mutation");
    check(app.addConnection(101, 102) == Result::Recorded &&
              app.areConnected(101, 102) && app.areConnected(102, 101),
          "Create and query a bidirectional connection");
    std::ostringstream neighbors;
    check(app.displayConnectedDevices(101, neighbors) && neighbors.str() == "101: 102\n",
          "Display direct neighbors through the application");
    check(app.addIncident(incident) == Result::Recorded && app.searchIncident(201, record) &&
              record.affectedDeviceId == 101 && app.searchIncidentId(201) && app.countIncidents() == 1,
          "Create and index an incident for an existing device");
    Incident missing = incident;
    missing.id = 202;
    missing.affectedDeviceId = 999;
    check(app.addIncident(missing) == Result::Rejected && !app.searchIncident(202, record) &&
              !app.searchIncidentId(202) && app.countActions() == 4,
          "Reject an incident for a missing device without changing the index or history");
    std::ostringstream incidentOutput;
    std::ostringstream inorder;
    std::ostringstream preorder;
    std::ostringstream postorder;
    app.displayIncidents(incidentOutput);
    app.displayInorder(inorder);
    app.displayPreorder(preorder);
    app.displayPostorder(postorder);
    check(incidentOutput.str().find("ID: 201, Device ID: 101") == 0 &&
              inorder.str() == "201\n" && preorder.str() == "201\n" && postorder.str() == "201\n" &&
              app.countActions() == 4,
          "Expose incident records and all BST traversals without logging");

    check(app.addAlert(first) == Result::Recorded && app.addAlert(second) == Result::Recorded &&
              app.peekNextAlert(alert) && alert.id == first.id && app.countPendingAlerts() == 2,
          "Add alerts and peek without removing the first arrival");
    std::ostringstream pending;
    app.viewPendingAlerts(pending);
    const std::string pendingText = pending.str();
    check(pendingText.find("ID: 302, Device ID: 101") == 0 &&
              pendingText.find("ID: 301, Device ID: 102") != std::string::npos &&
              app.countActions() == 6,
          "Display alerts in arrival order without logging");
    check(app.processNextAlert(alert) == Result::Recorded && alert.id == first.id &&
              alert.description == first.description && app.countPendingAlerts() == 1 &&
              app.processNextAlert(alert) == Result::Recorded && alert.id == second.id &&
              app.countPendingAlerts() == 0,
          "Process both alerts in FIFO order");

    check(app.updateDevice(updatedRouter) == Result::Recorded && app.searchDevice(101, device) &&
              device.name == updatedRouter.name && app.areConnected(101, 102),
          "Update device information without altering its connection");
    check(app.updateIncident(updatedIncident) == Result::Recorded && app.searchIncident(201, record) &&
              record.affectedDeviceId == 102 && record.status == "Closed" && app.searchIncidentId(201),
          "Update an incident and keep its BST ID");
    std::ostringstream history;
    app.viewHistory(history);
    const std::string historyText = history.str();
    check(historyText.find("Action ID: 10,") == 0 &&
              historyText.find("Action ID: 9,") < historyText.find("Action ID: 8,") &&
              app.peekLatestAction(action) && action.recordId == incident.id &&
              action.actionId == 10 && app.countActions() == 10,
          "View and peek at newest-first history without changing the stack");
    check(app.undoLastAction() == Undo::Undone && app.searchIncident(201, record) &&
              record.id == incident.id && record.affectedDeviceId == incident.affectedDeviceId &&
              record.type == incident.type && record.severity == incident.severity &&
              record.description == incident.description && record.status == incident.status &&
              app.searchIncidentId(201) && app.countIncidents() == 1 && app.countActions() == 9,
          "Undo the latest incident update and restore every field and the indexed ID");
    check(app.undoLastAction() == Undo::Undone && app.searchDevice(101, device) &&
              device.id == router.id && device.name == router.name && device.type == router.type &&
              device.ipAddress == router.ipAddress && device.status == router.status &&
              app.areConnected(101, 102) && app.countActions() == 8,
          "Undo the older device update and restore all fields while retaining its connection");

    check(app.deleteDevice(101) == Result::Rejected && app.searchDevice(101, device) &&
              app.areConnected(101, 102) && app.countActions() == 8,
          "Block deletion of a referenced device, preserving its edge and history");
    check(app.addAlert(remaining) == Result::Recorded &&
              app.deleteIncident(201) == Result::Recorded &&
              !app.searchIncident(201, record) && !app.searchIncidentId(201) &&
              app.countIncidents() == 0 && app.deleteDevice(101) == Result::Recorded &&
              !app.searchDevice(101, device) && app.countDevices() == 1,
          "Delete the incident from both structures, then safely delete its device");
    std::ostringstream survivingNeighbors;
    check(!app.areConnected(102, 101) && !app.areConnected(101, 102) &&
              app.displayConnectedDevices(102, survivingNeighbors) &&
              survivingNeighbors.str() == "102:\n",
          "Remove all network references to the deleted device");
    check(app.peekNextAlert(alert) && alert.deviceId == 101 &&
              !app.searchDevice(alert.deviceId, device) &&
              app.processNextAlert(alert) == Result::Recorded && alert.id == remaining.id &&
              alert.deviceId == 101 && app.countPendingAlerts() == 0,
          "Identify a missing alert device and process the queued alert anyway");

    const Incident followUp{201, 102, "Review", "Low", "Follow-up", "Open"};
    check(app.addIncident(followUp) == Result::Recorded, "Reuse a deleted incident ID");
    const std::size_t beforeRejections = app.countActions();
    check(app.addDevice(server) == Result::Rejected && app.addDevice(Device{}) == Result::Rejected &&
              app.addIncident(followUp) == Result::Rejected && app.addIncident(Incident{}) == Result::Rejected &&
              app.addAlert(Alert{0, 102, "Invalid ID", "Low"}) == Result::Rejected,
          "Reject duplicate and invalid record IDs");
    check(app.addAlert(remaining) == Result::Rejected && app.addConnection(101, 102) == Result::Rejected &&
              app.removeConnection(101, 102) == Result::Rejected && app.processNextAlert(alert) == Result::Rejected &&
              app.countActions() == beforeRejections,
          "Reject invalid operations without creating false history entries");
    check(app.updateDevice(Device{102, "Updated server", "Host", "192.0.2.2", "Offline"}) ==
                  Result::Recorded &&
              app.addAlert(second) == Result::Recorded &&
              app.undoLastAction() == Undo::UnsupportedAction &&
              app.countActions() == beforeRejections + 2 &&
              app.peekLatestAction(action) && action.recordId == second.id &&
              app.searchDevice(102, device) && device.name == "Updated server",
          "Refuse unsupported Undo without skipping the latest alert entry");
    check(app.addDevice(router) == Result::Recorded && app.addConnection(101, 102) == Result::Recorded &&
              app.removeConnection(102, 101) == Result::Recorded &&
              !app.areConnected(101, 102) && !app.areConnected(102, 101),
          "Reuse the device ID and remove the connection from both endpoints");
    check(app.countDevices() == 2 && app.countIncidents() == 1 &&
              app.searchIncidentId(201) && app.countPendingAlerts() == 1 &&
              app.countActions() == beforeRejections + 5,
          "Keep application state consistent after mixed operations");

    std::cout << '\n' << passed << " passed, " << failed << " failed.\n";
    return failed == 0 ? 0 : 1;
}
