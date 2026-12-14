#include "DeviceList.h"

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

    DeviceList devices;
    const Device router{1, "Router", "Gateway", "192.0.2.1", "Online"};
    const Device switchDevice{2, "Switch", "Switch", "192.0.2.2", "Online"};
    const Device laptop{3, "Laptop", "Endpoint", "192.0.2.3", "Offline"};
    const Device server{4, "Server", "Host", "192.0.2.4", "Online"};
    Device found;

    std::ostringstream emptyOutput;
    devices.displayDevices(emptyOutput);
    check(devices.countDevices() == 0 && !devices.searchDevice(1, found) &&
              !devices.updateDevice(router) && !devices.deleteDevice(1) &&
              emptyOutput.str() == "No devices found.\n",
          "Handle operations on an empty list");

    check(devices.addDevice(router) && devices.countDevices() == 1,
          "Insert into an empty list");
    check(devices.addDevice(switchDevice) && devices.addDevice(laptop) &&
              devices.addDevice(server),
          "Insert multiple devices");
    check(devices.countDevices() == 4, "Count four devices");

    std::ostringstream output;
    devices.displayDevices(output);
    check(output.str() ==
              "ID: 1, Name: Router, Type: Gateway, IP address: 192.0.2.1, Status: Online\n"
              "ID: 2, Name: Switch, Type: Switch, IP address: 192.0.2.2, Status: Online\n"
              "ID: 3, Name: Laptop, Type: Endpoint, IP address: 192.0.2.3, Status: Offline\n"
              "ID: 4, Name: Server, Type: Host, IP address: 192.0.2.4, Status: Online\n",
          "Display all devices in insertion order");

    check(devices.searchDevice(1, found) && found.id == router.id &&
              found.name == router.name && found.type == router.type &&
              found.ipAddress == router.ipAddress && found.status == router.status,
          "Search for an existing device");
    check(!devices.searchDevice(99, found), "Search for a nonexistent device");

    const Device updated{2, "Core Switch", "Core", "192.0.2.20", "Offline"};
    check(devices.updateDevice(updated) && devices.searchDevice(2, found) &&
              found.id == updated.id && found.name == updated.name &&
              found.type == updated.type && found.ipAddress == updated.ipAddress &&
              found.status == updated.status && devices.countDevices() == 4,
          "Update an existing device");
    const Device missing{99, "Unknown", "Host", "192.0.2.99", "Offline"};
    check(!devices.updateDevice(missing) && devices.countDevices() == 4,
          "Update a nonexistent device");
    check(!devices.addDevice(switchDevice) && devices.countDevices() == 4 &&
              devices.searchDevice(2, found) && found.name == updated.name,
          "Reject a duplicate ID");

    Device invalid = router;
    invalid.id = 0;
    check(!devices.addDevice(invalid) && !devices.searchDevice(0, found) &&
              !devices.updateDevice(invalid) && !devices.deleteDevice(0) &&
              devices.countDevices() == 4,
          "Reject a zero ID");
    invalid.id = -1;
    check(!devices.addDevice(invalid) && !devices.searchDevice(-1, found) &&
              !devices.updateDevice(invalid) && !devices.deleteDevice(-1) &&
              devices.countDevices() == 4,
          "Reject a negative ID");

    check(!devices.deleteDevice(99) && devices.countDevices() == 4,
          "Delete a nonexistent device");
    check(devices.deleteDevice(1) && !devices.searchDevice(1, found) &&
              devices.searchDevice(2, found) && devices.countDevices() == 3,
          "Delete the first node");
    check(devices.deleteDevice(3) && !devices.searchDevice(3, found) &&
              devices.searchDevice(2, found) && devices.searchDevice(4, found) &&
              devices.countDevices() == 2,
          "Delete a middle node");
    check(devices.deleteDevice(4) && !devices.searchDevice(4, found) &&
              devices.searchDevice(2, found) && devices.countDevices() == 1,
          "Delete the last node");
    check(devices.deleteDevice(2) && devices.countDevices() == 0 &&
              !devices.searchDevice(2, found) && !devices.deleteDevice(2),
          "Delete all nodes and confirm the list is empty");
    check(devices.addDevice(router) && devices.countDevices() == 1 &&
              devices.searchDevice(1, found) && found.name == router.name,
          "Reuse the list after deleting everything");

    std::cout << '\n' << passed << " passed, " << failed << " failed.\n";
    return failed == 0 ? 0 : 1;
}
