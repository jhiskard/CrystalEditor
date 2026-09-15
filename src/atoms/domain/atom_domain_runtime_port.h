/**
 * @file atom_domain_runtime_port.h
 * @brief atoms domain workflow가 renderer/session facade에 직접 묶이지 않도록 하는 runtime port.
 *
 * @details P12-H에서는 atom/bond/cell/surrounding domain manager가 AtomsSceneRuntime concrete type을
 * 알지 않도록 이 port를 사용한다. 현재 구현체는 AtomsSceneRuntime이지만, P12-I에서 renderer/session
 * adapter로 옮길 수 있도록 호출면을 domain-facing 작업 단위로 고정한다.
 */
#pragma once

#include "color.h"

#include <cstdint>
#include <string>
#include <vector>

namespace atoms::domain {

enum class AtomType;

class AtomDomainRuntimePort {
public:
    virtual ~AtomDomainRuntimePort() = default;

    virtual bool isSurroundingsVisible() const = 0;
    virtual void setSurroundingsVisible(bool visible) = 0;

    virtual void beginBatch() = 0;
    virtual void endBatch() = 0;
    virtual bool isBatchMode() const = 0;
    virtual void scheduleAtomGroupUpdate(const std::string& symbol) = 0;
    virtual void scheduleBondGroupUpdate(const std::string& bondKey) = 0;

    virtual void initializeUnifiedAtomGroupVTK(const std::string& symbol, float radius) = 0;
    virtual void initializeBondGroupVTK(const std::string& bondTypeKey, float radius) = 0;
    virtual void updateBondGroupVTK(const std::string& bondTypeKey) = 0;
    virtual void clearAllBondGroupsVTK() = 0;
    virtual void RequestViewerRender() = 0;

    virtual void applyBondGroupThickness(float thickness) = 0;
    virtual void applyBondGroupOpacity(float opacity) = 0;

    virtual void createBondsForAtoms(
        const std::vector<uint32_t>& atomIds,
        bool includeOriginal,
        bool includeSurrounding,
        bool clearExisting) = 0;
    virtual void createAllBonds() = 0;
    virtual uint32_t generateUniqueBondId() = 0;
    virtual void resetBondIdCounter(uint32_t startId = 1) = 0;

    virtual void createAtomSphere(
        const char* symbol,
        const Color4f& color,
        float radius,
        const float position[3],
        AtomType atomType) = 0;

    virtual void clearUnitCell() = 0;
    virtual void createUnitCell(const float matrix[3][3]) = 0;
    virtual void createSurroundingAtoms() = 0;
    virtual void hideSurroundingAtoms() = 0;
};

class ScopedAtomDomainBatch {
public:
    explicit ScopedAtomDomainBatch(AtomDomainRuntimePort& port)
        : m_port(port) {
        m_port.beginBatch();
    }

    ~ScopedAtomDomainBatch() {
        m_port.endBatch();
    }

    ScopedAtomDomainBatch(const ScopedAtomDomainBatch&) = delete;
    ScopedAtomDomainBatch& operator=(const ScopedAtomDomainBatch&) = delete;

private:
    AtomDomainRuntimePort& m_port;
};

} // namespace atoms::domain
