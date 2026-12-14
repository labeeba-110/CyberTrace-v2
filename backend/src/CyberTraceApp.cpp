#include "CyberTraceApp.h"

std::vector<Device> CyberTraceApp::getDevices() const
{
    return devices.getDevices();
}

std::vector<Incident> CyberTraceApp::getIncidents() const
{
    return incidents.getIncidents();
}

std::vector<Alert> CyberTraceApp::getPendingAlerts() const
{
    return alerts.getPendingAlerts();
}

std::vector<InvestigationActionSummary> CyberTraceApp::getHistory() const
{
    return investigation.getHistory();
}

std::vector<int> CyberTraceApp::getConnectedDeviceIds(int id) const
{
    return devices.getConnectedDeviceIds(id);
}

std::vector<int> CyberTraceApp::getIncidentIdsInorder() const
{
    return incidents.getIncidentIdsInorder();
}

std::vector<int> CyberTraceApp::getIncidentIdsPreorder() const
{
    return incidents.getIncidentIdsPreorder();
}

std::vector<int> CyberTraceApp::getIncidentIdsPostorder() const
{
    return incidents.getIncidentIdsPostorder();
}

bool CyberTraceApp::deviceExists(int id) const
{
    return devices.deviceExists(id);
}

DashboardCounts CyberTraceApp::getDashboardCounts() const
{
    return {countDevices(), countIncidents(), countPendingAlerts(), devices.countConnections()};
}

CyberTraceApp::CyberTraceApp()
    : incidents(devices), alerts(devices), investigation(devices, incidents, alerts)
{
}

CyberTraceApp::Result CyberTraceApp::addDevice(const Device& device)
{
    return investigation.addDevice(device);
}

bool CyberTraceApp::searchDevice(int id, Device& result) const
{
    return devices.searchDevice(id, result);
}

CyberTraceApp::Result CyberTraceApp::updateDevice(const Device& device)
{
    return investigation.updateDevice(device);
}

CyberTraceApp::Result CyberTraceApp::deleteDevice(int id)
{
    return investigation.deleteDevice(id);
}

void CyberTraceApp::displayDevices(std::ostream& output) const
{
    devices.displayDevices(output);
}

std::size_t CyberTraceApp::countDevices() const
{
    return devices.countDevices();
}

CyberTraceApp::Result CyberTraceApp::addIncident(const Incident& incident)
{
    return investigation.addIncident(incident);
}

bool CyberTraceApp::searchIncident(int id, Incident& result) const
{
    return incidents.searchIncident(id, result);
}

CyberTraceApp::Result CyberTraceApp::updateIncident(const Incident& incident)
{
    return investigation.updateIncident(incident);
}

CyberTraceApp::Result CyberTraceApp::deleteIncident(int id)
{
    return investigation.deleteIncident(id);
}

void CyberTraceApp::displayIncidents(std::ostream& output) const
{
    incidents.displayIncidents(output);
}

std::size_t CyberTraceApp::countIncidents() const
{
    return incidents.countIncidents();
}

bool CyberTraceApp::searchIncidentId(int id) const
{
    return incidents.searchIncidentId(id);
}

void CyberTraceApp::displayInorder(std::ostream& output) const
{
    incidents.displayInorder(output);
}

void CyberTraceApp::displayPreorder(std::ostream& output) const
{
    incidents.displayPreorder(output);
}

void CyberTraceApp::displayPostorder(std::ostream& output) const
{
    incidents.displayPostorder(output);
}

CyberTraceApp::Result CyberTraceApp::addAlert(const Alert& alert)
{
    return investigation.addAlert(alert);
}

void CyberTraceApp::viewPendingAlerts(std::ostream& output) const
{
    alerts.viewPendingAlerts(output);
}

bool CyberTraceApp::peekNextAlert(Alert& result) const
{
    return alerts.peekNextAlert(result);
}

CyberTraceApp::Result CyberTraceApp::processNextAlert(Alert& result)
{
    return investigation.processNextAlert(result);
}

std::size_t CyberTraceApp::countPendingAlerts() const
{
    return alerts.countPendingAlerts();
}

void CyberTraceApp::viewHistory(std::ostream& output) const
{
    investigation.viewHistory(output);
}

bool CyberTraceApp::peekLatestAction(InvestigationAction& result) const
{
    return investigation.peekLatestAction(result);
}

std::size_t CyberTraceApp::countActions() const
{
    return investigation.countActions();
}

CyberTraceApp::UndoResult CyberTraceApp::undoLastAction()
{
    return investigation.undoLastAction();
}

CyberTraceApp::Result CyberTraceApp::addConnection(int firstId, int secondId)
{
    return investigation.addConnection(firstId, secondId);
}

CyberTraceApp::Result CyberTraceApp::removeConnection(int firstId, int secondId)
{
    return investigation.removeConnection(firstId, secondId);
}

bool CyberTraceApp::displayConnectedDevices(int id, std::ostream& output) const
{
    return devices.displayConnectedDevices(id, output);
}

bool CyberTraceApp::areConnected(int firstId, int secondId) const
{
    return devices.areConnected(firstId, secondId);
}
