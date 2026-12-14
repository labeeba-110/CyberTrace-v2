#include "IncidentBST.h"

#include <ostream>

IncidentBST::~IncidentBST()
{
    destroy(root);
}

bool IncidentBST::insertIncidentId(int incidentId)
{
    return incidentId > 0 && insert(root, incidentId);
}

bool IncidentBST::insert(Node*& node, int incidentId)
{
    if (node == nullptr)
    {
        node = new Node{incidentId, nullptr, nullptr};
        return true;
    }
    if (incidentId == node->incidentId)
    {
        return false;
    }
    if (incidentId < node->incidentId)
    {
        return insert(node->left, incidentId);
    }
    return insert(node->right, incidentId);
}

bool IncidentBST::searchIncidentId(int incidentId) const
{
    const Node* node = root;
    while (node != nullptr)
    {
        if (incidentId == node->incidentId)
        {
            return true;
        }
        node = incidentId < node->incidentId ? node->left : node->right;
    }
    return false;
}

bool IncidentBST::deleteIncidentId(int incidentId)
{
    return remove(root, incidentId);
}

bool IncidentBST::remove(Node*& node, int incidentId)
{
    if (node == nullptr)
    {
        return false;
    }
    if (incidentId < node->incidentId)
    {
        return remove(node->left, incidentId);
    }
    if (incidentId > node->incidentId)
    {
        return remove(node->right, incidentId);
    }

    if (node->left != nullptr && node->right != nullptr)
    {
        // The smallest ID in the right subtree is the inorder successor.
        const Node* successor = node->right;
        while (successor->left != nullptr)
        {
            successor = successor->left;
        }
        node->incidentId = successor->incidentId;
        return remove(node->right, node->incidentId);
    }

    // Replace the owning link, which may be root, with the surviving child or null.
    Node* removed = node;
    node = node->left != nullptr ? node->left : node->right;
    delete removed;
    return true;
}

template <typename Visit>
void IncidentBST::inorder(const Node* node, const Visit& visit)
{
    if (node != nullptr)
    {
        inorder(node->left, visit);
        visit(node->incidentId);
        inorder(node->right, visit);
    }
}

void IncidentBST::displayInorder(std::ostream& output) const
{
    inorder(root, [&output](int id) { output << id << '\n'; });
}

std::vector<int> IncidentBST::getIncidentIdsInorder() const
{
    std::vector<int> result;
    inorder(root, [&result](int id) { result.push_back(id); });
    return result;
}

template <typename Visit>
void IncidentBST::preorder(const Node* node, const Visit& visit)
{
    if (node != nullptr)
    {
        visit(node->incidentId);
        preorder(node->left, visit);
        preorder(node->right, visit);
    }
}

void IncidentBST::displayPreorder(std::ostream& output) const
{
    preorder(root, [&output](int id) { output << id << '\n'; });
}

std::vector<int> IncidentBST::getIncidentIdsPreorder() const
{
    std::vector<int> result;
    preorder(root, [&result](int id) { result.push_back(id); });
    return result;
}

template <typename Visit>
void IncidentBST::postorder(const Node* node, const Visit& visit)
{
    if (node != nullptr)
    {
        postorder(node->left, visit);
        postorder(node->right, visit);
        visit(node->incidentId);
    }
}

void IncidentBST::displayPostorder(std::ostream& output) const
{
    postorder(root, [&output](int id) { output << id << '\n'; });
}

std::vector<int> IncidentBST::getIncidentIdsPostorder() const
{
    std::vector<int> result;
    postorder(root, [&result](int id) { result.push_back(id); });
    return result;
}

std::size_t IncidentBST::countNodes() const
{
    return count(root);
}

std::size_t IncidentBST::count(const Node* node)
{
    if (node == nullptr)
    {
        return 0;
    }
    return 1 + count(node->left) + count(node->right);
}

bool IncidentBST::isEmpty() const
{
    return root == nullptr;
}

void IncidentBST::destroy(Node* node)
{
    if (node != nullptr)
    {
        destroy(node->left);
        destroy(node->right);
        delete node;
    }
}
