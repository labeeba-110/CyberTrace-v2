# CyberTrace

CyberTrace is a C++17 Data Structures Lab project for managing simulated network devices, cybersecurity incidents and security alerts. It has a graphical interface built with raylib 5.5 on top of a backend of manually implemented data structures.

| Data structure | Used for | Files |
|---|---|---|
| Singly linked list | Device records, incident records | `DeviceList`, `IncidentList` |
| Queue (FIFO) | Pending security alerts | `AlertQueue` |
| Stack (LIFO) | Investigation history and undo | `HistoryStack` |
| Binary search tree | Incident ID index and traversals | `IncidentBST` |
| Graph (adjacency list) | Device connections | `NetworkGraph` |

## Quick start on Windows

Requirements: MSYS2 (UCRT64) with g++ and raylib. If raylib is missing, run this in the **MSYS2 UCRT64** terminal:

```bash
pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-raylib
```

`C:\msys64\ucrt64\bin` must be on your PATH for the commands below. Then, from the project folder in PowerShell:

```powershell
.\build.bat          # builds CyberTrace.exe and copies the DLLs it needs
.\CyberTrace.exe     # starts the GUI
.\run_tests.bat      # optional: compiles and runs all 13 test suites
```

To hand the program to someone without MSYS2, give them `CyberTrace.exe` together with the `.dll` files that `build.bat` copied into the same folder.

## Project structure

- `gui/main.cpp` is the raylib interface and the program's entry point.
- `backend/include/` and `backend/src/` hold the records, data structures, managers and the `CyberTraceApp` coordinator.
- `tests/` holds one test program per module plus integration suites.
- `build.bat` builds the GUI. `run_tests.bat` builds and runs every test suite into `build/tests/`.
- `.github/workflows/cpp-tests.yml` runs the same tests on GitHub Actions.

## Graphical interface

The window has six pages, selected from the sidebar.

- **Dashboard** shows live counts, the newest history entries, the next alert in the queue and system status. **LOAD DEMO DATA** fills every structure with sample devices, incidents, alerts and links. It only works on an empty system.
- **Devices** adds, searches, updates and deletes devices in the device linked list. Clicking a table row loads it into the form. A device that an incident still refers to cannot be deleted.
- **Incidents** manages incident records in the incident linked list. The BST panel searches the incident ID tree, runs in-order, pre-order and post-order traversals with a step-by-step animation, and draws the tree.
- **Security Alerts** enqueues alerts at the rear and processes (dequeues) them from the front. The queue is drawn with FRONT and REAR markers.
- **Investigation History** draws the history stack with the newest action on top. **UNDO LAST ACTION** restores the previous values when the top action is a device or incident update.
- **Network** connects and disconnects devices, lists a device's neighbours, shows the adjacency list and draws the graph. Left-click a device in the map to set Device A, right-click to set Device B.

Every change made through the interface goes through `CyberTraceApp`, so it is recorded on the history stack.

## Device linked list

- `addDevice` appends a record with a unique positive ID.
- `displayDevices` writes all fields in insertion order to an output stream such as `std::cout`.
- `searchDevice` finds a record by ID and copies it into the caller's result variable on success.
- `updateDevice` uses the supplied record's ID to find the device and replaces its name, type, IP address, and status.
- `deleteDevice` removes a record by ID.
- `countDevices` returns the number of records.

Each node holds one device and a `next` pointer, which stores the address of the next node. The `head` pointer stores the address of the first node. An empty list has a null `head`, and the last node has a null `next`. To traverse the list, start at `head` and follow `next` until it is null. Insertion allocates a node with `new` and links it at the end. Deletion reconnects the list around the removed node before freeing it with `delete`. The destructor frees any remaining nodes.

## Run the device list tests on Windows

From the project folder in PowerShell, run the following commands. Create `backend\bin` first if it does not exist.

```powershell
g++ -std=c++17 -Wall -Wextra -pedantic -I "backend\include" "backend\src\DeviceList.cpp" "tests\test_device_list.cpp" -o "backend\bin\test_device_list.exe"
.\backend\bin\test_device_list.exe
```

