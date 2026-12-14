#include "IncidentList.h"

#include <ostream>
#include <utility>

std::vector<Incident> IncidentList::getIncidents() const
{
    std::vector<Incident> result;
    for (const Node* node = head; node != nullptr; node = node->next)
    {
        result.push_back(node->incident);
    }
    return result;
}

IncidentList::~IncidentList()
{
    while (head != nullptr)
    {
        Node* first = head;
        head = head->next;
        delete first;
    }
}

bool IncidentList::addIncident(const Incident& incident)
{
    if (incident.id <= 0)
    {
        return false;
    }

    Node** link = &head;
    while (*link != nullptr)
    {
        if ((*link)->incident.id == incident.id)
        {
            return false;
        }
        link = &(*link)->next;
    }
    *link = new Node{incident, nullptr};
    return true;
}

bool IncidentList::searchIncident(int id, Incident& result) const
{
    for (const Node* node = head; node != nullptr; node = node->next)
    {
        if (node->incident.id == id)
        {
            result = node->incident;
            return true;
        }
    }
    return false;
}

bool IncidentList::updateIncident(const Incident& incident)
{
    for (Node* node = head; node != nullptr; node = node->next)
    {
        if (node->incident.id == incident.id)
        {
            // A failed copy leaves the original record intact.
            Incident replacement = incident;
            node->incident = std::move(replacement);
            return true;
        }
    }
    return false;
}

bool IncidentList::deleteIncident(int id)
{
    Node** link = &head;
    while (*link != nullptr && (*link)->incident.id != id)
    {
        link = &(*link)->next;
    }
    if (*link == nullptr)
    {
        return false;
    }
    Node* removed = *link;
    *link = removed->next;
    delete removed;
    return true;
}

void IncidentList::displayIncidents(std::ostream& output) const
{
    if (isEmpty())
    {
        output << "No incidents found.\n";
        return;
    }
    for (const Node* node = head; node != nullptr; node = node->next)
    {
        const Incident& incident = node->incident;
        output << "ID: " << incident.id << ", Device ID: " << incident.affectedDeviceId
               << ", Type: " << incident.type << ", Severity: " << incident.severity
               << ", Description: " << incident.description << ", Status: " << incident.status << '\n';
    }
}

std::size_t IncidentList::countIncidents() const
{
    std::size_t count = 0;
    for (const Node* node = head; node != nullptr; node = node->next)
    {
        ++count;
    }
    return count;
}

bool IncidentList::isEmpty() const
{
    return head == nullptr;
}

bool IncidentList::referencesDevice(int deviceId) const
{
    for (const Node* node = head; node != nullptr; node = node->next)
    {
        if (node->incident.affectedDeviceId == deviceId)
        {
            return true;
        }
    }
    return false;
}
