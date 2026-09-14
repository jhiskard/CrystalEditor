/**
 * @file mesh/domain/lcrs_tree.h
 * @brief ModelTree와 Mesh tree 계층을 표현하는 LCRS tree 자료구조를 선언한다.
 *
 * @details LcrsTree는 left-child/right-sibling 표현을 사용해 임의 개수의 자식 노드를
 * 저장한다. CrystalViewer에서는 MeshManager가 Mesh id와 같은 id를 가진 TreeNode를
 * 만들어 일반 mesh, XSF/CHGCAR 구조 placeholder, 구조 하위 grid/volume mesh를
 * ModelTree에 표시할 때 사용한다. 이 파일은 tree node 계층과 icon visibility 상태만
 * 보관하며, Mesh 객체나 VTK actor/volume은 소유하지 않는다.
 *
 * @warning GetRootMutable(), GetTreeNodeByIdMutable(), InsertItem()이 반환하는 TreeNode*
 * 포인터는 LcrsTree가 소유한다. DeleteItem()이나 LcrsTree 소멸 이후에는 외부에서
 * 보관한 포인터를 사용하면 안 된다.
 */

#pragma once

#include "config/log_config.h"
#include "macro/ptr_macro.h"
#include "enum/tree_enums.h"

// Standard library
#include <string>
#include <functional>
#include <cassert>
#include <memory>


/**
 * @brief LCRS tree의 단일 노드를 표현한다.
 *
 * @details 각 노드는 id, 표시 label, parent, 첫 번째 child, 좌우 sibling 포인터를 가진다.
 * IconState는 ModelTree의 눈 아이콘 상태와 Mesh visibility 전파에 사용되는 UI 상태이며,
 * 실제 Mesh 객체나 렌더링 리소스는 TreeNode가 소유하지 않는다. 노드 생성과 삭제는
 * LcrsTree가 수행하므로 호출자는 반환된 포인터를 참조로만 사용해야 한다.
 *
 * @warning id는 소유 tree 안에서 유일해야 한다. 삭제된 노드의 child/sibling 포인터도
 * 함께 무효화되므로, subtree 삭제 전후로 외부 캐시를 유지하지 않는다.
 */
class TreeNode {
public:
    /**
     * @brief id와 label을 가진 node를 생성한다.
     *
     * @param[in] id 소유 tree 안에서 사용할 node id.
     * @param[in] label ModelTree 등에 표시할 node label.
     *
     * @pre id는 0 이상이고 label은 nullptr가 아니어야 한다.
     */
    TreeNode(int32_t id, const char* label);
    /**
     * @brief node 내부 연결과 label을 정리한다.
     *
     * @details sibling/child link 재배치는 LcrsTree::DeleteItem()과 deleteItemRecursive()가
     * 담당하므로, 소멸자는 이 node가 보유한 링크 값을 끊는 정리만 수행한다.
     */
    ~TreeNode();

    /// @name Identity and hierarchy access
    /// @{
    /**
     * @brief node id를 반환한다.
     */
    int32_t GetId() const { return m_Id; }
    /**
     * @brief UI tree에 표시할 label 문자열을 반환한다.
     */
    const char* GetLabel() const { return m_Label.c_str(); }
    /**
     * @brief parent node를 읽기 전용 포인터로 반환한다.
     */
    const TreeNode* GetParent() const { return m_Parent; }
    /**
     * @brief parent node를 수정 가능한 포인터로 반환한다.
     *
     * @warning 반환 포인터는 LcrsTree 내부 소유이므로 호출자가 delete하면 안 된다.
     */
    TreeNode* GetParentMutable() { return m_Parent; }
    /**
     * @brief 첫 번째 child node를 읽기 전용 포인터로 반환한다.
     */
    const TreeNode* GetLeftChild() const { return m_LeftChild; }
    /**
     * @brief 오른쪽 sibling node를 읽기 전용 포인터로 반환한다.
     */
    const TreeNode* GetRightSibling() const { return m_RightSibling; }
    /**
     * @brief 왼쪽 sibling node를 읽기 전용 포인터로 반환한다.
     */
    const TreeNode* GetLeftSibling() const { return m_LeftSibling; }
    /**
     * @brief 첫 번째 child node를 수정 가능한 포인터로 반환한다.
     *
     * @warning LcrsTree의 링크 불변식을 우회해 직접 재연결하면 InsertItem()/DeleteItem()
     * 동작과 ModelTree 표시가 깨질 수 있다.
     */
    TreeNode* GetLeftChildMutable() { return m_LeftChild; }
    /**
     * @brief 오른쪽 sibling node를 수정 가능한 포인터로 반환한다.
     *
     * @warning subtree 순회용으로만 사용하고, sibling link 재배치는 LcrsTree API를 통해 수행한다.
     */
    TreeNode* GetRightSiblingMutable() { return m_RightSibling; }
    /// @}