The executable prints a PASS or FAIL result for each check and returns a nonzero exit code if any check fails.

## Security alert queue

The queue holds incoming alerts until they can be processed. FIFO means first in, first out, so processing follows arrival order. Each node stores an alert and a pointer to the next node. The `front` pointer identifies the oldest alert, and the `rear` pointer identifies the newest one. Enqueueing links a new node after the rear. Processing copies the oldest alert to the caller, advances the front, and deletes the old node. Both pointers are null when the queue is empty. The destructor releases any remaining nodes.

- `enqueueAlert` appends an alert with a positive ID that is unique among pending alerts. `AlertManager` checks device existence before enqueueing.
- `processAlert` copies and removes the oldest alert. It returns `false` when the queue is empty.
- `peekAlert` copies the oldest alert without removing it. It returns `false` when the queue is empty.
- `displayPendingAlerts` writes pending alerts to an output stream in FIFO order.
- `countAlerts` returns the pending count.
- `isEmpty` reports whether any alerts are pending.

## Run the alert queue tests on Windows

From the project folder in PowerShell, run the following commands. Create `backend\bin` first if it does not exist.

```powershell
g++ -std=c++17 -Wall -Wextra -pedantic -I "backend\include" "backend\src\AlertQueue.cpp" "tests\test_alert_queue.cpp" -o "backend\bin\test_alert_queue.exe"
.\backend\bin\test_alert_queue.exe
```

The test executable prints PASS or FAIL for each check and returns a nonzero exit code if any check fails.

## Investigation history stack

The stack stores investigation actions and allows repeated actions on the same record. The `top` pointer identifies the newest node. Pushing links a new node above the current top. Popping copies the newest action to the caller, moves the pointer to the next older node, and deletes the removed node. This is last in, first out (LIFO). An empty stack has a null top, and the destructor releases any remaining nodes.

- `pushAction` stores an action at the top.
- `popAction` copies and removes the newest action. It returns `false` when empty.
- `peekAction` copies the newest action without removing it. It returns `false` when empty.
- `displayHistory` writes actions from newest to oldest.
- `countActions` returns the number of stored actions.
- `isEmpty` reports whether any actions are stored.

Undo uses the top stack entry for supported updates and discards it without copying after successful restoration.

### Run the history stack tests on Windows

Run these commands in PowerShell from the project folder. Create `backend\bin` first if it does not exist.

```powershell
g++ -std=c++17 -Wall -Wextra -pedantic -I "backend\include" "backend\src\HistoryStack.cpp" "tests\test_history_stack.cpp" -o "backend\bin\test_history_stack.exe"
.\backend\bin\test_history_stack.exe
```

## Incident binary search tree

`IncidentBST` stores positive integer incident IDs. `IncidentList` stores the full records. The root points to the first node. For any node, the left subtree contains smaller IDs and the right subtree contains larger IDs. Insertion follows those comparisons until it finds an empty link. Search follows the same path until it finds the ID or reaches an empty link.

Deleting a leaf clears its link. Deleting a node with one child puts that child in its place. A node with two children takes the smallest ID from its right subtree, then removes the original node for that replacement ID. The same link updates work at the root. The destructor deletes children before their parent, and copying is disabled.

- `insertIncidentId` inserts an ID and returns `false` for duplicates or nonpositive IDs.
- `searchIncidentId` reports whether an ID exists.
- `deleteIncidentId` removes an ID and returns `false` when it is absent.
- `displayInorder`, `displayPreorder`, and `displayPostorder` write one ID per line. They visit left–node–right (ascending), node–left–right, and left–right–node respectively. Empty traversals write nothing.
- `countNodes` returns the total, and `isEmpty` checks whether the root is null.

### Run the incident BST tests on Windows

Run these commands in PowerShell from the project folder. Create `backend\bin` first if it does not exist.

