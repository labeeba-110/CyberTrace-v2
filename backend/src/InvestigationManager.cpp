#include "InvestigationManager.h"

#include "AlertManager.h"
#include "DeviceManager.h"
#include "IncidentManager.h"

#include <limits>
#include <new>
#include <utility>

std::vector<InvestigationActionSummary> InvestigationManager::getHistory() const
{
    return history.getHistory();
}

InvestigationManager::InvestigationManager(DeviceManager& devices, IncidentManager& incidents,
                                           AlertManager& alerts)
    : devices(devices), incidents(incidents), alerts(alerts)
{
}

InvestigationManager::Result InvestigationManager::addDevice(const Device& device)
{
    return recordAction(devices.addDevice(device), "Device", device.id, "added");
}

InvestigationManager::Result InvestigationManager::updateDevice(const Device& device)
{
    DeviceUpdateSnapshot snapshot;
    if (!devices.searchDevice(device.id, snapshot.before))
    {
        return Result::Rejected;
    }
    snapshot.after = device;
    UndoSnapshot undoSnapshot = std::move(snapshot);
    const bool updated = devices.updateDevice(device);
    return recordAction(updated, "Device", device.id, "updated", 0, std::move(undoSnapshot));
}

InvestigationManager::Result InvestigationManager::deleteDevice(int id)
{
    return recordAction(incidents.deleteUnreferencedDevice(id), "Device", id, "deleted");
}

InvestigationManager::Result InvestigationManager::addIncident(const Incident& incident)
{
    return recordAction(incidents.addIncident(incident), "Incident", incident.id, "created");
}

InvestigationManager::Result InvestigationManager::updateIncident(const Incident& incident)
{
    IncidentUpdateSnapshot snapshot;
    if (!incidents.searchIncident(incident.id, snapshot.before))
    {
        return Result::Rejected;
    }
    snapshot.after = incident;
    UndoSnapshot undoSnapshot = std::move(snapshot);
    const bool updated = incidents.updateIncident(incident);
    return recordAction(updated, "Incident", incident.id, "updated", 0, std::move(undoSnapshot));
}

InvestigationManager::Result InvestigationManager::deleteIncident(int id)
{
    return recordAction(incidents.deleteIncident(id), "Incident", id, "deleted");
}

InvestigationManager::Result InvestigationManager::addAlert(const Alert& alert)
{
    return recordAction(alerts.addAlert(alert), "Alert", alert.id, "added");
}

InvestigationManager::Result InvestigationManager::processNextAlert(Alert& result)
{
    if (!alerts.processNextAlert(result))
    {
        return Result::Rejected;
    }
    return recordAction(true, "Alert", result.id, "processed");
}

InvestigationManager::Result InvestigationManager::addConnection(int firstId, int secondId)
{
    return recordAction(devices.addConnection(firstId, secondId), "Connection", firstId,
                        "added", secondId);
}

InvestigationManager::Result InvestigationManager::removeConnection(int firstId, int secondId)
{
    return recordAction(devices.removeConnection(firstId, secondId), "Connection", firstId,
                        "removed", secondId);
}

InvestigationManager::Result InvestigationManager::recordAction(
    bool succeeded, const char* entity, int id, const char* action, int secondDeviceId,
    UndoSnapshot snapshot)
{
    if (!succeeded)
    {
        return Result::Rejected;
    }
    if (lastActionId == std::numeric_limits<int>::max())
    {
        historyIncomplete = true;
        return Result::SucceededWithoutHistory;
    }

    try
    {
        std::string description = entity;
        if (secondDeviceId != 0)
        {
            description += " between devices " + std::to_string(id) +
                           " and " + std::to_string(secondDeviceId);
        }
        else
        {
            description += " " + std::to_string(id);
        }
        description += " ";
        description += action;
        history.pushAction(InvestigationAction{lastActionId + 1, action, entity, id,
                                               std::move(description), std::move(snapshot)});
        ++lastActionId;
        return Result::Recorded;
    }
    catch (const std::bad_alloc&)
    {
        historyIncomplete = true;
        return Result::SucceededWithoutHistory;
    }
}

InvestigationManager::UndoResult InvestigationManager::undoLastAction()
{
    if (historyIncomplete)
    {
        return UndoResult::IncompleteHistory;
    }

    try
    {
        InvestigationAction latest;
        if (!history.peekAction(latest))
        {
            return UndoResult::EmptyHistory;
        }

        UndoResult result = UndoResult::UnsupportedAction;
        if (const auto* snapshot = std::get_if<DeviceUpdateSnapshot>(&latest.undoSnapshot))
        {
            result = restoreDevice(*snapshot);
        }
        else if (const auto* snapshot = std::get_if<IncidentUpdateSnapshot>(&latest.undoSnapshot))
        {
            result = restoreIncident(*snapshot);
        }

        if (result == UndoResult::Undone)
        {
            // Restoration has committed. Dropping the entry requires no copy or allocation.
            history.discardTopAction();
        }
        return result;
    }
    catch (const std::bad_alloc&)
    {
        return UndoResult::RestoreFailed;
    }
}

InvestigationManager::UndoResult InvestigationManager::restoreDevice(
    const DeviceUpdateSnapshot& snapshot)
{
    Device current;
    const Device& expected = snapshot.after;
    if (!devices.searchDevice(expected.id, current))
    {
        return UndoResult::RecordMissing;
    }
    if (current.name != expected.name || current.type != expected.type ||
        current.ipAddress != expected.ipAddress || current.status != expected.status)
    {
        return UndoResult::RecordChanged;
    }
    return devices.updateDevice(snapshot.before) ? UndoResult::Undone : UndoResult::RestoreFailed;
}

InvestigationManager::UndoResult InvestigationManager::restoreIncident(
    const IncidentUpdateSnapshot& snapshot)
{
    Incident current;
    const Incident& expected = snapshot.after;
    if (!incidents.searchIncident(expected.id, current))
    {
        return UndoResult::RecordMissing;
    }
    if (current.affectedDeviceId != expected.affectedDeviceId || current.type != expected.type ||
        current.severity != expected.severity || current.description != expected.description ||
        current.status != expected.status)
    {
        return UndoResult::RecordChanged;
    }
    return incidents.updateIncident(snapshot.before) ? UndoResult::Undone : UndoResult::RestoreFailed;
}

void InvestigationManager::viewHistory(std::ostream& output) const
{
    history.displayHistory(output);
}

bool InvestigationManager::peekLatestAction(InvestigationAction& result) const
{
    return history.peekAction(result);
}

std::size_t InvestigationManager::countActions() const
{
    return history.countActions();
}

bool InvestigationManager::isHistoryEmpty() const
{
    return history.isEmpty();
}
