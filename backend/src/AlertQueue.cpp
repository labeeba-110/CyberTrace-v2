#include "AlertQueue.h"

#include <ostream>

std::vector<Alert> AlertQueue::getPendingAlerts() const
{
    std::vector<Alert> result;
    result.reserve(pendingCount);
    for (const Node* node = front; node != nullptr; node = node->next)
    {
        result.push_back(node->alert);
    }
    return result;
}

AlertQueue::~AlertQueue()
{
    while (front != nullptr)
    {
        Node* first = front;
        front = front->next;
        delete first;
    }
}

bool AlertQueue::enqueueAlert(const Alert& alert)
{
    if (alert.id <= 0)
    {
        return false;
    }

    for (const Node* current = front; current != nullptr; current = current->next)
    {
        if (current->alert.id == alert.id)
        {
            return false;
        }
    }

    Node* newNode = new Node{alert, nullptr};
    if (rear == nullptr)
    {
        front = newNode;
    }
    else
    {
        rear->next = newNode;
    }
    rear = newNode;
    ++pendingCount;
    return true;
}

bool AlertQueue::processAlert(Alert& result)
{
    if (!peekAlert(result))
    {
        return false;
    }

    Node* first = front;
    front = front->next;
    if (front == nullptr)
    {
        rear = nullptr;
    }
    delete first;
    --pendingCount;
    return true;
}

bool AlertQueue::peekAlert(Alert& result) const
{
    if (front == nullptr)
    {
        return false;
    }

    result = front->alert;
    return true;
}

void AlertQueue::displayPendingAlerts(std::ostream& output) const
{
    if (isEmpty())
    {
        output << "No pending alerts.\n";
        return;
    }

    for (const Node* current = front; current != nullptr; current = current->next)
    {
        const Alert& alert = current->alert;
        output << "ID: " << alert.id << ", Device ID: " << alert.deviceId
               << ", Description: " << alert.description
               << ", Severity: " << alert.severity << '\n';
    }
}

std::size_t AlertQueue::countAlerts() const
{
    return pendingCount;
}

bool AlertQueue::isEmpty() const
{
    return front == nullptr;
}