    /// @name ModelTree visibility state
    /// @{
    /**
     * @brief ModelTree visibility icon 상태를 반환한다.
     */
    IconState GetIconState() const { return m_IconState; }
    /**
     * @brief ModelTree visibility icon 상태를 갱신한다.
     *
     * @details MeshManager::ShowMesh()/HideMesh()와 ModelTree UI가 subtree 표시 상태를
     * 전파할 때 사용한다. 실제 actor visibility 변경은 MeshManager/Mesh가 담당한다.
     */
    void SetIconState(IconState state) { m_IconState = state; }
    /// @}

    /**
     * @brief 이 node의 직접 child 개수를 반환한다.
     */
    int32_t GetChildCount() const;
    /**
     * @brief root로부터의 depth를 반환한다.
     *
     * @return root node는 0, root의 child는 1을 반환한다.
     */
    int32_t GetDepth() const;

private:
    /// @name LCRS node state
    /// @{
    int32_t m_Id { -1 }; ///< 소유 tree 안에서 node를 식별하는 id. Mesh tree에서는 Mesh id와 동기화된다.
    std::string m_Label; ///< ModelTree와 detail UI에 표시되는 node label.
    TreeNode* m_Parent; ///< parent node. root에서는 nullptr이다.
    TreeNode* m_LeftChild; ///< 첫 번째 child node. child가 없으면 nullptr이다.
    TreeNode* m_RightSibling; ///< 같은 parent를 공유하는 다음 sibling node.
    TreeNode* m_LeftSibling; ///< 같은 parent를 공유하는 이전 sibling node.
    IconState m_IconState { IconState::VISIBLE }; ///< ModelTree 눈 아이콘과 subtree 표시 전파에 사용하는 상태.
    /// @}

    /// LcrsTree만 parent/child/sibling 링크를 재배치할 수 있다.
    friend class LcrsTree;
};


DECLARE_PTR(LcrsTree)
/**
 * @brief TreeNode 계층을 소유하고 삽입, 삭제, 순회를 제공하는 LCRS tree.
 *
 * @details MeshManager의 m_MeshTree로 사용되며 root node 아래에 일반 Mesh node와
 * 원자구조 파일에서 파생된 structure/grid node를 배치한다. TreeNode 객체의 생명주기는
 * LcrsTree가 전적으로 소유하지만, 각 node id와 연결되는 Mesh 객체의 생명주기는
 * MeshManager::m_IdToMeshMap이 따로 소유한다.
 *
 * @warning TraverseTreeMutable() callback에서 현재 순회 중인 node를 삭제하거나 sibling link를
 * 직접 바꾸면 재귀 순회가 무효화될 수 있다. 삭제가 필요하면 id를 먼저 수집한 뒤 DeleteItem()을
 * 별도 단계에서 호출한다.
 */
class LcrsTree {
public:
    /**
     * @brief root node를 가진 새 LcrsTree를 생성한다.
     *
     * @param[in] id root node id. 호출자가 유일성을 관리해 전달한다.
     * @param[in] label root node label.
     * @return 생성된 tree unique pointer. label이 nullptr이거나 root 생성에 실패하면 nullptr.
     */
    static LcrsTreeUPtr New(int32_t id, const char* label);
    /**
     * @brief root를 포함한 전체 node subtree를 삭제한다.
     */
    ~LcrsTree();

