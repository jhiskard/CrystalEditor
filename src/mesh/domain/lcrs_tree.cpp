/**
 * @file lcrs_tree.cpp
 * @brief LCRS tree node 생성, link 갱신, subtree 순회와 삭제를 구현한다.
 *
 * @details 이 구현 파일은 TreeNode의 parent/child/sibling 포인터를 LcrsTree 내부에서만
 * 재배치하도록 유지한다. MeshManager와 ModelTree는 반환된 TreeNode*를 통해 계층과
 * IconState를 읽거나 갱신하지만, node 소유권과 subtree 삭제는 LcrsTree가 담당한다.
 */

#include "mesh/domain/lcrs_tree.h"


TreeNode::TreeNode(int32_t id, const char* label)
    : m_Id(id)
    , m_Label(label)
    , m_Parent(nullptr)
    , m_LeftChild(nullptr)
    , m_RightSibling(nullptr)
    , m_LeftSibling(nullptr)
{
    assert(id >= 0 && "Id cannot be negative.");
    assert(label && "Label cannot be empty.");

    SPDLOG_DEBUG("Creating TreeNode - [Id]: {}, [Label]: {}", m_Id, m_Label);
}

TreeNode::~TreeNode() {
    // LcrsTree가 이미 parent/sibling link를 정리한 뒤 node를 삭제한다.
    // 소멸자에서는 외부 재연결을 시도하지 않고 보유 값만 무효화한다.
    SPDLOG_DEBUG("Destroying TreeNode - [Id]: {}, [Label]: {}", m_Id, m_Label);

    m_Parent = nullptr;
    m_LeftChild = nullptr;
    m_RightSibling = nullptr;
    m_LeftSibling = nullptr;
    m_Label.clear();
    m_Id = -1;
}

int32_t TreeNode::GetChildCount() const {
    int32_t count = 0;
    TreeNode* child = m_LeftChild;

    // LCRS 표현에서는 첫 child에서 오른쪽 sibling chain을 따라가면 직접 child 목록이 된다.
    while (child != nullptr) {
        ++count;
        child = child->m_RightSibling;
    }

    return count;
}

int32_t TreeNode::GetDepth() const {
    int32_t depth = 0;
    TreeNode* parent = m_Parent;

    // Root의 parent는 nullptr이므로 root depth는 0이다.
    while (parent != nullptr) {
        ++depth;
        parent = parent->m_Parent;
    }

    return depth;
}


LcrsTreeUPtr LcrsTree::New(int32_t id, const char* label) {
    if (label == nullptr) {
        return nullptr;
    }

    LcrsTreeUPtr tree = LcrsTreeUPtr(new LcrsTree());
    if (!tree->createRoot(id, label)) {
        return nullptr;
    }
    
    return std::move(tree);
}

LcrsTree::LcrsTree()
    : m_Root(nullptr)
{
}

LcrsTree::~LcrsTree() {
    if (m_Root) {
        // Root는 DeleteItem()으로 삭제할 수 없으므로 destructor가 전체 tree를 정리한다.
        deleteItemRecursive(m_Root);
        m_Root = nullptr;
    }
}

bool LcrsTree::createRoot(int32_t id, const char* label) {
    assert(m_Root == nullptr && "Root already exists.");

    if (isExistingId(id)) {
        return false;
    }

    m_Root = new TreeNode(id, label);

    return true;
}

TreeNode* LcrsTree::InsertItem(int32_t id, const char* label, 
    TreeNode* parent) {
    if (isExistingId(id) || label == nullptr) {
        return nullptr;
    }

    // parent 생략은 Mesh tree root 아래에 일반 mesh를 붙이는 기본 경로다.
    if (parent == nullptr) {
        parent = m_Root;
    }

    TreeNode* newNode = new TreeNode(id, label);

    if (parent->m_LeftChild == nullptr) {
        parent->m_LeftChild = newNode;
        newNode->m_Parent = parent;
    }
    else {
        // 새 node는 현재 child 순서를 보존하기 위해 가장 오른쪽 sibling 뒤에 붙인다.
        TreeNode* sibling = parent->m_LeftChild;
        while (sibling->m_RightSibling != nullptr) {
            sibling = sibling->m_RightSibling;
        }
        sibling->m_RightSibling = newNode;
        newNode->m_LeftSibling = sibling;
        newNode->m_Parent = parent;
    }

    return newNode;
}

