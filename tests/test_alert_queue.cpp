#include "AlertQueue.h"

#include <iostream>
#include <sstream>
#include <type_traits>

static_assert(!std::is_copy_constructible_v<AlertQueue>);
static_assert(!std::is_copy_assignable_v<AlertQueue>);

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

    AlertQueue queue;
    const Alert first{30, 100, "Repeated login failures", "High"};
    const Alert second{10, 200, "New device observed", "Low"};
    const Alert third{20, 100, "Unexpected configuration change", "Medium"};
    Alert result = third;
    std::ostringstream emptyOutput;
    queue.displayPendingAlerts(emptyOutput);
    check(queue.isEmpty() && queue.countAlerts() == 0 &&
              !queue.peekAlert(result) && !queue.processAlert(result) &&
              result.id == third.id && emptyOutput.str() == "No pending alerts.\n",
          "Handle peek, process, count, and display on an empty queue");

    check(queue.enqueueAlert(first) && !queue.isEmpty() && queue.countAlerts() == 1,
          "Enqueue one alert");
    check(queue.enqueueAlert(second) && queue.enqueueAlert(third) &&
              queue.countAlerts() == 3,
          "Enqueue multiple alerts and count them");
    check(!queue.enqueueAlert(Alert{second.id, 100, "Duplicate", "High"}) &&
              queue.countAlerts() == 3,
          "Reject a duplicate pending alert ID");
    check(!queue.enqueueAlert(Alert{}) &&
              !queue.enqueueAlert(Alert{-1, 100, "Invalid", "Low"}) &&
              queue.countAlerts() == 3,
          "Reject zero and negative alert IDs");

    check(queue.peekAlert(result) && result.id == first.id &&
              result.deviceId == first.deviceId && result.description == first.description &&
              result.severity == first.severity && queue.countAlerts() == 3 &&
              queue.peekAlert(result) && result.id == first.id,
          "Peek at all fields without removing the oldest alert");

    std::ostringstream output;
    queue.displayPendingAlerts(output);
    check(output.str() ==
              "ID: 30, Device ID: 100, Description: Repeated login failures, Severity: High\n"
              "ID: 10, Device ID: 200, Description: New device observed, Severity: Low\n"
              "ID: 20, Device ID: 100, Description: Unexpected configuration change, Severity: Medium\n" &&
              queue.countAlerts() == 3,
          "Display every alert in arrival order");

    check(queue.processAlert(result) && result.id == first.id &&
              result.deviceId == first.deviceId && result.description == first.description &&
              result.severity == first.severity && queue.countAlerts() == 2,
          "Process the oldest alert and return all its fields");
    check(queue.enqueueAlert(first) && queue.countAlerts() == 3,
          "Reuse an already processed ID while alerts are pending");
    check(queue.processAlert(result) && result.id == second.id &&
              queue.countAlerts() == 2 && queue.processAlert(result) &&
              result.id == third.id && queue.countAlerts() == 1,
          "Process subsequent alerts in FIFO order and update the count");
    check(queue.processAlert(result) && result.id == first.id &&
              queue.isEmpty() && queue.countAlerts() == 0 &&
              !queue.processAlert(result) && !queue.peekAlert(result),
          "Process the final alert and confirm the queue is empty");
    check(queue.enqueueAlert(third) && queue.enqueueAlert(second) &&
              queue.countAlerts() == 2 && queue.processAlert(result) &&
              result.id == third.id && queue.processAlert(result) &&
              result.id == second.id && queue.isEmpty() && queue.countAlerts() == 0,
          "Reuse the queue after draining it");

    bool pendingAtScopeExit;
    {
        AlertQueue scopedQueue;
        pendingAtScopeExit = scopedQueue.enqueueAlert(first) &&
                             scopedQueue.enqueueAlert(second) &&
                             scopedQueue.countAlerts() == 2;
        // Scope exit invokes the destructor with two nodes still pending.
    }
    check(pendingAtScopeExit, "Destroy a queue with alerts still pending");

    std::cout << '\n' << passed << " passed, " << failed << " failed.\n";
    return failed == 0 ? 0 : 1;
}
