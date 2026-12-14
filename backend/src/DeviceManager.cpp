#include "DeviceManager.h"

std::vector<Device> DeviceManager::getDevices() const
{
    return devices.getDevices();
}

std::vector<int> DeviceManager::getConnectedDeviceIds(int id) const
{
    return network.getConnectedDeviceIds(id);
}

std::size_t DeviceManager::countConnections() const
{
    return network.countConnections();
}

bool DeviceManager::deviceExists(int id) const
{
    return network.deviceExists(id);
}

bool DeviceManager::addDevice(const Device& device)
{
    if (!network.addDevice(device.id))
    {
        return false;
    }

    try
    {
        if (devices.addDevice(device))
        {
            return true;
        }
    }
    catch (...)
    {
        network.removeDevice(device.id);
        throw;
    }

    network.removeDevice(device.id);
    return false;
}

void DeviceManager::displayDevices(std::ostream& output) const
{
    devices.displayDevices(output);
}

bool DeviceManager::searchDevice(int id, Device& result) const
{
    return devices.searchDevice(id, result);
}

bool DeviceManager::updateDevice(const Device& device)
{
    return devices.updateDevice(device);
}

bool DeviceManager::deleteDevice(int id)
{
    if (!network.deviceExists(id) || !devices.deleteDevice(id))
    {
        return false;
    }

    // The vertex exists and removal requires no allocation.
    network.removeDevice(id);
    return true;
}

std::size_t DeviceManager::countDevices() const
{
    return devices.countDevices();
}

bool DeviceManager::addConnection(int firstId, int secondId)
{
    return network.addConnection(firstId, secondId);
}

bool DeviceManager::removeConnection(int firstId, int secondId)
{
    return network.removeConnection(firstId, secondId);
}

bool DeviceManager::displayConnectedDevices(int id, std::ostream& output) const
{
    return network.displayConnectedDevices(id, output);
}

bool DeviceManager::areConnected(int firstId, int secondId) const
{
    return network.areConnected(firstId, secondId);
}
