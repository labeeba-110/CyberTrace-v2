#include "InvestigationManager.h"

#include "AlertManager.h"
#include "DeviceManager.h"
#include "IncidentManager.h"

#include <cstdlib>
#include <iostream>
#include <new>
#include <sstream>

namespace
{
bool failNextAllocation = false;
}

// Confine allocation fault injection to this test executable.
void* operator new(std::size_t size)
{
    if (failNextAllocation)
    {
        failNextAllocation = false;
        throw std::bad_alloc{};
    }
    if (void* memory = std::malloc(size == 0 ? 1 : size))
    {
        return memory;
    }
    throw std::bad_alloc{};
}

void operator delete(void* memory) noexcept
{
    std::free(memory);
}

void operator delete(void* memory, std::size_t) noexcept
{
    std::free(memory);
}

int main()
{
    int passed = 0;
    int failed = 0;
    const auto check = [&](bool success, const char* description)
    {
        ++(success ? passed : failed);
        std::cout << (success ? "PASS - " : "FAIL - ") << description << '\n';
    };

    using Result = InvestigationManager::Result;
    using Undo = InvestigationManager::UndoResult;
    DeviceManager devices;
    IncidentManager incidents(devices);
    AlertManager alerts(devices);
    InvestigationManager manager(devices, incidents, alerts);

    const Device router{101, "Original router with a long name", "Gateway", "192.0.2.1", "Online"};
    const Device changed{101, "Changed", "Core", "192.0.2.10", "Offline"};
    const Device changedAgain{101, "Changed again", "Edge", "192.0.2.11", "Testing"};
    const Device server{102, "Server", "Host", "192.0.2.2", "Online"};
    const Incident original{201, 101, "Login", "High", "Failed sign-ins", "Open"};
    const Incident revised{201, 102, "Network", "Low", "Link interrupted", "Closed"};
    Device current;
    Incident currentIncident;
    InvestigationAction entry;
    const auto deviceMatches = [&](const Device& expected)
    {
        return devices.searchDevice(expected.id, current) && current.id == expected.id &&
               current.name == expected.name && current.type == expected.type &&
               current.ipAddress == expected.ipAddress && current.status == expected.status;
    };

    check(manager.undoLastAction() == Undo::EmptyHistory, "Refuse undo on empty history");
    check(devices.addDevice(router) && devices.addDevice(server) &&
              devices.addConnection(router.id, server.id) && incidents.addIncident(original),
          "Set up shared device, graph, and incident state");

    failNextAllocation = true;
    bool snapshotFailed = false;
    try
    {
        manager.updateDevice(changed);
    }
    catch (const std::bad_alloc&)
    {
        snapshotFailed = true;
    }
    failNextAllocation = false;
    check(snapshotFailed && deviceMatches(router) && manager.isHistoryEmpty(),
          "Leave the record and history intact when snapshot creation fails");

    check(manager.updateDevice(changed) == Result::Recorded &&
              manager.updateDevice(changedAgain) == Result::Recorded &&
              manager.updateIncident(revised) == Result::Recorded && manager.countActions() == 3,
          "Record consecutive updates to devices and incidents");
    std::ostringstream displayed;
    manager.viewHistory(displayed);
    check(manager.peekLatestAction(entry) && entry.actionId == 3 &&
              displayed.str().find("Incident 201 updated") != std::string::npos &&
              manager.countActions() == 3,
          "View and peek at undoable entries without removing them");
    check(manager.undoLastAction() == Undo::Undone &&
              incidents.searchIncident(original.id, currentIncident) &&
              currentIncident.id == original.id && currentIncident.affectedDeviceId == original.affectedDeviceId &&
              currentIncident.type == original.type && currentIncident.severity == original.severity &&
              currentIncident.description == original.description && currentIncident.status == original.status &&
              incidents.searchIncidentId(original.id) && incidents.countIncidents() == 1 &&
              deviceMatches(changedAgain) && manager.countActions() == 2,
          "Undo the newest incident update and restore every field and its BST association");
    check(manager.undoLastAction() == Undo::Undone && deviceMatches(changed) &&
              manager.peekLatestAction(entry) && entry.actionId == 1 && manager.countActions() == 1,
          "Undo the second device update before the first");
    std::ostringstream graph;
    check(manager.undoLastAction() == Undo::Undone && deviceMatches(router) &&
              devices.displayConnectedDevices(router.id, graph) && graph.str() == "101: 102\n" &&
              manager.isHistoryEmpty() && manager.undoLastAction() == Undo::EmptyHistory,
          "Restore every device field and preserve its edge without recording an undo entry");
    check(manager.deleteDevice(router.id) == Result::Rejected && manager.isHistoryEmpty(),
          "Keep the incident-based device deletion guard after restoration");

    check(manager.updateDevice(changed) == Result::Recorded &&
              devices.updateDevice(changedAgain) && manager.undoLastAction() == Undo::RecordChanged &&
              manager.countActions() == 1 && deviceMatches(changedAgain),
          "Leave the entry intact when an external update changes the expected record");
    check(devices.updateDevice(changed) && manager.undoLastAction() == Undo::Undone,
          "Restore from an entry retained after a refused undo");
    check(manager.updateIncident(revised) == Result::Recorded &&
              incidents.deleteIncident(original.id) && manager.undoLastAction() == Undo::RecordMissing &&
              manager.countActions() == 1,
          "Refuse undo when the incident has been removed outside the coordinator");
    check(incidents.addIncident(revised) && devices.deleteDevice(router.id) &&
              manager.undoLastAction() == Undo::RestoreFailed && manager.countActions() == 1 &&
              incidents.searchIncident(original.id, currentIncident) &&
              currentIncident.affectedDeviceId == revised.affectedDeviceId &&
              incidents.searchIncidentId(original.id),
          "Retain the entry when the previous affected device no longer exists");

    const Alert first{301, 102, "First", "High"};
    const Alert second{302, 102, "Second", "Low"};
    check(manager.addAlert(first) == Result::Recorded && manager.addAlert(second) == Result::Recorded &&
              manager.undoLastAction() == Undo::UnsupportedAction && manager.countActions() == 3 &&
              manager.peekLatestAction(entry) && entry.recordId == second.id,
          "Refuse a newer unsupported action without skipping to an older update");
    Alert processed;
    check(manager.processNextAlert(processed) == Result::Recorded && processed.id == first.id &&
              manager.processNextAlert(processed) == Result::Recorded && processed.id == second.id &&
              !alerts.hasPendingAlerts(),
          "Preserve FIFO alert processing after refused undo");

    DeviceManager gapDevices;
    IncidentManager gapIncidents(gapDevices);
    AlertManager gapAlerts(gapDevices);
    InvestigationManager gapManager(gapDevices, gapIncidents, gapAlerts);
    check(gapDevices.addDevice(router) && gapDevices.addDevice(server) &&
              gapDevices.addConnection(router.id, server.id) &&
              gapManager.updateDevice(changed) == Result::Recorded,
          "Set up an undoable action before simulating a history gap");
    // Removing an edge does not allocate, so the next allocation belongs to recording.
    failNextAllocation = true;
    const Result removal = gapManager.removeConnection(router.id, server.id);
    const bool allocationFailed = !failNextAllocation;
    failNextAllocation = false;
    std::ostringstream removedEdge;
    check(allocationFailed && removal == Result::SucceededWithoutHistory &&
              gapDevices.displayConnectedDevices(router.id, removedEdge) && removedEdge.str() == "101:\n" &&
              gapManager.countActions() == 1 && gapManager.peekLatestAction(entry) && entry.actionId == 1 &&
              gapManager.undoLastAction() == Undo::IncompleteHistory,
          "Keep the successful change and earlier history when recording fails");
    check(gapManager.updateDevice(changedAgain) == Result::Recorded &&
              gapManager.countActions() == 2 && gapManager.peekLatestAction(entry) && entry.actionId == 2 &&
              gapManager.undoLastAction() == Undo::IncompleteHistory,
          "Keep undo disabled after a later successful history entry");

    std::cout << '\n' << passed << " passed, " << failed << " failed.\n";
    return failed == 0 ? 0 : 1;
}