```powershell
g++ -std=c++17 -Wall -Wextra -pedantic -I "backend\include" "backend\src\IncidentBST.cpp" "tests\test_incident_bst.cpp" -o "backend\bin\test_incident_bst.exe"
.\backend\bin\test_incident_bst.exe
```

## Network graph

Each vertex stores a positive simulated device ID and a linked list of its direct neighbors. An undirected edge connects two distinct devices and adds one neighbor entry at each end. Full device records remain in the Device List.

- `addDevice` and `removeDevice` manage vertices. Removing a vertex also removes every edge attached to it.
- `addConnection` and `removeConnection` manage both sides of an edge. Adding requires two existing, distinct devices with no direct edge between them.
- `deviceExists`, `areConnected`, and `countDevices` report vertex membership, direct connections, and the number of vertices.
- `displayConnections` writes one line per vertex in reverse order of addition. `displayConnectedDevices` writes only the selected vertex's line and returns `false` if that vertex is absent. Each line starts with the device ID and a colon, followed by its neighbors in reverse order of connection. An isolated vertex has no IDs after the colon. An empty graph writes no lines.

### Run the network graph tests on Windows

Run these commands in PowerShell from the project folder. Create `backend\bin` first if it does not exist.

```powershell
g++ -std=c++17 -Wall -Wextra -pedantic -I "backend\include" "backend\src\NetworkGraph.cpp" "tests\test_network_graph.cpp" -o "backend\bin\test_network_graph.exe"
.\backend\bin\test_network_graph.exe
```

## Device management integration

`DeviceManager` keeps complete records in `DeviceList` and uses `NetworkGraph` for device IDs and direct connections. Add registers the graph vertex first and rolls it back if the record cannot be added. Delete checks that the vertex exists, removes the record, then removes the vertex and its edges without allocating memory. Updates use the supplied ID to locate the existing record and change only its name, type, IP address, and status.

Use `displayDevices`, `searchDevice`, and `countDevices` for records. Use `addConnection`, `removeConnection`, and `displayConnectedDevices` for direct connections. Neighbor display uses the graph's ID-only format and ordering.

When devices are shared with Incident Management, use the coordinated deletion method described below.

### Run the device management integration tests on Windows

Run these commands in PowerShell from the project folder. Create `backend\bin` first if it does not exist.

```powershell
g++ -std=c++17 -Wall -Wextra -pedantic -I backend/include backend/src/DeviceManager.cpp backend/src/DeviceList.cpp backend/src/NetworkGraph.cpp tests/test_device_manager.cpp -o backend/bin/test_device_manager.exe
.\backend\bin\test_device_manager.exe
```

## Incident management integration

`IncidentList` is a singly linked list that owns full incident records. It appends unique positive IDs in insertion order and supports searching, updating, deleting, displaying, counting, and checking whether the list is empty.

`IncidentManager` holds an `IncidentList` and an `IncidentBST`. It uses a shared `DeviceManager` to validate affected devices before adding or updating records. Adding indexes the ID first and rolls it back if the list insert fails. Deleting removes the record and its ID. Updating preserves the ID and the tree's shape. The manager provides record search and display alongside BST search and all three traversal orders.

The future application coordinator should create one shared `DeviceManager` and one `IncidentManager` that uses it, with the device manager outliving the incident manager. Route application device deletions through `IncidentManager::deleteUnreferencedDevice`. This method refuses deletion while any incident in that manager references the device. Direct calls to `DeviceManager::deleteDevice` bypass the incident check, so the rule only applies to the coordinated path until the application is wired up.

### Run the incident tests on Windows

Run these commands in PowerShell from the project folder. Create `backend\bin` first if it does not exist.

