#ifndef INCIDENT_BST_H
#define INCIDENT_BST_H

#include <cstddef>
#include <iosfwd>
#include <vector>

class IncidentBST
{
public:
    IncidentBST() = default;
    ~IncidentBST();

    IncidentBST(const IncidentBST&) = delete;
    IncidentBST& operator=(const IncidentBST&) = delete;

    bool insertIncidentId(int incidentId);
    bool searchIncidentId(int incidentId) const;
    bool deleteIncidentId(int incidentId);
    void displayInorder(std::ostream& output) const;
    void displayPreorder(std::ostream& output) const;
    void displayPostorder(std::ostream& output) const;
    std::vector<int> getIncidentIdsInorder() const;
    std::vector<int> getIncidentIdsPreorder() const;
    std::vector<int> getIncidentIdsPostorder() const;
    std::size_t countNodes() const;
    bool isEmpty() const;

private:
    struct Node
    {
        int incidentId;
        Node* left;
        Node* right;
    };

    Node* root = nullptr;

    static bool insert(Node*& node, int incidentId);
    static bool remove(Node*& node, int incidentId);
    template <typename Visit>
    static void inorder(const Node* node, const Visit& visit);
    template <typename Visit>
    static void preorder(const Node* node, const Visit& visit);
    template <typename Visit>
    static void postorder(const Node* node, const Visit& visit);
    static std::size_t count(const Node* node);
    static void destroy(Node* node);
};

#endif
