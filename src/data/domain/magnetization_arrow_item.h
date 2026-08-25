/**
 * @file magnetization_arrow_item.h
 * @brief ModelTree와 viewer가 공유하는 magnetization arrow DTO를 선언한다.
 */
#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace data::domain {

/**
 * @brief 단일 atom magnetization arrow 표시 항목.
 */
struct MagnetizationArrowEntry {
    uint32_t atomId = 0;          ///< 표시/숨김 상태를 추적하는 atom id.
    std::string element;          ///< element symbol.
    std::string label;            ///< UI label.
    bool visible = true;          ///< 이 atom의 arrow 표시 여부.
    bool isSurrounding = false;   ///< surrounding atom sample 여부.
    uint32_t originalAtomId = 0;  ///< surrounding sample의 원본 atom id.
};

/**
 * @brief 원본 atom과 주변 atom arrow를 묶은 tree 항목.
 */
struct MagnetizationArrowTreeEntry {
    MagnetizationArrowEntry original;              ///< tree root atom.
    bool hasOriginalArrow = false;                 ///< 원본 atom arrow 존재 여부.
    std::vector<MagnetizationArrowEntry> surrounding; ///< surrounding arrow 목록.
};

/**
 * @brief element symbol 기준 magnetization arrow 그룹.
 */
struct MagnetizationArrowElementGroupEntry {
    std::string element;                           ///< element symbol.
    std::vector<MagnetizationArrowTreeEntry> atoms; ///< atom tree 목록.
};

} // namespace data::domain
