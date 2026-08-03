/**
 * @file crystal_system.cpp
 * @brief Bravais 격자 유형과 결정계 간의 정적 매핑을 구현한다.
 */
#include "crystal_system.h"

namespace atoms {
namespace domain {

CrystalSystem CrystalSystemMapper::getCrystalSystem(BravaisLatticeType type) {
    // 14개 Bravais 격자를 결정계별로 묶어 단방향 매핑한다.
    switch (type) {
        case BravaisLatticeType::SIMPLE_CUBIC:
        case BravaisLatticeType::BODY_CENTERED_CUBIC:
        case BravaisLatticeType::FACE_CENTERED_CUBIC:
            return CrystalSystem::CUBIC;
            
        case BravaisLatticeType::SIMPLE_TETRAGONAL:
        case BravaisLatticeType::BODY_CENTERED_TETRAGONAL:
            return CrystalSystem::TETRAGONAL;
            
        case BravaisLatticeType::SIMPLE_ORTHORHOMBIC:
        case BravaisLatticeType::BODY_CENTERED_ORTHORHOMBIC:
        case BravaisLatticeType::FACE_CENTERED_ORTHORHOMBIC:
        case BravaisLatticeType::BASE_CENTERED_ORTHORHOMBIC:
            return CrystalSystem::ORTHORHOMBIC;
            
        case BravaisLatticeType::SIMPLE_MONOCLINIC:
        case BravaisLatticeType::BASE_CENTERED_MONOCLINIC:
            return CrystalSystem::MONOCLINIC;
            
        case BravaisLatticeType::TRICLINIC:
            return CrystalSystem::TRICLINIC;
            
        case BravaisLatticeType::RHOMBOHEDRAL:
            return CrystalSystem::RHOMBOHEDRAL;
            
        case BravaisLatticeType::HEXAGONAL:
            return CrystalSystem::HEXAGONAL;
            
        default:
            // 기존 호출부와의 호환성을 위해 알 수 없는 값은 최저 대칭계로 처리한다.
            return CrystalSystem::TRICLINIC;
    }
}

std::vector<BravaisLatticeType> CrystalSystemMapper::getLatticeTypes(CrystalSystem system) {
    std::vector<BravaisLatticeType> types;
    
    // 결정계를 기준으로 UI 표시 순서에 맞춘 Bravais 격자 목록을 구성한다.
    switch (system) {
        case CrystalSystem::CUBIC:
            types.push_back(BravaisLatticeType::SIMPLE_CUBIC);
            types.push_back(BravaisLatticeType::BODY_CENTERED_CUBIC);
            types.push_back(BravaisLatticeType::FACE_CENTERED_CUBIC);
            break;
            
        case CrystalSystem::TETRAGONAL:
            types.push_back(BravaisLatticeType::SIMPLE_TETRAGONAL);
            types.push_back(BravaisLatticeType::BODY_CENTERED_TETRAGONAL);
            break;
            
        case CrystalSystem::ORTHORHOMBIC:
            types.push_back(BravaisLatticeType::SIMPLE_ORTHORHOMBIC);
            types.push_back(BravaisLatticeType::BODY_CENTERED_ORTHORHOMBIC);
            types.push_back(BravaisLatticeType::FACE_CENTERED_ORTHORHOMBIC);
            types.push_back(BravaisLatticeType::BASE_CENTERED_ORTHORHOMBIC);
            break;
            
        case CrystalSystem::MONOCLINIC:
            types.push_back(BravaisLatticeType::SIMPLE_MONOCLINIC);
            types.push_back(BravaisLatticeType::BASE_CENTERED_MONOCLINIC);
            break;
            
        case CrystalSystem::TRICLINIC:
            types.push_back(BravaisLatticeType::TRICLINIC);
            break;
            
        case CrystalSystem::RHOMBOHEDRAL:
            types.push_back(BravaisLatticeType::RHOMBOHEDRAL);
            break;
            
        case CrystalSystem::HEXAGONAL:
            types.push_back(BravaisLatticeType::HEXAGONAL);
            break;
    }
    
    return types;
}

const char* CrystalSystemMapper::getCrystalSystemName(CrystalSystem system) {
    // UI와 로그에서 공통으로 사용하는 안정적인 영문 표시명을 반환한다.
    switch (system) {
        case CrystalSystem::CUBIC:
            return "Cubic";
        case CrystalSystem::TETRAGONAL:
            return "Tetragonal";
        case CrystalSystem::ORTHORHOMBIC:
            return "Orthorhombic";
        case CrystalSystem::MONOCLINIC:
            return "Monoclinic";
        case CrystalSystem::TRICLINIC:
            return "Triclinic";
        case CrystalSystem::RHOMBOHEDRAL:
            return "Rhombohedral";
        case CrystalSystem::HEXAGONAL:
            return "Hexagonal";
        default:
            return "Unknown";
    }
}

const char* CrystalSystemMapper::getSymmetryDescription(CrystalSystem system) {
    // 결정계별 축 조건과 대표 점군을 짧은 설명 문자열로 제공한다.
    switch (system) {
        case CrystalSystem::CUBIC:
            return "Highest symmetry: Three equal axes at 90° angles. "
                   "Point group symmetry: m3̄m (Oh).";
                   
        case CrystalSystem::TETRAGONAL:
            return "One unique axis (c) perpendicular to two equal axes (a = b). "
                   "Point group symmetry: 4/mmm (D4h).";
                   
        case CrystalSystem::ORTHORHOMBIC:
            return "Three mutually perpendicular axes of different lengths. "
                   "Point group symmetry: mmm (D2h).";
                   
        case CrystalSystem::MONOCLINIC:
            return "One unique axis (b) at an angle β to the other two axes. "
                   "Point group symmetry: 2/m (C2h).";
                   
        case CrystalSystem::TRICLINIC:
            return "Lowest symmetry: All axes and angles are different. "
                   "Point group symmetry: 1̄ (Ci).";
                   
        case CrystalSystem::RHOMBOHEDRAL:
            return "Three equal axes at equal angles (not 90°). "
                   "Point group symmetry: 3̄m (D3d).";
                   
        case CrystalSystem::HEXAGONAL:
            return "One unique axis (c) perpendicular to two equal axes at 120°. "
                   "Point group symmetry: 6/mmm (D6h).";
                   
        default:
            return "";
    }
}

} // namespace domain
} // namespace atoms
