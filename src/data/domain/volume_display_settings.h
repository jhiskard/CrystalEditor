/**
 * @file volume_display_settings.h
 * @brief volume window/level 동기화 DTO를 선언한다.
 */
#pragma once

namespace data::domain {

/**
 * @brief Mesh volume display 설정 중 Data/Slice viewer가 공유하는 값.
 */
struct VolumeDisplaySettings {
    bool hasSyncedVolumeDisplaySettings = false; ///< volume 설정에서 동기화된 값인지 여부.
    double window = 0.0;                         ///< volume window.
    double level = 0.0;                          ///< volume level.
    double colorMidpoint = 0.5;                  ///< color transfer midpoint.
    double colorSharpness = 0.0;                 ///< color transfer sharpness.
    double dataMin = 0.0;                        ///< scalar 최솟값.
    double dataMax = 1.0;                        ///< scalar 최댓값.
};

} // namespace data::domain
