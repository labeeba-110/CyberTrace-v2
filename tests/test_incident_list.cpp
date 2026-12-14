#include "IncidentList.h"

#include <iostream>
#include <sstream>
#include <type_traits>

static_assert(!std::is_copy_constructible_v<IncidentList>);
static_assert(!std::is_copy_assignable_v<IncidentList>);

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

    IncidentList list;
    const Incident first{30, 101, "Login", "High", "Repeated failures", "Open"};
    const Incident second{10, 102, "Network", "Low", "Link interrupted", "Open"};
    const Incident third{20, 103, "Config", "Medium", "Settings changed", "Open"};
    const Incident last{40, 101, "Review", "Low", "Reviewed settings", "Closed"};
    Incident found;
    std::ostringstream empty;
    list.displayIncidents(empty);
    check(list.isEmpty() && list.countIncidents() == 0 && !list.searchIncident(30, found) &&
              !list.updateIncident(first) && !list.deleteIncident(30) &&
              empty.str() == "No incidents found.\n",
          "Handle operations on an empty list");
    check(list.addIncident(first) && !list.isEmpty() && list.countIncidents() == 1,
          "Insert the first record");
    check(list.addIncident(second) && list.addIncident(third) && list.addIncident(last) &&
              list.countIncidents() == 4,
          "Append multiple records");
    check(list.searchIncident(10, found) && found.id == 10 && found.description == second.description &&
              !list.searchIncident(99, found),
          "Find an existing ID and reject a missing one");
    check(!list.addIncident(first) && list.countIncidents() == 4, "Reject a duplicate ID");
    Incident invalid = first;
    invalid.id = 0;
    const bool rejectedZero = !list.addIncident(invalid);
    invalid.id = -1;
    check(rejectedZero && !list.addIncident(invalid) && list.countIncidents() == 4,
          "Reject zero and negative IDs");

    std::ostringstream output;
    list.displayIncidents(output);
    check(output.str() ==
              "ID: 30, Device ID: 101, Type: Login, Severity: High, Description: Repeated failures, Status: Open\n"
              "ID: 10, Device ID: 102, Type: Network, Severity: Low, Description: Link interrupted, Status: Open\n"
              "ID: 20, Device ID: 103, Type: Config, Severity: Medium, Description: Settings changed, Status: Open\n"
              "ID: 40, Device ID: 101, Type: Review, Severity: Low, Description: Reviewed settings, Status: Closed\n",
          "Display all fields in insertion order");
    const Incident updated{10, 104, "Connectivity", "High", "Link restored", "Closed"};
    check(list.updateIncident(updated) && list.searchIncident(10, found) &&
              found.id == 10 && found.affectedDeviceId == 104 && found.type == updated.type &&
              found.severity == updated.severity && found.description == updated.description &&
              found.status == updated.status && !list.referencesDevice(102) && list.referencesDevice(104),
          "Update all editable fields and reflect the new device reference");
    check(!list.deleteIncident(99) && list.countIncidents() == 4, "Reject a missing deletion");
    check(list.deleteIncident(30) && !list.searchIncident(30, found) && list.countIncidents() == 3 &&
              list.referencesDevice(101),
          "Delete the first node and retain another reference to its device");
    check(list.deleteIncident(20) && !list.searchIncident(20, found) &&
              list.searchIncident(10, found) && list.searchIncident(40, found),
          "Delete the middle node and retain its neighbors");
    check(list.deleteIncident(40) && !list.referencesDevice(101) && list.countIncidents() == 1,
          "Delete the last node and remove the last reference to its device");
    check(list.deleteIncident(10) && list.isEmpty() && list.countIncidents() == 0,
          "Delete every remaining node");
    check(list.addIncident(second) && list.searchIncident(10, found) && list.countIncidents() == 1,
          "Reuse the emptied list");

    bool hadRecords;
    {
        IncidentList scopedList;
        hadRecords = scopedList.addIncident(first) && scopedList.addIncident(second) &&
                     scopedList.countIncidents() == 2;
    }
    check(hadRecords, "Exercise destruction of a nonempty list");

    std::cout << '\n' << passed << " passed, " << failed << " failed.\n";
    return failed == 0 ? 0 : 1;
}
