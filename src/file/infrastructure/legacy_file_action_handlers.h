/**
 * @file legacy_file_action_handlers.h
 * @brief FileActions를 legacy FileLoader compatibility facade에 연결한다.
 */
#pragma once

namespace file::infrastructure {

/**
 * @brief File application facade의 concrete legacy handlers를 설치한다.
 */
void InstallLegacyFileActionHandlers();

} // namespace file::infrastructure