```powershell
g++ -std=c++17 -Wall -Wextra -pedantic -I backend/include backend/src/IncidentList.cpp tests/test_incident_list.cpp -o backend/bin/test_incident_list.exe
.\backend\bin\test_incident_list.exe
g++ -std=c++17 -Wall -Wextra -pedantic -I backend/include backend/src/IncidentManager.cpp backend/src/IncidentList.cpp backend/src/IncidentBST.cpp backend/src/DeviceManager.cpp backend/src/DeviceList.cpp backend/src/NetworkGraph.cpp tests/test_incident_manager.cpp -o backend/bin/test_incident_manager.exe
.\backend\bin\test_incident_manager.exe
```

## Alert management integration

`AlertManager` uses the shared `DeviceManager` to validate the affected device in `addAlert`. The device manager must outlive the alert manager. `AlertQueue` owns the pending alerts, rejects invalid or duplicate pending IDs, and maintains FIFO order. `viewPendingAlerts` displays the queue, `peekNextAlert` reads the oldest alert, and `processNextAlert` removes and returns it. `countPendingAlerts` and `hasPendingAlerts` report queue state.

Validation happens at registration. If a device is later deleted, its pending alerts retain the recorded device ID and can still be viewed and processed in FIFO order. During application integration, surface the missing device when displaying or processing such alerts. Device deletion continues to follow the existing incident rule.

### Run the alert management integration tests on Windows

Run these commands in PowerShell from the project folder. Create `backend\bin` first if it does not exist.

```powershell
g++ -std=c++17 -Wall -Wextra -pedantic -I backend/include backend/src/AlertManager.cpp backend/src/AlertQueue.cpp backend/src/DeviceManager.cpp backend/src/DeviceList.cpp backend/src/NetworkGraph.cpp tests/test_alert_manager.cpp -o backend/bin/test_alert_manager.exe
.\backend\bin\test_alert_manager.exe
```

## Investigation history integration

`InvestigationManager` uses one shared `DeviceManager`, `IncidentManager`, and `AlertManager`. Construct the incident and alert managers with that same device manager, and keep all three alive for the lifetime of the coordinator. The coordinator owns the single `HistoryStack` used by its operations.

The coordinator records device and incident additions, updates, and deletions, alert additions and processing, and network connection additions and removals. Device deletion uses the incident reference guard. When the underlying operation succeeds, the coordinator pushes an action with the next positive ID onto the stack. The newest action is at the top. Viewing or peeking reads history without removing entries. Route mutations through the coordinator to record them. Direct manager calls remain available and do not record history.

Mutation methods return `Rejected` if the underlying operation refuses the request, or `Recorded` if both stages succeed. If the operation succeeds but history allocation fails or action IDs are exhausted, they return `SucceededWithoutHistory`. The underlying change stays in effect. Callers should report the missing entry and avoid retrying the completed mutation. For alert processing, the returned alert is still available in the output parameter. A history gap disables undo for the rest of that coordinator's lifetime. History can still be viewed and new actions can still be recorded.

`undoLastAction` supports device and incident updates. It stores complete before and after records on the history entry. Both snapshots are prepared before the mutation, so an allocation error during preparation propagates without changing the record. Undo checks only the newest entry and compares the current record with its expected after state. It restores through the existing manager and removes the entry only on success. All refusals leave history intact. The field comparison detects differing records. An external change that leaves identical fields, including deletion and recreation with an identical ID and values, is indistinguishable, so route mutations through the coordinator.

The Undo Integration suite injects allocation failures during snapshot preparation and history recording. Action ID exhaustion is guarded in code and is not exercised by the suite.

### Run the investigation history integration tests on Windows

Run these commands in PowerShell from the project folder. Create `backend\bin` first if it does not exist.

```powershell
g++ -std=c++17 -Wall -Wextra -pedantic -I backend/include backend/src/InvestigationManager.cpp backend/src/HistoryStack.cpp backend/src/DeviceManager.cpp backend/src/DeviceList.cpp backend/src/NetworkGraph.cpp backend/src/IncidentManager.cpp backend/src/IncidentList.cpp backend/src/IncidentBST.cpp backend/src/AlertManager.cpp backend/src/AlertQueue.cpp tests/test_investigation_manager.cpp -o backend/bin/test_investigation_manager.exe
.\backend\bin\test_investigation_manager.exe
```

