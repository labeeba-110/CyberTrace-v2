#ifndef CYBER_TRACE_APP_H
#define CYBER_TRACE_APP_H

#include "AlertManager.h"
#include "DeviceManager.h"
#include "IncidentManager.h"
#include "InvestigationManager.h"

#include <vector>

struct DashboardCounts
{
    std::size_t devices;
    std::size_t incidents;
    std::size_t pendingAlerts;
    std::size_t connections;
};

class CyberTraceApp
{
public:
    using Result = InvestigationManager::Result;
    using UndoResult = InvestigationManager::UndoResult;

    CyberTraceApp();
    CyberTraceApp(const CyberTraceApp&) = delete;
    CyberTraceApp& operator=(const CyberTraceApp&) = delete;

    Result addDevice(const Device& device);
    bool searchDevice(int id, Device& result) const;
    Result updateDevice(const Device& device);
    Result deleteDevice(int id);
    void displayDevices(std::ostream& output) const;
    std::size_t countDevices() const;

    Result addIncident(const Incident& incident);
    bool searchIncident(int id, Incident& result) const;
    Result updateIncident(const Incident& incident);
    Result deleteIncident(int id);
    void displayIncidents(std::ostream& output) const;
    std::size_t countIncidents() const;
    bool searchIncidentId(int id) const;
    void displayInorder(std::ostream& output) const;
    void displayPreorder(std::ostream& output) const;
    void displayPostorder(std::ostream& output) const;

    Result addAlert(const Alert& alert);
    void viewPendingAlerts(std::ostream& output) const;
    bool peekNextAlert(Alert& result) const;
    Result processNextAlert(Alert& result);
    std::size_t countPendingAlerts() const;

    void viewHistory(std::ostream& output) const;
    bool peekLatestAction(InvestigationAction& result) const;
    std::size_t countActions() const;
    UndoResult undoLastAction();

    Result addConnection(int firstId, int secondId);
    Result removeConnection(int firstId, int secondId);
    bool displayConnectedDevices(int id, std::ostream& output) const;
    bool areConnected(int firstId, int secondId) const;

    std::vector<Device> getDevices() const;
    std::vector<Incident> getIncidents() const;
    std::vector<Alert> getPendingAlerts() const;
    std::vector<InvestigationActionSummary> getHistory() const;
    std::vector<int> getConnectedDeviceIds(int id) const;
    std::vector<int> getIncidentIdsInorder() const;
    std::vector<int> getIncidentIdsPreorder() const;
    std::vector<int> getIncidentIdsPostorder() const;
    bool deviceExists(int id) const;
    DashboardCounts getDashboardCounts() const;

private:
    // Declare the shared device manager before the managers that borrow it.
    DeviceManager devices;
    IncidentManager incidents;
    AlertManager alerts;
    InvestigationManager investigation;
};

#endif
