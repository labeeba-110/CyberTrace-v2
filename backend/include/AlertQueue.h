#ifndef ALERT_QUEUE_H
#define ALERT_QUEUE_H

#include "Records.h"

#include <cstddef>
#include <iosfwd>
#include <vector>

class AlertQueue
{
public:
    AlertQueue() = default;
    ~AlertQueue();

    // The queue owns its nodes. Copying would share their addresses.
    AlertQueue(const AlertQueue&) = delete;
    AlertQueue& operator=(const AlertQueue&) = delete;

    bool enqueueAlert(const Alert& alert);
    bool processAlert(Alert& result);
    bool peekAlert(Alert& result) const;
    void displayPendingAlerts(std::ostream& output) const;
    std::size_t countAlerts() const;
    bool isEmpty() const;

    std::vector<Alert> getPendingAlerts() const;

private:
    struct Node
    {
        Alert alert;
        Node* next;
    };

    Node* front = nullptr;
    Node* rear = nullptr;
    std::size_t pendingCount = 0;
};

#endif