For Undo Integration, use the same compile command with `tests/test_undo.cpp` and `-o backend/bin/test_undo.exe`, then run `.\backend\bin\test_undo.exe`.

## CyberTrace application backend

`CyberTraceApp` is the public C++ interface for device, incident, alert, network, and investigation operations. It constructs a single `DeviceManager` first, then shares it with `IncidentManager` and `AlertManager`. It constructs `InvestigationManager` last with references to those three managers. The managers are private and destroyed in reverse order, so the references remain valid.

Mutations go through `InvestigationManager` to record history and enforce the incident reference guard for device deletion. The application returns the existing mutation and Undo results, including `SucceededWithoutHistory` and `IncompleteHistory`. A caller should report a completed mutation with missing history without retrying it. FIFO alert processing, BST traversal, direct connection queries, and read-only history operations use the existing managers.

Pending alerts keep their original device ID after deletion. Record lookups return copies, and collections can be displayed through an output stream or retrieved as structured snapshots.

The GUI in `gui/main.cpp` is the application entry point that uses `CyberTraceApp`. `build.bat` links it with the coordinator, every implementation file and raylib.

### Run the CyberTrace application integration tests on Windows

Run these commands from the project folder in PowerShell. Create `backend\bin` first if it does not exist.

```powershell
g++ -std=c++17 -Wall -Wextra -pedantic -I backend/include `
  backend/src/CyberTraceApp.cpp backend/src/InvestigationManager.cpp backend/src/HistoryStack.cpp `
  backend/src/DeviceManager.cpp backend/src/DeviceList.cpp backend/src/NetworkGraph.cpp `
  backend/src/IncidentManager.cpp backend/src/IncidentList.cpp backend/src/IncidentBST.cpp `
  backend/src/AlertManager.cpp backend/src/AlertQueue.cpp `
  tests/test_cybertrace_app.cpp -o backend/bin/test_cybertrace_app.exe
.\backend\bin\test_cybertrace_app.exe
```

## Structured read-only views

The public `CyberTraceApp` methods below return independent snapshots from the existing data structures. Collection snapshots use `std::vector` for return values only. Editing a returned vector or record cannot change the backend.

- `getDevices()` and `getIncidents()` return records in insertion order.
- `getPendingAlerts()` returns pending alerts in FIFO order without processing them.
- `getHistory()` returns newest-first summaries with action ID, action type, entity type, record ID, and description. The summary snapshots omit Undo payloads.
- `getConnectedDeviceIds(id)` returns direct neighbors in reverse connection order. A missing or isolated device returns an empty vector. Use `deviceExists(id)` to distinguish them or to check `deviceExists(alert.deviceId)` for an alert.
- `getIncidentIdsInorder()`, `getIncidentIdsPreorder()`, and `getIncidentIdsPostorder()` return IDs in BST traversal order.
- `getDashboardCounts()` returns counts for devices, incidents, pending alerts, and undirected connections. Each connection counts once.

To run the Read-Only Views Integration suite on Windows, use the application integration compile command above with `tests/test_read_only_views.cpp` and `-o backend/bin/test_read_only_views.exe`. Then run `.\backend\bin\test_read_only_views.exe`.

## Run tests with GitHub Actions

Once this project is in an approved private GitHub repository, the [C++ tests workflow](.github/workflows/cpp-tests.yml) runs on pushes and pull requests. To start it manually once the workflow is on the default branch, open **Actions**, select **C++ tests**, and choose **Run workflow**.

Each suite runs in its own Ubuntu 24.04 job. G++ compiles the six data structure suites and seven integration suites with C++17 and `-Wall -Wextra -pedantic`. Open a job's **Compile and run tests** log to see its PASS/FAIL output. A compiler error or a nonzero test exit code fails that job and the workflow. The jobs finish independently so each suite's results stay visible.

For Windows development, use the existing commands above. The hosted workflow builds its own executables from source.
