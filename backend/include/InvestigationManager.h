#ifndef INVESTIGATION_MANAGER_H
#define INVESTIGATION_MANAGER_H

#include "HistoryStack.h"

#include <vector>

class DeviceManager;
class IncidentManager;
class AlertManager;

class InvestigationManager
{
public:
    enum class Result
    {
        Rejected,
        Recorded,
        SucceededWithoutHistory
    };

    enum class UndoResult
    {
        Undone,
        EmptyHistory,
        UnsupportedAction,
        RecordMissing,
        RecordChanged,
        RestoreFailed,
        IncompleteHistory
    };

    // These managers must outlive this coordinator and share the same DeviceManager.
    InvestigationManager(DeviceManager& devices, IncidentManager& incidents, AlertManager& alerts);

    Result addDevice(const Device& device);
    Result updateDevice(const Device& device);
    Result deleteDevice(int id);
    Result addIncident(const Incident& incident);
    Result updateIncident(const Incident& incident);
    Result deleteIncident(int id);
    Result addAlert(const Alert& alert);
    Result processNextAlert(Alert& result);
    Result addConnection(int firstId, int secondId);
    Result removeConnection(int firstId, int secondId);
    UndoResult undoLastAction();

    void viewHistory(std::ostream& output) const;
    bool peekLatestAction(InvestigationAction& result) const;
    std::size_t countActions() const;
    bool isHistoryEmpty() const;

    std::vector<InvestigationActionSummary> getHistory() const;

private:
    DeviceManager& devices;
    IncidentManager& incidents;
    AlertManager& alerts;
    HistoryStack history;
    int lastActionId = 0;
    bool historyIncomplete = false;

    Result recordAction(bool succeeded, const char* entity, int id, const char* action,
                        int secondDeviceId = 0, UndoSnapshot snapshot = {});
    UndoResult restoreDevice(const DeviceUpdateSnapshot& snapshot);
    UndoResult restoreIncident(const IncidentUpdateSnapshot& snapshot);
};

#endif
