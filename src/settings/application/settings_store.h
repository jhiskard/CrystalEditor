/**
 * @file settings_store.h
 * @brief 문자열 기반 settings store port를 선언한다.
 *
 * @details Phase 2에서는 계약만 정의한다. localStorage, IDBFS, legacy
 * window_visibility.ini migration은 settings 분리 Phase까지 App에 남긴다.
 */
#pragma once

#include <optional>
#include <string>

namespace settings::application {

class ISettingsStore {
public:
    virtual ~ISettingsStore() = default;

    virtual std::optional<std::string> GetString(const std::string& key) = 0;
    virtual void SetString(const std::string& key, const std::string& value) = 0;
    virtual void Remove(const std::string& key) = 0;
};

} // namespace settings::application
