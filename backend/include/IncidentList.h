#ifndef INCIDENT_LIST_H
#define INCIDENT_LIST_H

#include "Records.h"

#include <cstddef>
#include <iosfwd>
#include <vector>

class IncidentList
{
public:
    IncidentList() = default;
    ~IncidentList();
    IncidentList(const IncidentList&) = delete;
    IncidentList& operator=(const IncidentList&) = delete;

    bool addIncident(const Incident& incident);
    bool searchIncident(int id, Incident& result) const;
    bool updateIncident(const Incident& incident);
    bool deleteIncident(int id);
    void displayIncidents(std::ostream& output) const;
    std::size_t countIncidents() const;
    bool isEmpty() const;
    bool referencesDevice(int deviceId) const;

    std::vector<Incident> getIncidents() const;

private:
    struct Node
    {
        Incident incident;
        Node* next;
    };

    Node* head = nullptr;
};

#endif
