#ifndef INCIDENT_MANAGER_H
#define INCIDENT_MANAGER_H

#include "IncidentBST.h"
#include "IncidentList.h"

#include <vector>

class DeviceManager;

class IncidentManager
{
public:
    // The shared DeviceManager must outlive this manager.
    explicit IncidentManager(DeviceManager& devices);

    bool addIncident(const Incident& incident);
    bool searchIncident(int id, Incident& result) const;
    bool updateIncident(const Incident& incident);
    bool deleteIncident(int id);
    void displayIncidents(std::ostream& output) const;
    std::size_t countIncidents() const;

    bool searchIncidentId(int id) const;
    void displayInorder(std::ostream& output) const;
    void displayPreorder(std::ostream& output) const;
    void displayPostorder(std::ostream& output) const;

    bool deleteUnreferencedDevice(int deviceId);

    std::vector<Incident> getIncidents() const;
    std::vector<int> getIncidentIdsInorder() const;
    std::vector<int> getIncidentIdsPreorder() const;
    std::vector<int> getIncidentIdsPostorder() const;

private:
    DeviceManager& devices;
    IncidentList incidents;
    IncidentBST index;
};

#endif
