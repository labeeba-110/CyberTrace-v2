#include "HistoryStack.h"

#include <iostream>
#include <sstream>
#include <type_traits>

static_assert(!std::is_copy_constructible_v<HistoryStack>);
static_assert(!std::is_copy_assignable_v<HistoryStack>);

int main()
{
    int passed = 0;
    int failed = 0;
    const auto check = [&](bool success, const char* description)
    {
        if (success)
        {
            ++passed;
            std::cout << "PASS - ";
        }
        else
        {
            ++failed;
            std::cout << "FAIL - ";
        }
        std::cout << description << '\n';
    };

    const InvestigationAction first{10, "Add", "Device", 42, "Recorded a router"};
    const InvestigationAction second{20, "Update", "Device", 42, "Changed its status"};
    const InvestigationAction third{30, "Review", "Alert", 7, "Reviewed the alert"};
    HistoryStack history;
    InvestigationAction result = first;

    check(history.isEmpty() && history.countActions() == 0, "Start empty");
    check(!history.popAction(result) && result.actionId == first.actionId,
          "Pop an empty stack safely");
    check(!history.peekAction(result) && result.actionId == first.actionId,
          "Peek at an empty stack safely");
    std::ostringstream emptyOutput;
    history.displayHistory(emptyOutput);
    check(emptyOutput.str() == "No investigation actions.\n", "Display empty history");

    history.pushAction(first);
    check(!history.isEmpty() && history.peekAction(result) &&
              result.actionId == first.actionId,
          "Push one action");
    history.pushAction(second);
    history.pushAction(third);
    check(history.peekAction(result) && result.actionId == third.actionId,
          "Push multiple actions");
    check(history.countActions() == 3, "Count three actions");
    check(history.peekAction(result) && result.actionId == third.actionId &&
              history.peekAction(result) && result.actionId == third.actionId &&
              history.countActions() == 3,
          "Peek without removing the newest action");

    std::ostringstream output;
    history.displayHistory(output);
    check(output.str() ==
              "Action ID: 30, Action: Review, Entity: Alert, Record ID: 7, Description: Reviewed the alert\n"
              "Action ID: 20, Action: Update, Entity: Device, Record ID: 42, Description: Changed its status\n"
              "Action ID: 10, Action: Add, Entity: Device, Record ID: 42, Description: Recorded a router\n" &&
              history.countActions() == 3,
          "Display all actions from newest to oldest");

    check(history.popAction(result) && result.actionId == third.actionId &&
              result.actionType == third.actionType && result.entityType == third.entityType &&
              result.recordId == third.recordId && result.description == third.description,
          "Pop the newest action and return every field");
    check(history.countActions() == 2, "Update the count after popping");
    history.pushAction(third);
    check(history.countActions() == 3 && history.popAction(result) &&
              result.actionId == third.actionId,
          "Push after popping");
    check(history.popAction(result) && result.actionId == second.actionId &&
              result.recordId == second.recordId && history.popAction(result) &&
              result.actionId == first.actionId && result.recordId == first.recordId,
          "Pop in LIFO order and retain repeated actions on a record");
    check(history.isEmpty() && history.countActions() == 0 && !history.popAction(result),
          "Pop until completely empty");
    history.pushAction(first);
    check(history.countActions() == 1 && history.popAction(result) &&
              result.actionId == first.actionId && history.isEmpty(),
          "Reuse the stack after emptying it");

    bool hadPendingActions;
    {
        HistoryStack scopedHistory;
        scopedHistory.pushAction(first);
        scopedHistory.pushAction(second);
        hadPendingActions = scopedHistory.countActions() == 2;
        // Scope exit invokes the destructor with nodes still linked.
    }
    check(hadPendingActions, "Exercise destruction of a nonempty stack");

    std::cout << '\n' << passed << " passed, " << failed << " failed.\n";
    return failed == 0 ? 0 : 1;
}
