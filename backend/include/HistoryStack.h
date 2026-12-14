#ifndef HISTORY_STACK_H
#define HISTORY_STACK_H

#include "Records.h"

#include <cstddef>
#include <iosfwd>
#include <vector>

class HistoryStack
{
public:
    HistoryStack() = default;
    ~HistoryStack();

    // Each stack owns its nodes.
    HistoryStack(const HistoryStack&) = delete;
    HistoryStack& operator=(const HistoryStack&) = delete;

    void pushAction(const InvestigationAction& action);
    bool popAction(InvestigationAction& result);
    bool discardTopAction() noexcept;
    bool peekAction(InvestigationAction& result) const;
    void displayHistory(std::ostream& output) const;
    std::size_t countActions() const;
    bool isEmpty() const;

    std::vector<InvestigationActionSummary> getHistory() const;

private:
    struct Node
    {
        InvestigationAction action;
        Node* next;
    };

    Node* top = nullptr;
    std::size_t actionCount = 0;
};

#endif
