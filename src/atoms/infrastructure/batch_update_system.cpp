/**
 * @file batch_update_system.cpp
 * @brief BatchUpdateSystem의 atom/bond renderer update batching 구현.
 */
#include "batch_update_system.h"
#include "atoms/infrastructure/atoms_scene_runtime.h"
#include "vtk_viewer_runtime_adapter.h"
#include <spdlog/spdlog.h>

namespace atoms {
namespace infrastructure {

BatchUpdateSystem::BatchUpdateSystem(AtomsSceneRuntime* parent)
    : parent(parent)
    , batchMode(false) {
    SPDLOG_DEBUG("BatchUpdateSystem initialized");
}

void BatchUpdateSystem::beginBatch() {
    if (batchMode) {
        SPDLOG_WARN("beginBatch() called while already in batch mode - ignoring");
        return;
    }

    // 새 batch는 이전 예약 목록을 버리고 시작 시각을 기록한다.
    batchMode = true;
    pendingAtomGroups.clear();
    pendingBondGroups.clear();
    batchStartTime = std::chrono::high_resolution_clock::now();

    SPDLOG_DEBUG("Batch mode started (atoms + bonds only)");
}

void BatchUpdateSystem::endBatch() {
    if (!batchMode) {
        SPDLOG_WARN("endBatch() called while not in batch mode - ignoring");
        return;
    }

    SPDLOG_DEBUG("Ending batch mode - processing {} atom groups, {} bond groups",
                pendingAtomGroups.size(), pendingBondGroups.size());

    auto batchStart = std::chrono::high_resolution_clock::now();

    try {
        // 1. Atom group update는 symbol별 unified renderer bridge를 통해 처리한다.
        for (const std::string& symbol : pendingAtomGroups) {
            ::updateUnifiedAtomGroupVTK(symbol);
            SPDLOG_DEBUG("Updated unified atom group: {}", symbol);
        }

        // 2. Bond group update는 AtomsSceneRuntime가 제공하는 wrapper를 통해 처리한다.
        for (const std::string& bondKey : pendingBondGroups) {
            if (parent) {
                parent->updateBondGroupVTK(bondKey);
            }
            SPDLOG_DEBUG("Updated bond group: {}", bondKey);
        }

        // 3. 다음 batch를 받을 수 있도록 batch 상태와 pending set을 초기화한다.
        batchMode = false;
        pendingAtomGroups.clear();
        pendingBondGroups.clear();

        // 4. 모든 renderer 갱신을 마친 뒤 한 번만 render request를 보낸다.
        VtkViewer::Instance().RequestRender();

        // 5. batch 처리 시간을 계산하고 parent 성능 통계로 전달한다.
        auto batchEnd = std::chrono::high_resolution_clock::now();
        float duration = std::chrono::duration<float, std::milli>(batchEnd - batchStart).count();

        SPDLOG_INFO("Batch update completed - {} atom groups, {} bond groups in {:.2f}ms",
                   pendingAtomGroups.size(), pendingBondGroups.size(), duration);

        updatePerformanceStats(duration);

    } catch (const std::exception& e) {
        SPDLOG_ERROR("Error during batch update: {}", e.what());
        forceBatchEnd();
        throw;
    }
}

void BatchUpdateSystem::forceBatchEnd() {
    if (batchMode) {
        SPDLOG_WARN("Force ending batch mode due to error or abnormal condition");

        // pending 작업을 폐기하고 batch mode flag를 내려 호출자가 복구 가능한 상태로 돌아가게 한다.
        batchMode = false;
        pendingAtomGroups.clear();
        pendingBondGroups.clear();

        // 중간 update 실패 뒤에도 화면 상태가 갱신될 수 있도록 render request를 시도한다.
        try {
            VtkViewer::Instance().RequestRender();
        } catch (const std::exception& e) {
            SPDLOG_ERROR("Failed to render during force batch end: {}", e.what());
        }
    }
}

void BatchUpdateSystem::scheduleAtomGroupUpdate(const std::string& symbol) {
    if (batchMode) {
        // explicit batch 안에서는 symbol을 set에 모아 중복 renderer update를 제거한다.
        pendingAtomGroups.insert(symbol);
        SPDLOG_DEBUG("Scheduled unified atom group update: {}", symbol);
    } else {
        // batch 밖의 단일 update도 BatchGuard로 감싸 endBatch()와 같은 처리 경로를 사용한다.
        BatchGuard guard(this);
        pendingAtomGroups.insert(symbol);
        SPDLOG_DEBUG("Scheduled unified atom group update (single-item batch): {}", symbol);
    }
}

void BatchUpdateSystem::scheduleBondGroupUpdate(const std::string& bondKey) {
    if (batchMode) {
        // explicit batch 안에서는 bond key를 set에 모아 중복 renderer update를 제거한다.
        pendingBondGroups.insert(bondKey);
        SPDLOG_DEBUG("Scheduled bond group update: {}", bondKey);
    } else {
        // batch 밖의 단일 update도 BatchGuard로 감싸 endBatch()와 같은 처리 경로를 사용한다.
        BatchGuard guard(this);
        pendingBondGroups.insert(bondKey);
        SPDLOG_DEBUG("Scheduled bond group update (single-item batch): {}", bondKey);
    }
}

void BatchUpdateSystem::updatePerformanceStats(float duration) {
    // parent가 성능 통계 누적 위치를 소유하므로 batch system은 측정값만 전달한다.
    parent->updatePerformanceStatsInternal(duration,
                                           pendingAtomGroups.size(),
                                           pendingBondGroups.size());
}

BatchUpdateSystem::BatchGuard::BatchGuard(BatchUpdateSystem* sys)
    : system(sys) {
    // 외부 batch가 없을 때만 새 batch를 열어 scope 종료 시 닫을 책임을 갖는다.
    wasActivated = !sys->isBatchMode();
    if (wasActivated) {
        sys->beginBatch();
        SPDLOG_DEBUG("BatchGuard: Started new batch");
    } else {
        SPDLOG_DEBUG("BatchGuard: Using existing batch");
    }
}

BatchUpdateSystem::BatchGuard::~BatchGuard() {
    if (wasActivated && system) {
        try {
            // 이 guard가 시작한 batch만 닫는다. 외부 batch에 참여한 guard는 아무 작업도 하지 않는다.
            system->endBatch();
            SPDLOG_DEBUG("BatchGuard: Ended batch successfully");
        } catch (const std::exception& e) {
            SPDLOG_ERROR("Exception in BatchGuard destructor: {}", e.what());
            try {
                system->forceBatchEnd();
            } catch (...) {
                SPDLOG_CRITICAL("Failed to force end batch in BatchGuard destructor");
            }
        }
    }
}

} // namespace infrastructure
} // namespace atoms
