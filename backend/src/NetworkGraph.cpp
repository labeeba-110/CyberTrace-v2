#include "NetworkGraph.h"

#include <memory>
#include <ostream>

std::vector<int> NetworkGraph::getConnectedDeviceIds(int deviceId) const
{
    std::vector<int> result;
    const Vertex* vertex = findDevice(deviceId);
    if (vertex != nullptr)
    {
        for (const Neighbor* neighbor = vertex->neighbors; neighbor != nullptr; neighbor = neighbor->next)
        {
            result.push_back(neighbor->deviceId);
        }
    }
    return result;
}

std::size_t NetworkGraph::countConnections() const
{
    std::size_t count = 0;
    for (const Vertex* vertex = head; vertex != nullptr; vertex = vertex->next)
    {
        for (const Neighbor* neighbor = vertex->neighbors; neighbor != nullptr; neighbor = neighbor->next)
        {
            // Each undirected connection appears at both endpoints.
            if (vertex->deviceId < neighbor->deviceId)
            {
                ++count;
            }
        }
    }
    return count;
}

NetworkGraph::~NetworkGraph()
{
    while (head != nullptr)
    {
        Vertex* vertex = head;
        head = head->next;
        destroyVertex(vertex);
    }
}

bool NetworkGraph::addDevice(int deviceId)
{
    if (deviceId <= 0 || deviceExists(deviceId))
    {
        return false;
    }

    head = new Vertex{deviceId, nullptr, head};
    ++deviceCount;
    return true;
}

bool NetworkGraph::removeDevice(int deviceId)
{
    // Walk the links so removing the first vertex also updates head.
    Vertex** link = &head;
    while (*link != nullptr && (*link)->deviceId != deviceId)
    {
        link = &(*link)->next;
    }
    if (*link == nullptr)
    {
        return false;
    }

    Vertex* removed = *link;
    *link = removed->next;
    for (Vertex* vertex = head; vertex != nullptr; vertex = vertex->next)
    {
        removeNeighbor(*vertex, deviceId);
    }
    destroyVertex(removed);
    --deviceCount;
    return true;
}

bool NetworkGraph::addConnection(int firstId, int secondId)
{
    if (firstId == secondId)
    {
        return false;
    }
    Vertex* first = findDevice(firstId);
    Vertex* second = findDevice(secondId);
    if (first == nullptr || second == nullptr || hasNeighbor(*first, secondId))
    {
        return false;
    }

    // Allocate both entries before linking either. The first is freed if the second allocation throws.
    auto firstEntry = std::make_unique<Neighbor>(Neighbor{secondId, first->neighbors});
    auto secondEntry = std::make_unique<Neighbor>(Neighbor{firstId, second->neighbors});
    first->neighbors = firstEntry.release();
    second->neighbors = secondEntry.release();
    return true;
}

bool NetworkGraph::removeConnection(int firstId, int secondId)
{
    Vertex* first = findDevice(firstId);
    Vertex* second = findDevice(secondId);
    if (first == nullptr || second == nullptr || !hasNeighbor(*first, secondId))
    {
        return false;
    }

    removeNeighbor(*first, secondId);
    removeNeighbor(*second, firstId);
    return true;
}

void NetworkGraph::displayConnections(std::ostream& output) const
{
    for (const Vertex* vertex = head; vertex != nullptr; vertex = vertex->next)
    {
        displayNeighbors(*vertex, output);
    }
}

bool NetworkGraph::displayConnectedDevices(int deviceId, std::ostream& output) const
{
    const Vertex* vertex = findDevice(deviceId);
    if (vertex == nullptr)
    {
        return false;
    }

    displayNeighbors(*vertex, output);
    return true;
}

bool NetworkGraph::deviceExists(int deviceId) const
{
    return findDevice(deviceId) != nullptr;
}

bool NetworkGraph::areConnected(int firstId, int secondId) const
{
    const Vertex* first = findDevice(firstId);
    return first != nullptr && hasNeighbor(*first, secondId);
}

std::size_t NetworkGraph::countDevices() const
{
    return deviceCount;
}

NetworkGraph::Vertex* NetworkGraph::findDevice(int deviceId) const
{
    for (Vertex* vertex = head; vertex != nullptr; vertex = vertex->next)
    {
        if (vertex->deviceId == deviceId)
        {
            return vertex;
        }
    }
    return nullptr;
}

bool NetworkGraph::hasNeighbor(const Vertex& vertex, int deviceId)
{
    for (const Neighbor* neighbor = vertex.neighbors; neighbor != nullptr; neighbor = neighbor->next)
    {
        if (neighbor->deviceId == deviceId)
        {
            return true;
        }
    }
    return false;
}

void NetworkGraph::removeNeighbor(Vertex& vertex, int deviceId)
{
    Neighbor** link = &vertex.neighbors;
    while (*link != nullptr && (*link)->deviceId != deviceId)
    {
        link = &(*link)->next;
    }
    if (*link != nullptr)
    {
        Neighbor* removed = *link;
        *link = removed->next;
        delete removed;
    }
}

void NetworkGraph::destroyVertex(Vertex* vertex)
{
    while (vertex->neighbors != nullptr)
    {
        Neighbor* neighbor = vertex->neighbors;
        vertex->neighbors = neighbor->next;
        delete neighbor;
    }
    delete vertex;
}

void NetworkGraph::displayNeighbors(const Vertex& vertex, std::ostream& output)
{
    output << vertex.deviceId << ':';
    for (const Neighbor* neighbor = vertex.neighbors; neighbor != nullptr; neighbor = neighbor->next)
    {
        output << ' ' << neighbor->deviceId;
    }
    output << '\n';
}
