/**
 * @file batch_update_system.h
 * @brief atom/bond renderer group 갱신을 묶어 렌더 요청을 줄이는 batch update system 선언.
 *
 * @details BatchUpdateSystem은 domain 상태 자체를 변경하지 않고, 변경이 끝난 atom symbol 또는
 * bond group key를 pending set에 모았다가 batch 종료 시 renderer 갱신 함수와
 * VtkViewer::RequestRender()를 한 번 호출하는 조정 계층이다.
 */
#pragma once
#include <set>
#include <string>
#include <chrono>

class AtomsSceneRuntime; // Forward declaration for renderer update callback owner.

namespace atoms {
namespace infrastructure {

/**
 * @brief 여러 atom/bond group renderer update를 하나의 batch로 합치는 유틸리티.
 *
 * 같은 symbol 또는 bond key가 여러 번 예약되어도 `std::set`으로 중복을 제거한다. 명시적인
 * batch mode가 아닐 때는 단일 항목 batch를 만들어 즉시 처리하므로 호출자는 항상 같은
 * schedule API를 사용할 수 있다.
 */
class BatchUpdateSystem {
public:
    /**
     * @brief batch update system을 생성한다.
     * @param parent atom/bond renderer 갱신과 성능 통계 기록을 수행할 상위 AtomsSceneRuntime 객체.
     *
     * `parent`는 updatePerformanceStats()와 bond group 갱신에서 사용되므로 정상 경로에서는
     * nullptr가 아니어야 한다.
     */
    explicit BatchUpdateSystem(AtomsSceneRuntime* parent);

    // ========================================================================
    // Batch mode 제어
    // ========================================================================

    /**
     * @brief explicit batch mode를 시작한다.
     *
     * 기존 pending atom/bond group 목록을 비우고 시작 시각을 기록한다. 이미 batch mode이면
     * 경고 로그만 남기고 현재 batch를 유지한다.
     */
    void beginBatch();

    /**
     * @brief pending atom/bond group update를 실행하고 batch mode를 종료한다.
     *
     * atom group은 `updateUnifiedAtomGroupVTK()`, bond group은 parent의
     * `updateBondGroupVTK()`를 통해 갱신한 뒤 VtkViewer에 단일 render request를 보낸다.
     */
    void endBatch();

    /**
     * @brief 현재 explicit 또는 RAII batch 처리 중인지 반환한다.
     * @return batch mode이면 true.
     */
    bool isBatchMode() const { return batchMode; }

    /**
     * @brief 예외 또는 비정상 상태에서 batch mode를 강제로 종료한다.
     *
     * pending 목록을 비우고 안전한 화면 상태로 돌아가기 위해 render request를 시도한다.
     */
    void forceBatchEnd();

    // ========================================================================
    // 통계 및 상태 조회
    // ========================================================================

    /**
     * @brief pending atom group 수를 반환한다.
     * @return batch 종료 전까지 대기 중인 atom symbol 개수.
     */
    size_t getPendingAtomGroupCount() const { return pendingAtomGroups.size(); }

    /**
     * @brief pending bond group 수를 반환한다.
     * @return batch 종료 전까지 대기 중인 bond key 개수.
     */
    size_t getPendingBondGroupCount() const { return pendingBondGroups.size(); }

    // ========================================================================
    // 업데이트 예약
    // ========================================================================

    /**
     * @brief atom symbol별 renderer group update를 예약한다.
     * @param symbol 갱신할 atom group symbol.
     *
     * batch mode이면 pending set에 추가하고, batch mode가 아니면 단일 항목 BatchGuard를 만들어
     * 동일한 batch 종료 경로로 처리한다.
     */
    void scheduleAtomGroupUpdate(const std::string& symbol);

    /**
     * @brief bond key별 renderer group update를 예약한다.
     * @param bondKey 갱신할 bond group key.
     *
     * batch mode이면 pending set에 추가하고, batch mode가 아니면 단일 항목 BatchGuard를 만들어
     * 동일한 batch 종료 경로로 처리한다.
     */
    void scheduleBondGroupUpdate(const std::string& bondKey);

    // ========================================================================
    // RAII BatchGuard
    // ========================================================================

    /**
     * @brief scope 단위로 batch 시작/종료를 보장하는 RAII guard.
     *
     * 생성 시 batch mode가 아니면 beginBatch()를 호출하고, 소멸 시 자신이 시작한 batch만
     * endBatch()로 닫는다. 이미 진행 중인 외부 batch가 있으면 중첩 batch를 만들지 않는다.
     */
    class BatchGuard {
    private:
        /// 관리 대상 batch system. 생성자에서 유효한 포인터가 들어온다는 전제를 둔다.
        BatchUpdateSystem* system;

        /// 이 guard가 새 batch를 시작했는지 여부.
        bool wasActivated;

    public:
        /**
         * @brief batch guard를 생성하고 필요한 경우 batch mode를 시작한다.
         * @param sys 관리할 batch system. nullptr이면 안 된다.
         */
        explicit BatchGuard(BatchUpdateSystem* sys);

        /**
         * @brief 자신이 시작한 batch를 종료한다.
         */
        ~BatchGuard();

        // RAII ownership semantics: copying or moving a guard could close the same batch twice.
        BatchGuard(const BatchGuard&) = delete;
        BatchGuard& operator=(const BatchGuard&) = delete;
        BatchGuard(BatchGuard&&) = delete;
        BatchGuard& operator=(BatchGuard&&) = delete;
    };

private:
    /// renderer update와 성능 통계 callback을 제공하는 상위 객체. 정상 경로에서는 non-null.
    AtomsSceneRuntime* parent;

    /// 현재 batch mode 활성 여부.
    bool batchMode;

    /// batch 종료 시 갱신할 atom group symbol 목록.
    std::set<std::string> pendingAtomGroups;

    /// batch 종료 시 갱신할 bond group key 목록.
    std::set<std::string> pendingBondGroups;

    /// batch 시작 시각을 보관한다.
    std::chrono::high_resolution_clock::time_point batchStartTime;

    /**
     * @brief batch update 성능 통계를 parent에 전달한다.
     * @param duration batch 처리 시간(ms).
     */
    void updatePerformanceStats(float duration);
};

} // namespace infrastructure
} // namespace atoms
