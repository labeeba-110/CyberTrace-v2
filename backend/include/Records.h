#ifndef RECORDS_H
#define RECORDS_H

#include <string>
#include <variant>

struct Device
{
    int id = 0;
    std::string name;
    std::string type;
    std::string ipAddress;
    std::string status;
};

struct Alert
{
    int id = 0;
    int deviceId = 0;
    std::string description;
    std::string severity;
};

struct Incident
{
    int id = 0;
    int affectedDeviceId = 0;
    std::string type;
    std::string severity;
    std::string description;
    std::string status;
};

struct DeviceUpdateSnapshot
{
    Device before;
    Device after;
};

struct IncidentUpdateSnapshot
{
    Incident before;
    Incident after;
};

using UndoSnapshot = std::variant<std::monostate, DeviceUpdateSnapshot, IncidentUpdateSnapshot>;

struct InvestigationAction
{
    int actionId = 0;
    std::string actionType;
    std::string entityType;
    int recordId = 0;
    std::string description;
    UndoSnapshot undoSnapshot{};
};

struct InvestigationActionSummary
{
    int actionId;
    std::string actionType;
    std::string entityType;
    int recordId;
    std::string description;
};

#endif
