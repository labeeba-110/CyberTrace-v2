#include "AlertManager.h"
#include "DeviceManager.h"

std::vector<Alert> AlertManager::getPendingAlerts() const
{
    return pending.getPendingAlerts();
}

AlertManager::AlertManager(DeviceManager& devices)
    : devices(devices)
{
}

bool AlertManager::addAlert(const Alert& alert)
{
    Device device;
    return devices.searchDevice(alert.deviceId, device) && pending.enqueueAlert(alert);
}

void AlertManager::viewPendingAlerts(std::ostream& output) const
{
    pending.displayPendingAlerts(output);
}

bool AlertManager::peekNextAlert(Alert& result) const
{
    return pending.peekAlert(result);
}

bool AlertManager::processNextAlert(Alert& result)
{
    return pending.processAlert(result);
}

std::size_t AlertManager::countPendingAlerts() const
{
    return pending.countAlerts();
}

bool AlertManager::hasPendingAlerts() const
{
    return !pending.isEmpty();
}
