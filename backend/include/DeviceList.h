#ifndef DEVICE_LIST_H
#define DEVICE_LIST_H

#include "Records.h"

#include <cstddef>
#include <iosfwd>
#include <vector>

class DeviceList
{
public:
    DeviceList() = default;
    ~DeviceList();

    // Each list owns its nodes. Copying the head would share ownership.
    DeviceList(const DeviceList&) = delete;
    DeviceList& operator=(const DeviceList&) = delete;

    bool addDevice(const Device& device);
    void displayDevices(std::ostream& output) const;
    bool searchDevice(int id, Device& result) const;
    bool updateDevice(const Device& device);
    bool deleteDevice(int id);
    std::size_t countDevices() const;

    std::vector<Device> getDevices() const;

private:
    struct Node
    {
        Device device;
        Node* next;
    };

    Node* head = nullptr;
};

#endif
