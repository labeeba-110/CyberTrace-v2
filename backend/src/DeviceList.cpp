#include "DeviceList.h"

#include <ostream>
#include <utility>

std::vector<Device> DeviceList::getDevices() const
{
    std::vector<Device> result;
    for (const Node* node = head; node != nullptr; node = node->next)
    {
        result.push_back(node->device);
    }
    return result;
}

DeviceList::~DeviceList()
{
    while (head != nullptr)
    {
        Node* first = head;
        head = head->next;
        delete first;
    }
}

bool DeviceList::addDevice(const Device& device)
{
    if (device.id <= 0)
    {
        return false;
    }

    Node* last = nullptr;
    for (Node* current = head; current != nullptr; current = current->next)
    {
        if (current->device.id == device.id)
        {
            return false;
        }
        last = current;
    }

    Node* newNode = new Node{device, nullptr};
    if (last == nullptr)
    {
        head = newNode;
    }
    else
    {
        last->next = newNode;
    }
    return true;
}

void DeviceList::displayDevices(std::ostream& output) const
{
    if (head == nullptr)
    {
        output << "No devices found.\n";
        return;
    }

    for (const Node* current = head; current != nullptr; current = current->next)
    {
        const Device& device = current->device;
        output << "ID: " << device.id << ", Name: " << device.name
               << ", Type: " << device.type << ", IP address: " << device.ipAddress
               << ", Status: " << device.status << '\n';
    }
}

bool DeviceList::searchDevice(int id, Device& result) const
{
    for (const Node* current = head; current != nullptr; current = current->next)
    {
        if (current->device.id == id)
        {
            result = current->device;
            return true;
        }
    }
    return false;
}

bool DeviceList::updateDevice(const Device& device)
{
    for (Node* current = head; current != nullptr; current = current->next)
    {
        if (current->device.id == device.id)
        {
            // Copy first so an allocation failure leaves the stored record intact.
            Device replacement = device;
            current->device = std::move(replacement);
            return true;
        }
    }
    return false;
}

bool DeviceList::deleteDevice(int id)
{
    Node* previous = nullptr;
    Node* current = head;
    while (current != nullptr && current->device.id != id)
    {
        previous = current;
        current = current->next;
    }

    if (current == nullptr)
    {
        return false;
    }

    if (previous == nullptr)
    {
        head = current->next;
    }
    else
    {
        previous->next = current->next;
    }
    delete current;
    return true;
}

std::size_t DeviceList::countDevices() const
{
    std::size_t count = 0;
    for (const Node* current = head; current != nullptr; current = current->next)
    {
        ++count;
    }
    return count;
}
