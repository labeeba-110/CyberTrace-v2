#ifndef DEVICE_MANAGER_H
#define DEVICE_MANAGER_H

#include "DeviceList.h"
#include "NetworkGraph.h"

#include <cstddef>
#include <iosfwd>
#include <vector>

class DeviceManager
{
public:
    bool addDevice(const Device& device);
    void displayDevices(std::ostream& output) const;
    bool searchDevice(int id, Device& result) const;
    bool updateDevice(const Device& device);
    bool deleteDevice(int id);
    std::size_t countDevices() const;

    bool addConnection(int firstId, int secondId);
    bool removeConnection(int firstId, int secondId);
    bool areConnected(int firstId, int secondId) const;
    bool displayConnectedDevices(int id, std::ostream& output) const;

    std::vector<Device> getDevices() const;
    std::vector<int> getConnectedDeviceIds(int id) const;
    std::size_t countConnections() const;
    bool deviceExists(int id) const;

private:
    DeviceList devices;
    NetworkGraph network;
};

#endif
