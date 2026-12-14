#include "HistoryStack.h"

#include <ostream>

std::vector<InvestigationActionSummary> HistoryStack::getHistory() const
{
    std::vector<InvestigationActionSummary> result;
    result.reserve(actionCount);
    for (const Node* node = top; node != nullptr; node = node->next)
    {
        const InvestigationAction& action = node->action;
        result.push_back({action.actionId, action.actionType, action.entityType,
                          action.recordId, action.description});
    }
    return result;
}

HistoryStack::~HistoryStack()
{
    while (top != nullptr)
    {
        Node* oldTop = top;
        top = top->next;
        delete oldTop;
    }
}

void HistoryStack::pushAction(const InvestigationAction& action)
{
    top = new Node{action, top};
    ++actionCount;
}

bool HistoryStack::popAction(InvestigationAction& result)
{
    return peekAction(result) && discardTopAction();
}

bool HistoryStack::discardTopAction() noexcept
{
    if (isEmpty())
    {
        return false;
    }

    Node* oldTop = top;
    top = top->next;
    delete oldTop;
    --actionCount;
    return true;
}

bool HistoryStack::peekAction(InvestigationAction& result) const
{
    if (isEmpty())
    {
        return false;
    }

    result = top->action;
    return true;
}

void HistoryStack::displayHistory(std::ostream& output) const
{
    if (isEmpty())
    {
        output << "No investigation actions.\n";
        return;
    }

    for (const Node* current = top; current != nullptr; current = current->next)
    {
        const InvestigationAction& action = current->action;
        output << "Action ID: " << action.actionId << ", Action: " << action.actionType
               << ", Entity: " << action.entityType << ", Record ID: " << action.recordId
               << ", Description: " << action.description << '\n';
    }
}

std::size_t HistoryStack::countActions() const
{
    return actionCount;
}

bool HistoryStack::isEmpty() const
{
    return top == nullptr;
}
