#include "IncidentManager.h"
#include "DeviceManager.h"

#include <iostream>
#include <sstream>

int main()
{
    int passed = 0;
    int failed = 0;
    const auto check = [&](bool success, const char* description)
    {
        if (success)
        {
            ++passed;
            std::cout << "PASS - ";
        }
        else
        {
            ++failed;
            std::cout << "FAIL - ";
        }
        std::cout << description << '\n';
    };

    DeviceManager devices;
    IncidentManager manager(devices);
    const Incident first{30, 101, "Login", "High", "Failed sign-ins", "Open"};
    const Incident second{10, 101, "Review", "Low", "Reviewed logs", "Open"};
    const Incident third{20, 102, "Network", "Low", "Link interrupted", "Open"};
    Incident found;
    Device device;
    std::ostringstream missing;

    check(!manager.addIncident(first) && !manager.searchIncident(30, found) &&
              !manager.searchIncidentId(30) && manager.countIncidents() == 0,
          "Reject creation for a nonexistent device in both structures");
    check(devices.addDevice(Device{101, "Router", "Gateway", "192.0.2.1", "Online"}) &&
              devices.addDevice(Device{102, "Server", "Host", "192.0.2.2", "Online"}) &&
              devices.addConnection(101, 102),
          "Set up shared devices and their connection");
    check(manager.addIncident(first) && manager.searchIncident(30, found) &&
              found.affectedDeviceId == 101 && manager.searchIncidentId(30) &&
              manager.countIncidents() == 1,
          "Store a valid incident and index its ID");
    check(manager.addIncident(second) && manager.addIncident(third) &&
              manager.searchIncident(10, found) && manager.searchIncidentId(10) &&
              manager.searchIncident(20, found) && manager.searchIncidentId(20) &&
              manager.countIncidents() == 3,
          "Synchronize the list and BST across multiple incidents");
    check(!manager.searchIncident(99, found) && !manager.searchIncidentId(99) &&
              !manager.deleteIncident(99) && manager.countIncidents() == 3,
          "Reject lookup and deletion of a missing incident");

    const Incident duplicate{30, 102, "Other", "Low", "Different record", "Closed"};
    check(!manager.addIncident(duplicate) && manager.searchIncident(30, found) &&
              found.affectedDeviceId == 101 && manager.countIncidents() == 3,
          "Reject a duplicate without replacing its record");
    check(!manager.addIncident(Incident{0, 101, {}, {}, {}, {}}) &&
              !manager.addIncident(Incident{-1, 101, {}, {}, {}, {}}) &&
              !manager.searchIncidentId(0) && !manager.searchIncidentId(-1) &&
              !manager.searchIncident(0, found) && !manager.searchIncident(-1, found) &&
              manager.countIncidents() == 3,
          "Reject nonpositive IDs in both structures");

    std::ostringstream inorder;
    std::ostringstream preorder;
    std::ostringstream postorder;
    manager.displayInorder(inorder);
    manager.displayPreorder(preorder);
    manager.displayPostorder(postorder);
    check(inorder.str() == "10\n20\n30\n" && preorder.str() == "30\n10\n20\n" &&
              postorder.str() == "20\n10\n30\n",
          "Display all three BST traversal orders");
    std::ostringstream records;
    manager.displayIncidents(records);
    check(records.str() ==
              "ID: 30, Device ID: 101, Type: Login, Severity: High, Description: Failed sign-ins, Status: Open\n"
              "ID: 10, Device ID: 101, Type: Review, Severity: Low, Description: Reviewed logs, Status: Open\n"
              "ID: 20, Device ID: 102, Type: Network, Severity: Low, Description: Link interrupted, Status: Open\n",
          "Display full records in insertion order");

    const Incident updated{30, 102, "Access", "Medium", "Investigated", "Closed"};
    check(manager.updateIncident(updated) && manager.searchIncident(30, found) &&
              found.id == 30 && found.affectedDeviceId == 102 && found.type == updated.type &&
              found.severity == updated.severity && found.description == updated.description &&
              found.status == updated.status,
          "Update details and reassign an incident to an existing device");
    Incident invalidUpdate = updated;
    invalidUpdate.affectedDeviceId = 999;
    invalidUpdate.status = "Open";
    check(!manager.updateIncident(invalidUpdate) && manager.searchIncident(30, found) &&
              found.affectedDeviceId == 102 && found.status == updated.status,
          "Reject reassignment to a missing device without modifying the record");
    const Incident missingUpdate{99, 102, "Access", "Low", "Missing incident", "Open"};
    check(!manager.updateIncident(missingUpdate) && !manager.searchIncident(99, found) &&
              !manager.searchIncidentId(99),
          "Reject an update to a missing incident even when the device exists");
    std::ostringstream afterUpdate;
    manager.displayPreorder(afterUpdate);
    check(afterUpdate.str() == preorder.str() && manager.countIncidents() == 3,
          "Keep the BST unchanged after successful and failed updates");

    std::ostringstream neighbors;
    check(!manager.deleteUnreferencedDevice(101) && devices.searchDevice(101, device) &&
              devices.displayConnectedDevices(101, neighbors) && neighbors.str() == "101: 102\n" &&
              !manager.deleteUnreferencedDevice(102),
          "Refuse coordinated deletion of referenced devices and retain their connection");
    check(manager.deleteIncident(10) && !manager.searchIncident(10, found) &&
              !manager.searchIncidentId(10) && manager.countIncidents() == 2,
          "Remove the same incident from the list and BST");
    std::ostringstream afterDelete;
    manager.displayInorder(afterDelete);
    check(afterDelete.str() == "20\n30\n" && manager.searchIncidentId(20) &&
              manager.searchIncidentId(30),
          "Keep other IDs indexed after deletion");
    std::ostringstream remainingNeighbors;
    check(manager.deleteUnreferencedDevice(101) && !devices.searchDevice(101, device) &&
              !devices.displayConnectedDevices(101, missing) &&
              devices.displayConnectedDevices(102, remainingNeighbors) &&
              remainingNeighbors.str() == "102:\n",
          "Allow device deletion after its last incident is removed and clean up edges");
    check(manager.deleteIncident(30) && !manager.deleteUnreferencedDevice(102) &&
              manager.deleteIncident(20) && manager.countIncidents() == 0 &&
              !manager.searchIncidentId(30) && !manager.searchIncidentId(20) &&
              manager.deleteUnreferencedDevice(102) && devices.countDevices() == 0,
          "Protect a device until all incidents referencing it are removed");

    std::cout << '\n' << passed << " passed, " << failed << " failed.\n";
    return failed == 0 ? 0 : 1;
}