bool LcrsTree::DeleteItem(int32_t id) {
    TreeNode* node = GetTreeNodeByIdMutable(id);
    if (node == nullptr) {
        return false;
    }

    if (node == m_Root) {
        // root 삭제는 전체 tree 생명주기와 연결되므로 destructor에서만 수행한다.
        return false;
    }

    TreeNode* parent = node->m_Parent;
    TreeNode* rightSibling = node->m_RightSibling;
    TreeNode* leftSibling = node->m_LeftSibling;

    // 삭제 대상만 sibling chain에서 떼어낸 뒤 subtree 전체를 재귀 삭제한다.
    if (parent->m_LeftChild == node) {
        parent->m_LeftChild = rightSibling;
    }

    if (leftSibling) {
        leftSibling->m_RightSibling = rightSibling;
    }

    if (rightSibling) {
        rightSibling->m_LeftSibling = leftSibling;
    }

    deleteItemRecursive(node);

    return true;
}

void LcrsTree::TraverseTree(std::function<void(const TreeNode*, void*)> callback, 
    const TreeNode* startNode, void* userData) const {
    if (callback == nullptr) {
        return;
    }

    // startNode가 없으면 전체 tree를 대상으로 순회한다.
    if (startNode == nullptr) {
        startNode = m_Root;
    }

    traverseTreeRecursive(callback, startNode, userData);
}

void LcrsTree::TraverseTreeMutable(std::function<void(TreeNode*, void*)> callback, 
    TreeNode* startNode, void* userData) {
    if (callback == nullptr) {
        return;
    }

    // mutable traversal도 기본 순회 범위는 root subtree다.
    if (startNode == nullptr) {
        startNode = m_Root;
    }

    traverseTreeRecursiveMutable(callback, startNode, userData);
}

void LcrsTree::traverseTreeRecursive(
    std::function<void(const TreeNode*, void*)> callback,
    const TreeNode* node, void* userData) const {
    if (!node || !callback) {
        return;
    }

    callback(node, userData);

    // pre-order로 현재 node를 먼저 방문한 뒤 child subtree를 왼쪽에서 오른쪽으로 순회한다.
    const TreeNode* child = node->m_LeftChild;
    while (child != nullptr) {
        traverseTreeRecursive(callback, child, userData);
        child = child->m_RightSibling;
    }
}

void LcrsTree::traverseTreeRecursiveMutable(
    std::function<void(TreeNode*, void*)> callback,
    TreeNode* node, void* userData) {
    if (!node || !callback) {
        return;
    }

    callback(node, userData);

    // callback이 link 구조를 바꾸면 아래 sibling 진행이 무효화될 수 있다.
    TreeNode* child = node->m_LeftChild;
    while (child != nullptr) {
        traverseTreeRecursiveMutable(callback, child, userData);
        child = child->m_RightSibling;
    }
}

void LcrsTree::deleteItemRecursive(TreeNode* node) {
    if (node == nullptr) {
        return;
    }

    // child를 삭제하면 해당 node의 right sibling 포인터도 무효화되므로 다음 child를 먼저 보관한다.
    TreeNode* child = node->m_LeftChild;
    while (child != nullptr) {
        TreeNode* nextChild = child->m_RightSibling;
        deleteItemRecursive(child);
        child = nextChild;
    }

    delete node;
}

const TreeNode* LcrsTree::GetTreeNodeById(int32_t id) const {
    if (m_Root == nullptr) {
        return nullptr;
    }

    const TreeNode* foundNode = nullptr;

    // id는 유일하다고 가정하므로 발견 후에도 traversal contract는 그대로 유지한다.
    traverseTreeRecursive([&foundNode, id](const TreeNode* node, void*) {
        if (node->GetId() == id) {
            foundNode = node;
            return;
        }
    }, m_Root, nullptr);

    return foundNode;
}

TreeNode* LcrsTree::GetTreeNodeByIdMutable(int32_t id) {
    if (m_Root == nullptr) {
        return nullptr;
    }

    TreeNode* foundNode = nullptr;

    // mutable lookup은 MeshManager가 IconState를 갱신하거나 subtree를 시작점으로 잡을 때 사용한다.
    traverseTreeRecursiveMutable([&foundNode, id](TreeNode* node, void*) {
        if (node->GetId() == id) {
            foundNode = node;
            return;
        }
    }, m_Root, nullptr);

    return foundNode;
}

bool LcrsTree::isExistingId(int32_t id) const {
    if (GetTreeNodeById(id) != nullptr) {
        assert(false && "Id already exists.");
        return true;
    }
    return false;
}
