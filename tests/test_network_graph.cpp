#include "NetworkGraph.h"

#include <iostream>
#include <sstream>
#include <type_traits>

static_assert(!std::is_copy_constructible_v<NetworkGraph>);
static_assert(!std::is_copy_assignable_v<NetworkGraph>);

int main()
{
    int passed = 0;
    int failed = 0;
    const auto check = [&](bool success, const char* description)
    {
        if (success)
        {
            ++passed;
            std::cout << "PASS - ";
        }
        else
        {
            ++failed;
            std::cout << "FAIL - ";
        }
        std::cout << description << '\n';
    };

    NetworkGraph graph;
    std::ostringstream empty;
    graph.displayConnections(empty);
    check(graph.countDevices() == 0 && !graph.deviceExists(101) &&
              !graph.areConnected(101, 102) && !graph.removeDevice(101) &&
              !graph.addConnection(101, 102) && !graph.removeConnection(101, 102) &&
              !graph.displayConnectedDevices(101, empty) && empty.str().empty(),
          "Handle empty graph operations");
    check(graph.addDevice(101) && graph.countDevices() == 1, "Add the first device");
    check(graph.addDevice(102) && graph.addDevice(103) && graph.addDevice(104) &&
              graph.countDevices() == 4,
          "Add and count multiple devices");
    check(!graph.addDevice(102), "Reject a duplicate device ID");
    check(!graph.addDevice(0) && !graph.addDevice(-1) && graph.countDevices() == 4,
          "Reject zero and negative IDs without changing the count");
    check(graph.deviceExists(101) && graph.deviceExists(104) && !graph.deviceExists(999),
          "Find existing devices and reject a missing ID");

    check(graph.addConnection(101, 102), "Add a connection");
    check(graph.areConnected(101, 102) && graph.areConnected(102, 101),
          "Find a connection in both directions");
    check(!graph.addConnection(101, 102) && !graph.addConnection(102, 101),
          "Reject duplicate connections in either direction");
    check(!graph.addConnection(101, 101) && !graph.areConnected(101, 101),
          "Reject a self-connection");
    check(!graph.addConnection(101, 999) && !graph.addConnection(999, 101) &&
              !graph.areConnected(101, 999) && !graph.areConnected(999, 101),
          "Reject a connection with a missing endpoint in either position");
    check(graph.addConnection(101, 103) && graph.areConnected(103, 101),
          "Add multiple connections to one device");
    check(graph.areConnected(101, 103) && !graph.areConnected(102, 103) &&
              !graph.areConnected(101, 104),
          "Report only direct connections");

    std::ostringstream direct;
    check(graph.displayConnectedDevices(101, direct) && direct.str() == "101: 103 102\n",
          "Display direct neighbors newest first");
    std::ostringstream all;
    graph.displayConnections(all);
    check(all.str() == "104:\n103: 101\n102: 101\n101: 103 102\n",
          "Display the complete adjacency list, including an isolated device");
    check(graph.countDevices() == 4, "Keep the vertex count after connection operations");

    check(graph.removeConnection(102, 101) && !graph.areConnected(101, 102) &&
              !graph.areConnected(102, 101) && graph.areConnected(101, 103),
          "Remove both directions of an edge and keep another edge");
    check(!graph.removeConnection(101, 102) && !graph.removeConnection(101, 999),
          "Reject removal of missing connections or endpoints");
    check(graph.addConnection(102, 101) && graph.addConnection(102, 103),
          "Re-add a removed edge and connect the surviving devices");
    check(graph.removeDevice(101) && !graph.deviceExists(101) && graph.countDevices() == 3,
          "Delete a device with multiple connections");
    std::ostringstream remaining;
    graph.displayConnections(remaining);
    check(!graph.areConnected(102, 101) && !graph.areConnected(103, 101) &&
              graph.areConnected(102, 103) && graph.areConnected(103, 102) &&
              remaining.str() == "104:\n103: 102\n102: 103\n",
          "Remove every reference to the deleted vertex and retain unrelated edges");

    check(graph.removeDevice(104) && !graph.deviceExists(104) && graph.countDevices() == 2,
          "Delete an isolated device");
    check(!graph.removeDevice(999) && graph.countDevices() == 2,
          "Reject removal of a missing device without changing the count");
    std::ostringstream drained;
    const bool removedAll = graph.removeDevice(103) && graph.removeDevice(102);
    graph.displayConnections(drained);
    check(removedAll && graph.countDevices() == 0 && drained.str().empty(),
          "Delete every remaining vertex");
    check(graph.addDevice(101) && graph.addDevice(102) && graph.addConnection(101, 102) &&
              graph.areConnected(102, 101) && graph.countDevices() == 2,
          "Reuse the graph after emptying it");

    bool hadConnectedVertices;
    {
        NetworkGraph scopedGraph;
        hadConnectedVertices = scopedGraph.addDevice(1) && scopedGraph.addDevice(2) &&
                               scopedGraph.addConnection(1, 2);
    }
    check(hadConnectedVertices, "Exercise destruction of a graph with vertices and an edge");

    std::cout << '\n' << passed << " passed, " << failed << " failed.\n";
    return failed == 0 ? 0 : 1;
}
