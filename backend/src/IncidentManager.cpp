#include "IncidentManager.h"
#include "DeviceManager.h"

std::vector<Incident> IncidentManager::getIncidents() const
{
    return incidents.getIncidents();
}

std::vector<int> IncidentManager::getIncidentIdsInorder() const
{
    return index.getIncidentIdsInorder();
}

std::vector<int> IncidentManager::getIncidentIdsPreorder() const
{
    return index.getIncidentIdsPreorder();
}

std::vector<int> IncidentManager::getIncidentIdsPostorder() const
{
    return index.getIncidentIdsPostorder();
}

IncidentManager::IncidentManager(DeviceManager& devices)
    : devices(devices)
{
}

bool IncidentManager::addIncident(const Incident& incident)
{
    Device device;
    if (!devices.searchDevice(incident.affectedDeviceId, device) ||
        !index.insertIncidentId(incident.id))
    {
        return false;
    }

    try
    {
        if (incidents.addIncident(incident))
        {
            return true;
        }
    }
    catch (...)
    {
        index.deleteIncidentId(incident.id);
        throw;
    }

    index.deleteIncidentId(incident.id);
    return false;
}

bool IncidentManager::searchIncident(int id, Incident& result) const
{
    return incidents.searchIncident(id, result);
}

bool IncidentManager::updateIncident(const Incident& incident)
{
    Device device;
    return devices.searchDevice(incident.affectedDeviceId, device) &&
           incidents.updateIncident(incident);
}

bool IncidentManager::deleteIncident(int id)
{
    if (!index.searchIncidentId(id) || !incidents.deleteIncident(id))
    {
        return false;
    }

    // The ID exists and deleting it from the tree does not allocate.
    return index.deleteIncidentId(id);
}

void IncidentManager::displayIncidents(std::ostream& output) const
{
    incidents.displayIncidents(output);
}

std::size_t IncidentManager::countIncidents() const
{
    return incidents.countIncidents();
}

bool IncidentManager::searchIncidentId(int id) const
{
    return index.searchIncidentId(id);
}

void IncidentManager::displayInorder(std::ostream& output) const
{
    index.displayInorder(output);
}

void IncidentManager::displayPreorder(std::ostream& output) const
{
    index.displayPreorder(output);
}

void IncidentManager::displayPostorder(std::ostream& output) const
{
    index.displayPostorder(output);
}

bool IncidentManager::deleteUnreferencedDevice(int deviceId)
{
    return !incidents.referencesDevice(deviceId) && devices.deleteDevice(deviceId);
}
