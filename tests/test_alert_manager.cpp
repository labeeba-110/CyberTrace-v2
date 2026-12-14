#include "AlertManager.h"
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
    AlertManager manager(devices);
    const Device router{101, "Router", "Gateway", "192.0.2.1", "Online"};
    const Device server{102, "Server", "Host", "192.0.2.2", "Offline"};
    const Alert first{30, 101, "Repeated sign-in failures", "High"};
    const Alert second{10, 102, "Link interrupted", "Medium"};
    const Alert third{20, 101, "Settings changed", "Low"};
    Alert result = third;

    std::ostringstream empty;
    manager.viewPendingAlerts(empty);
    check(!manager.hasPendingAlerts() && manager.countPendingAlerts() == 0 &&
              !manager.peekNextAlert(result) && !manager.processNextAlert(result) &&
              result.id == third.id && empty.str() == "No pending alerts.\n",
          "Handle empty display, peek, and processing");
    check(!manager.addAlert(first) && manager.countPendingAlerts() == 0,
          "Reject an alert before its device exists");
    check(devices.addDevice(router) && devices.addDevice(server) &&
              devices.addConnection(router.id, server.id),
          "Register devices and a connection in the shared manager");
    std::ostringstream devicesBefore;
    devices.displayDevices(devicesBefore);

    check(manager.addAlert(first) && manager.hasPendingAlerts() &&
              manager.countPendingAlerts() == 1,
          "Accept an alert after its device is registered");
    check(manager.addAlert(second) && manager.countPendingAlerts() == 2,
          "Accept an alert for a different device");
    check(manager.addAlert(third) && manager.countPendingAlerts() == 3,
          "Accept multiple alerts for the same device");
    check(manager.peekNextAlert(result) && result.id == first.id &&
              result.deviceId == first.deviceId && result.description == first.description &&
              result.severity == first.severity && manager.peekNextAlert(result) &&
              result.id == first.id && manager.countPendingAlerts() == 3,
          "Peek repeatedly without removing the oldest alert");

    std::ostringstream beforeRejected;
    manager.viewPendingAlerts(beforeRejected);
    check(beforeRejected.str() ==
              "ID: 30, Device ID: 101, Description: Repeated sign-in failures, Severity: High\n"
              "ID: 10, Device ID: 102, Description: Link interrupted, Severity: Medium\n"
              "ID: 20, Device ID: 101, Description: Settings changed, Severity: Low\n",
          "Display all alerts in arrival order");
    check(!manager.addAlert(Alert{0, 101, "Invalid", "Low"}) &&
              !manager.addAlert(Alert{-1, 101, "Invalid", "Low"}),
          "Reject zero and negative alert IDs for an existing device");
    check(!manager.addAlert(Alert{10, 101, "Duplicate", "High"}),
          "Reject a duplicate pending alert ID across devices");
    check(!manager.addAlert(Alert{99, 999, "Missing device", "Low"}),
          "Reject a new alert for a nonexistent device");
    std::ostringstream afterRejected;
    manager.viewPendingAlerts(afterRejected);
    check(manager.countPendingAlerts() == 3 && afterRejected.str() == beforeRejected.str(),
          "Preserve queue order and contents after failed additions");

    check(manager.processNextAlert(result) && result.id == first.id &&
              result.deviceId == first.deviceId && result.description == first.description &&
              result.severity == first.severity && manager.countPendingAlerts() == 2,
          "Process exactly one alert and return every field");
    check(manager.processNextAlert(result) && result.id == second.id &&
              manager.countPendingAlerts() == 1 && manager.processNextAlert(result) &&
              result.id == third.id && !manager.hasPendingAlerts() &&
              manager.countPendingAlerts() == 0,
          "Process the remaining alerts in FIFO order and drain the queue");
    check(!manager.processNextAlert(result) && !manager.peekNextAlert(result) &&
              result.id == third.id,
          "Return false after draining without replacing the result");
    std::ostringstream devicesAfter;
    std::ostringstream connections;
    devices.displayDevices(devicesAfter);
    check(devicesAfter.str() == devicesBefore.str() && devices.countDevices() == 2 &&
              devices.displayConnectedDevices(router.id, connections) &&
              connections.str() == "101: 102\n",
          "Preserve device records and connections while processing alerts");

    check(manager.addAlert(first) && manager.peekNextAlert(result) && result.id == first.id &&
              manager.countPendingAlerts() == 1,
          "Reuse an alert ID and the queue after emptying");
    check(devices.deleteDevice(router.id) && manager.countPendingAlerts() == 1 &&
              !manager.addAlert(third) && manager.processNextAlert(result) &&
              result.id == first.id && result.deviceId == router.id &&
              !manager.hasPendingAlerts(),
          "Keep an already queued alert processable after its device is deleted");

    std::cout << '\n' << passed << " passed, " << failed << " failed.\n";
    return failed == 0 ? 0 : 1;
}
