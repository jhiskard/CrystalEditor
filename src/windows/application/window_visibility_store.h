/**
 * @file window_visibility_store.h
 * @brief window visibility 설정 파일의 저장/복원 책임을 분리한다.
 *
 * @details Phase 4 책임 분리로 `/settings/window_visibility.ini` key 계약을 App에서
 * application helper로 이동한다. 파일 경로와 key 이름은 호출자가 넘기며, 이 class는
 * Phase 3 기준 key 순서와 legacy group key 해석을 보존한다.
 */
#pragma once

#include "../domain/window_state.h"

namespace windows::application {

/**
 * @brief WindowState를 기존 window_visibility.ini format으로 저장/복원한다.
 */
class WindowVisibilityStore {
public:
    /**
     * @brief Phase 3 key format으로 window visibility를 저장한다.
     *
     * @return 파일 쓰기에 성공하면 true.
     */
    static bool Save(const char* filePath, const windows::domain::WindowState& windowState);

    /**
     * @brief Phase 3 key format과 legacy group key를 읽어 window visibility를 복원한다.
     *
     * @return 파일 읽기에 성공하면 true. 파일이 없으면 false.
     */
    static bool Load(const char* filePath, windows::domain::WindowState& windowState);

    /**
     * @brief 설정 파일이 없을 때 사용할 기본 window visibility를 적용한다.
     */
    static void ApplyDefaultVisibility(windows::domain::WindowState& windowState);
};

} // namespace windows::application