    /// @name Root and node lookup
    /// @{
    /**
     * @brief root node를 읽기 전용 포인터로 반환한다.
     */
    const TreeNode* GetRoot() const { return m_Root; }
    /**
     * @brief root node를 수정 가능한 포인터로 반환한다.
     *
     * @warning 반환 포인터는 tree가 소유한다. root 자체는 DeleteItem()으로 삭제할 수 없다.
     */
    TreeNode* GetRootMutable() { return m_Root; }
    /**
     * @brief id가 일치하는 node를 읽기 전용으로 검색한다.
     *
     * @return 검색된 node 포인터. 존재하지 않으면 nullptr.
     *
     * @details root부터 pre-order 순회하며 선형 검색한다.
     */
    const TreeNode* GetTreeNodeById(int32_t id) const;
    /**
     * @brief id가 일치하는 node를 수정 가능한 포인터로 검색한다.
     *
     * @return 검색된 node 포인터. 존재하지 않으면 nullptr.
     *
     * @warning 반환 포인터는 LcrsTree 내부 소유이다. node 삭제와 link 재배치는 LcrsTree API로 수행한다.
     */
    TreeNode* GetTreeNodeByIdMutable(int32_t id);
    /// @}
    
    /// @name Mutation
    /// @{
    /**
     * @brief parent 아래에 새 node를 삽입한다.
     *
     * @param[in] id 새 node id. tree 안에서 유일해야 한다.
     * @param[in] label 새 node label.
     * @param[in,out] parent 삽입할 parent node. nullptr이면 root 아래에 삽입한다.
     * @return 삽입된 node 포인터. id가 중복되었거나 label이 nullptr이면 nullptr.
     *
     * @post 새 node는 parent의 마지막 child로 연결된다.
     */
    TreeNode* InsertItem(int32_t id, const char* label, TreeNode* parent = nullptr);
    /**
     * @brief id가 일치하는 node와 그 하위 subtree를 삭제한다.
     *
     * @param[in] id 삭제할 node id.
     * @return 삭제에 성공하면 true. node가 없거나 root 삭제 요청이면 false.
     *
     * @warning 삭제된 subtree의 모든 TreeNode* 포인터는 즉시 무효화된다.
     */
    bool DeleteItem(int32_t id);
    /// @}

    /// @name Traversal
    /// @{
    /**
     * @brief startNode부터 subtree를 pre-order로 읽기 전용 순회한다.
     *
     * @param[in] callback 각 node마다 호출할 함수.
     * @param[in] startNode 순회를 시작할 node. nullptr이면 root에서 시작한다.
     * @param[in,out] userData callback에 전달할 호출자 정의 데이터.
     */
    void TraverseTree(std::function<void(const TreeNode*, void*)> callback, 
        const TreeNode* startNode = nullptr, void* userData = nullptr) const;
    /**
     * @brief startNode부터 subtree를 pre-order로 수정 가능 순회한다.
     *
     * @param[in] callback 각 node마다 호출할 함수.
     * @param[in] startNode 순회를 시작할 node. nullptr이면 root에서 시작한다.
     * @param[in,out] userData callback에 전달할 호출자 정의 데이터.
     *
     * @warning callback 안에서 DeleteItem()을 호출하거나 child/sibling link를 직접 바꾸지 않는다.
     */
    void TraverseTreeMutable(std::function<void(TreeNode*, void*)> callback, 
        TreeNode* startNode = nullptr, void* userData = nullptr);
    /// @}

private:
    /**
     * @brief New() factory만 tree를 만들 수 있도록 기본 생성자를 숨긴다.
     */
    LcrsTree();

    TreeNode* m_Root; ///< tree가 소유하는 root node. LcrsTree 소멸 시 전체 subtree와 함께 삭제된다.

    /**
     * @brief root node를 생성한다.
     */
    bool createRoot(int32_t id, const char* label);
    /**
     * @brief 읽기 전용 pre-order 재귀 순회를 수행한다.
     */
    void traverseTreeRecursive(std::function<void(const TreeNode*, void*)> callback, 
        const TreeNode* node, void* userData) const;
    /**
     * @brief 수정 가능 pre-order 재귀 순회를 수행한다.
     */
    void traverseTreeRecursiveMutable(std::function<void(TreeNode*, void*)> callback, 
        TreeNode* node, void* userData);
    /**
     * @brief node 하위 subtree를 재귀적으로 삭제한다.
     */
    void deleteItemRecursive(TreeNode* node);
    /**
     * @brief id 중복 여부를 검사한다.
     *
     * @return 같은 id의 node가 있으면 true.
     */
    bool isExistingId(int32_t id) const;
};
