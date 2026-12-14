#include "IncidentBST.h"

#include <iostream>
#include <limits>
#include <sstream>
#include <type_traits>

static_assert(!std::is_copy_constructible_v<IncidentBST>);
static_assert(!std::is_copy_assignable_v<IncidentBST>);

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

    IncidentBST tree;
    check(tree.isEmpty() && tree.countNodes() == 0, "Start with an empty tree");
    check(!tree.searchIncidentId(50), "Search an empty tree");
    check(!tree.deleteIncidentId(50), "Delete from an empty tree");
    std::ostringstream emptyOutput;
    tree.displayInorder(emptyOutput);
    tree.displayPreorder(emptyOutput);
    tree.displayPostorder(emptyOutput);
    check(emptyOutput.str().empty(), "Display empty traversals safely");

    check(tree.insertIncidentId(50) && !tree.isEmpty() &&
              tree.countNodes() == 1 && tree.searchIncidentId(50),
          "Insert the first ID as the root");
    check(tree.insertIncidentId(30) && tree.insertIncidentId(70) &&
              tree.insertIncidentId(20) && tree.insertIncidentId(40) &&
              tree.insertIncidentId(60) && tree.insertIncidentId(80) &&
              tree.insertIncidentId(65) && tree.insertIncidentId(75) &&
              tree.insertIncidentId(77),
          "Insert IDs into both subtrees");
    check(tree.searchIncidentId(20) && tree.searchIncidentId(40) &&
              tree.searchIncidentId(65) && tree.searchIncidentId(77),
          "Find IDs in both subtrees");
    check(!tree.searchIncidentId(35) && !tree.searchIncidentId(100),
          "Reject searches for missing IDs");
    check(!tree.insertIncidentId(50) && !tree.insertIncidentId(65),
          "Reject duplicate root and descendant IDs");
    check(!tree.insertIncidentId(0) && !tree.insertIncidentId(-1),
          "Reject zero and negative IDs");
    check(tree.countNodes() == 10, "Count nodes after accepted and rejected inserts");

    std::ostringstream inorder;
    std::ostringstream preorder;
    std::ostringstream postorder;
    tree.displayInorder(inorder);
    tree.displayPreorder(preorder);
    tree.displayPostorder(postorder);
    check(inorder.str() == "20\n30\n40\n50\n60\n65\n70\n75\n77\n80\n",
          "Traverse inorder in ascending order");
    check(preorder.str() == "50\n30\n20\n40\n70\n60\n65\n80\n75\n77\n",
          "Traverse preorder in root-left-right order");
    check(postorder.str() == "20\n40\n30\n65\n60\n77\n75\n80\n70\n50\n",
          "Traverse postorder in left-right-root order");

    check(tree.deleteIncidentId(20) && !tree.searchIncidentId(20) &&
              tree.searchIncidentId(40) && tree.countNodes() == 9,
          "Delete a leaf and retain its sibling");
    check(tree.deleteIncidentId(60) && !tree.searchIncidentId(60) &&
              tree.searchIncidentId(65) && tree.countNodes() == 8,
          "Delete a node with one child and retain the child");
    check(tree.deleteIncidentId(70) && !tree.searchIncidentId(70) &&
              tree.searchIncidentId(75) && tree.searchIncidentId(77) &&
              tree.countNodes() == 7,
          "Delete a node with two children and retain the successor's child");
    check(tree.deleteIncidentId(50) && !tree.searchIncidentId(50) &&
              tree.searchIncidentId(65) && tree.countNodes() == 6,
          "Delete the root with two children");
    check(!tree.deleteIncidentId(99) && tree.countNodes() == 6,
          "Leave the count unchanged when deletion misses");

    const bool mixedChanges = tree.insertIncidentId(35) &&
                              tree.insertIncidentId(90) &&
                              tree.deleteIncidentId(80);
    std::ostringstream updatedOrder;
    tree.displayInorder(updatedOrder);
    check(mixedChanges && tree.countNodes() == 7 &&
              updatedOrder.str() == "30\n35\n40\n65\n75\n77\n90\n",
          "Preserve sorted order after mixed insertions and deletions");

    check(tree.deleteIncidentId(30) && tree.deleteIncidentId(35) &&
              tree.deleteIncidentId(40) && tree.deleteIncidentId(65) &&
              tree.deleteIncidentId(75) && tree.deleteIncidentId(77) &&
              tree.deleteIncidentId(90) && tree.isEmpty() && tree.countNodes() == 0,
          "Delete every node, including the final root");
    check(tree.insertIncidentId(2) && tree.insertIncidentId(1) &&
              tree.deleteIncidentId(2) && tree.searchIncidentId(1) &&
              tree.countNodes() == 1,
          "Reuse the emptied tree and promote a root's only child");
    const int largestId = std::numeric_limits<int>::max();
    check(tree.insertIncidentId(largestId) && tree.searchIncidentId(largestId) &&
              tree.deleteIncidentId(largestId) && !tree.searchIncidentId(largestId),
          "Accept and remove the largest positive int ID");

    bool hadNodes;
    {
        IncidentBST scopedTree;
        hadNodes = scopedTree.insertIncidentId(10) && scopedTree.insertIncidentId(5) &&
                   scopedTree.insertIncidentId(15) && scopedTree.countNodes() == 3;
    }
    check(hadNodes, "Exercise destruction of a nonempty tree");

    std::cout << '\n' << passed << " passed, " << failed << " failed.\n";
    return failed == 0 ? 0 : 1;
}
