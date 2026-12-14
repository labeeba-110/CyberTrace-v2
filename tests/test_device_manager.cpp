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

    DeviceManager manager;
    const Device router{101, "Router", "Gateway", "192.0.2.1", "Online"};
    const Device laptop{102, "Laptop", "Endpoint", "192.0.2.2", "Online"};
    const Device server{103, "Server", "Host", "192.0.2.3", "Offline"};
    Device found;
    const auto matchesNeighbors = [&](int id, const char* expected)
    {
        std::ostringstream output;
        return manager.displayConnectedDevices(id, output) && output.str() == expected;
    };

    std::ostringstream empty;
    manager.displayDevices(empty);
    check(manager.countDevices() == 0 && !manager.searchDevice(101, found) &&
              !manager.deleteDevice(101) && !manager.updateDevice(router) &&
              !manager.addConnection(101, 102) && !manager.removeConnection(101, 102) &&
              !manager.displayConnectedDevices(101, empty) &&
              empty.str() == "No devices found.\n",
          "Handle operations on an empty manager");

    check(manager.addDevice(router) && manager.searchDevice(101, found) &&
              found.name == router.name && matchesNeighbors(101, "101:\n") &&
              manager.countDevices() == 1,
          "Add one record and its graph vertex");
    check(manager.addDevice(laptop) && manager.addDevice(server) &&
              manager.searchDevice(102, found) && manager.searchDevice(103, found) &&
              matchesNeighbors(102, "102:\n") && matchesNeighbors(103, "103:\n") &&
              manager.countDevices() == 3,
          "Add multiple records and matching graph vertices");
    check(manager.searchDevice(102, found) && found.id == 102 &&
              !manager.searchDevice(999, found),
          "Find an existing record and reject a missing ID");

    std::ostringstream records;
    manager.displayDevices(records);
    check(records.str() ==
              "ID: 101, Name: Router, Type: Gateway, IP address: 192.0.2.1, Status: Online\n"
              "ID: 102, Name: Laptop, Type: Endpoint, IP address: 192.0.2.2, Status: Online\n"
              "ID: 103, Name: Server, Type: Host, IP address: 192.0.2.3, Status: Offline\n",
          "Display complete records in insertion order");

    check(manager.addConnection(101, 102) && matchesNeighbors(101, "101: 102\n") &&
              matchesNeighbors(102, "102: 101\n"),
          "Add and display a direct connection in both directions");
    const Device updated{101, "Core Router", "Infrastructure", "192.0.2.10", "Offline"};
    check(manager.updateDevice(updated) && manager.searchDevice(101, found) &&
              found.id == router.id && found.name == updated.name &&
              found.type == updated.type && found.ipAddress == updated.ipAddress &&
              found.status == updated.status && matchesNeighbors(101, "101: 102\n") &&
              matchesNeighbors(102, "102: 101\n"),
          "Update every editable field while preserving the ID and edge");
    check(!manager.addDevice(router) && manager.searchDevice(101, found) &&
              found.name == updated.name && matchesNeighbors(101, "101: 102\n") &&
              manager.countDevices() == 3,
          "Reject a duplicate without altering the record or vertex");

    Device invalid = router;
    invalid.id = 0;
    const bool rejectedZero = !manager.addDevice(invalid);
    invalid.id = -1;
    std::ostringstream missing;
    check(rejectedZero && !manager.addDevice(invalid) &&
              !manager.searchDevice(0, found) && !manager.searchDevice(-1, found) &&
              !manager.displayConnectedDevices(0, missing) &&
              !manager.displayConnectedDevices(-1, missing) && manager.countDevices() == 3,
          "Reject invalid IDs in both structures");
    check(!manager.addConnection(101, 999) && !manager.addConnection(999, 101) &&
              !manager.addConnection(101, 101) && !manager.addConnection(102, 101) &&
              matchesNeighbors(101, "101: 102\n") && matchesNeighbors(102, "102: 101\n"),
          "Reject invalid connections without changing existing edges");
    check(!manager.updateDevice(Device{999, "Missing", "Host", "192.0.2.99", "Offline"}) &&
              !manager.deleteDevice(999) && !manager.removeConnection(101, 103) &&
              !manager.searchDevice(999, found) && !manager.displayConnectedDevices(999, missing) &&
              matchesNeighbors(101, "101: 102\n") && manager.countDevices() == 3,
          "Keep both structures consistent when operations fail");

    check(manager.removeConnection(102, 101) && matchesNeighbors(101, "101:\n") &&
              matchesNeighbors(102, "102:\n") && !manager.removeConnection(101, 102),
          "Remove an existing edge from both endpoints");
    check(manager.addConnection(101, 102) && manager.addConnection(101, 103) &&
              manager.addConnection(102, 103),
          "Connect a device to two neighbors with a separate surviving edge");
    check(manager.deleteDevice(101) && !manager.searchDevice(101, found) &&
              !manager.displayConnectedDevices(101, missing) &&
              !manager.addConnection(101, 102) && manager.countDevices() == 2,
          "Delete a connected device from the record list and graph");
    check(matchesNeighbors(102, "102: 103\n") && matchesNeighbors(103, "103: 102\n"),
          "Remove references to the deleted device and preserve the surviving edge");

    check(manager.deleteDevice(103) && matchesNeighbors(102, "102:\n") &&
              manager.countDevices() == 1 && manager.deleteDevice(102) &&
              !manager.searchDevice(102, found) && !manager.displayConnectedDevices(102, missing) &&
              manager.countDevices() == 0,
          "Count mixed removals and empty both structures");
    check(manager.addDevice(laptop) && manager.addDevice(router) &&
              matchesNeighbors(102, "102:\n") && matchesNeighbors(101, "101:\n") &&
              manager.addConnection(102, 101) && manager.searchDevice(101, found) &&
              found.name == router.name && manager.countDevices() == 2,
          "Reuse deleted IDs after emptying the manager without stale data or edges");

    std::cout << '\n' << passed << " passed, " << failed << " failed.\n";
    return failed == 0 ? 0 : 1;
}
