#ifndef NETWORK_GRAPH_H
#define NETWORK_GRAPH_H

#include <cstddef>
#include <iosfwd>
#include <vector>

class NetworkGraph
{
public:
    NetworkGraph() = default;
    ~NetworkGraph();

    NetworkGraph(const NetworkGraph&) = delete;
    NetworkGraph& operator=(const NetworkGraph&) = delete;

    bool addDevice(int deviceId);
    bool removeDevice(int deviceId);
    bool addConnection(int firstId, int secondId);
    bool removeConnection(int firstId, int secondId);
    void displayConnections(std::ostream& output) const;
    bool displayConnectedDevices(int deviceId, std::ostream& output) const;
    bool deviceExists(int deviceId) const;
    bool areConnected(int firstId, int secondId) const;
    std::size_t countDevices() const;

    std::vector<int> getConnectedDeviceIds(int deviceId) const;
    std::size_t countConnections() const;

private:
    struct Neighbor
    {
        int deviceId;
        Neighbor* next;
    };

    struct Vertex
    {
        int deviceId;
        Neighbor* neighbors;
        Vertex* next;
    };

    Vertex* head = nullptr;
    std::size_t deviceCount = 0;

    Vertex* findDevice(int deviceId) const;
    static bool hasNeighbor(const Vertex& vertex, int deviceId);
    static void removeNeighbor(Vertex& vertex, int deviceId);
    static void destroyVertex(Vertex* vertex);
    static void displayNeighbors(const Vertex& vertex, std::ostream& output);
};

#endif
