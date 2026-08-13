#pragma once

/**
 * @file host_export_bridge.h
 * @brief Structure export와 integrate 요청을 host runtime으로 전달하는 file infrastructure adapter를 선언한다.
 *
 * @details Phase 1 리팩터링에서 FileLoader가 생성한 text payload를 VSCode WebView postMessage,
 * browser Blob download fallback, Next.js `/api/integrate-xsf` route로 넘기는 host bridge 책임을
 * 이 파일로 분리한다. FileLoader는 export 대상 선정과 text 생성만 담당한다.
 *
 * @warning VSCode extension host는 `{ type: 'exportFile', fileName, content }` message payload를
 * 기대하고, web workbench는 Blob download fallback과 `/api/integrate-xsf` route 계약을 사용한다.
 */

#include <string>

namespace file::infrastructure {

/**
 * @brief text payload를 현재 host에 맞는 파일 저장 경로로 전달한다.
 *
 * @param[in] fileName 저장 dialog 또는 download fallback에 사용할 파일명.
 * @param[in] content UTF-8 text payload.
 *
 * @post VSCode/WebView에서는 extension host postMessage를 우선 시도하고, 실패하거나 일반 browser이면
 * Blob download fallback을 실행한다.
 */
void DownloadTextFileToHost(const std::string& fileName, const std::string& content);

/**
 * @brief XSF text payload를 Next.js integrate API bridge로 POST한다.
 *
 * @param[in] fileName integrate 요청의 `X-File-Name` header로 전달할 파일명.
 * @param[in] content UTF-8 XSF text payload.
 */
void PostXsfToIntegrateApi(const std::string& fileName, const std::string& content);

} // namespace file::infrastructure
