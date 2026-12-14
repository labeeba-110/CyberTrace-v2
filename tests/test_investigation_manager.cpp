#include "InvestigationManager.h"

#include "AlertManager.h"
#include "DeviceManager.h"
#include "IncidentManager.h"

#include <iostream>
#include <sstream>

int main()
{
    int passed = 0;
    int failed = 0;
    const auto check = [&](bool success, const char* description)
    {
        ++(success ? passed : failed);
        std::cout << (success ? "PASS - " : "FAIL - ") << description << '\n';
    };

    DeviceManager devices;
    IncidentManager incidents(devices);
    AlertManager alerts(devices);
    InvestigationManager manager(devices, incidents, alerts);
    using Result = InvestigationManager::Result;
    InvestigationAction latest;
    const auto matchesLatest = [&](int actionId, const char* type, const char* entity,
                                   int recordId, const char* description)
    {
        return manager.peekLatestAction(latest) && latest.actionId == actionId &&
               latest.actionType == type && latest.entityType == entity &&
               latest.recordId == recordId && latest.description == description;
    };
    const Device router{101, "Router", "Gateway", "192.0.2.1", "Online"};
    const Device server{102, "Server", "Host", "192.0.2.2", "Offline"};
    const Device updatedRouter{101, "Core Router", "Gateway", "192.0.2.1", "Offline"};
    const Incident incident{201, 101, "Login", "High", "Failed sign-ins", "Open"};
    const Incident updatedIncident{201, 101, "Login", "High", "Reviewed sign-ins", "Closed"};
    const Alert first{301, 101, "Sign-in failures", "High"};
    const Alert second{300, 102, "Link interrupted", "Low"};

    std::ostringstream empty;
    manager.viewHistory(empty);
    check(manager.isHistoryEmpty() && manager.countActions() == 0 &&
              !manager.peekLatestAction(latest) && empty.str() == "No investigation actions.\n",
          "Start with empty history");
    check(manager.addDevice(router) == Result::Recorded &&
              matchesLatest(1, "added", "Device", 101, "Device 101 added"),
          "Record a successful device addition");
    check(manager.addDevice(router) == Result::Rejected &&
              manager.addDevice(Device{}) == Result::Rejected && manager.countActions() == 1,
          "Leave history intact after invalid or duplicate device additions");
    check(manager.addDevice(server) == Result::Recorded &&
              matchesLatest(2, "added", "Device", 102, "Device 102 added"),
          "Give a second device addition a different action ID");
    check(manager.updateDevice(updatedRouter) == Result::Recorded &&
              matchesLatest(3, "updated", "Device", 101, "Device 101 updated"),
          "Record an update to a previously recorded device");
    check(manager.updateDevice(Device{}) == Result::Rejected &&
              manager.deleteDevice(999) == Result::Rejected &&
              manager.updateIncident(incident) == Result::Rejected &&
              manager.deleteIncident(999) == Result::Rejected && manager.countActions() == 3,
          "Leave history intact after unsuccessful updates and deletions");
    check(manager.addConnection(101, 102) == Result::Recorded &&
              matchesLatest(4, "added", "Connection", 101, "Connection between devices 101 and 102 added"),
          "Record both endpoints of an added connection");
    check(manager.addIncident(incident) == Result::Recorded &&
              matchesLatest(5, "created", "Incident", 201, "Incident 201 created") &&
              incidents.searchIncidentId(201),
          "Record incident creation and retain the indexed ID");
    check(manager.updateIncident(updatedIncident) == Result::Recorded &&
              matchesLatest(6, "updated", "Incident", 201, "Incident 201 updated"),
          "Record an incident update");
    Incident found;
    std::ostringstream connections;
    check(manager.deleteDevice(101) == Result::Rejected && manager.countActions() == 6 &&
              incidents.searchIncident(201, found) && found.status == "Closed" &&
              incidents.searchIncidentId(201) && devices.displayConnectedDevices(101, connections) &&
              connections.str() == "101: 102\n",
          "Block referenced device deletion and preserve the edge, incident, and history");

    check(manager.addAlert(first) == Result::Recorded &&
              matchesLatest(7, "added", "Alert", 301, "Alert 301 added"),
          "Record an alert addition");
    check(manager.addAlert(second) == Result::Recorded &&
              matchesLatest(8, "added", "Alert", 300, "Alert 300 added"),
          "Record alert additions in arrival order");
    check(manager.addAlert(first) == Result::Rejected &&
              manager.addAlert(Alert{302, 999, "Missing device", "Low"}) == Result::Rejected &&
              manager.addConnection(102, 101) == Result::Rejected &&
              manager.removeConnection(101, 999) == Result::Rejected && manager.countActions() == 8 &&
              alerts.countPendingAlerts() == 2,
          "Keep history and the alert queue unchanged on rejected operations");
    Alert processed;
    check(manager.processNextAlert(processed) == Result::Recorded && processed.id == first.id &&
              processed.deviceId == first.deviceId && processed.description == first.description &&
              processed.severity == first.severity && alerts.countPendingAlerts() == 1 &&
              matchesLatest(9, "processed", "Alert", 301, "Alert 301 processed"),
          "Record processing the oldest alert and return its full contents");
    check(manager.processNextAlert(processed) == Result::Recorded && processed.id == second.id &&
              matchesLatest(10, "processed", "Alert", 300, "Alert 300 processed") &&
              manager.processNextAlert(processed) == Result::Rejected && manager.countActions() == 10,
          "Preserve FIFO order and leave empty processing unrecorded");
    check(manager.removeConnection(101, 102) == Result::Recorded &&
              matchesLatest(11, "removed", "Connection", 101, "Connection between devices 101 and 102 removed"),
          "Record a successful connection removal");
    check(manager.deleteIncident(201) == Result::Recorded &&
              matchesLatest(12, "deleted", "Incident", 201, "Incident 201 deleted") &&
              !incidents.searchIncident(201, found) && !incidents.searchIncidentId(201),
          "Record incident deletion after removing the record and its BST ID");
    Device device;
    check(manager.deleteDevice(101) == Result::Recorded &&
              matchesLatest(13, "deleted", "Device", 101, "Device 101 deleted") &&
              !devices.searchDevice(101, device) && devices.searchDevice(102, device),
          "Record device deletion once the incident reference is gone");
    check(!manager.isHistoryEmpty() && manager.countActions() == 13 &&
              manager.peekLatestAction(latest) && latest.actionId == 13 &&
              manager.peekLatestAction(latest) && latest.actionId == 13 && manager.countActions() == 13,
          "Count only successful actions and peek without removing them");
    std::ostringstream history;
    manager.viewHistory(history);
    std::istringstream lines(history.str());
    bool newestFirst = true;
    for (int id = 13; id > 0; --id)
    {
        std::string line;
        const std::string prefix = "Action ID: " + std::to_string(id) + ",";
        newestFirst = newestFirst && std::getline(lines, line) && line.compare(0, prefix.size(), prefix) == 0;
    }
    std::string extra;
    check(newestFirst && !std::getline(lines, extra) && manager.countActions() == 13 &&
              manager.peekLatestAction(latest) && latest.actionId == 13,
          "Display every unique action ID newest first without changing the stack");

    std::cout << '\n' << passed << " passed, " << failed << " failed.\n";
    return failed == 0 ? 0 : 1;
}
