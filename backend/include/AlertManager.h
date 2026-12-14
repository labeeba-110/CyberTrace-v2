#ifndef ALERT_MANAGER_H
#define ALERT_MANAGER_H

#include "AlertQueue.h"

#include <vector>

class DeviceManager;

class AlertManager
{
public:
    // The shared DeviceManager must outlive this manager.
    explicit AlertManager(DeviceManager& devices);

    bool addAlert(const Alert& alert);
    void viewPendingAlerts(std::ostream& output) const;
    bool peekNextAlert(Alert& result) const;
    bool processNextAlert(Alert& result);
    std::size_t countPendingAlerts() const;
    bool hasPendingAlerts() const;

    std::vector<Alert> getPendingAlerts() const;

private:
    const DeviceManager& devices;
    AlertQueue pending;
};

#endif
