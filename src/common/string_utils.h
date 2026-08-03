/**
 * @file string_utils.h
 * @brief 파일 로딩과 text parser에서 공유하는 기본 문자열 유틸리티 API를 선언한다.
 *
 * @details 이 헤더는 trim, ASCII 대소문자 변환, delimiter 기반 split, 숫자 문자열 판별
 * 함수를 제공한다. UNV line parsing과 파일 확장자 정규화처럼 여러 모듈에서 반복되는
 * 얇은 문자열 처리를 한 namespace에 모은다.
 *
 * @note StringUtils는 class가 아니라 namespace이다.
 * @warning 고급 tokenizer, 파일 포맷별 parsing 정책, Unicode/locale-sensitive 변환은
 * 이 파일의 책임이 아니다.
 */
#pragma once

// Standard library
#include <string>
#include <vector>


/**
 * @namespace StringUtils
 * @brief CrystalViewer 공통 문자열 helper 함수 묶음.
 *
 * @details 현재 호출부는 `file_loader.cpp`의 확장자 정규화와 `unv_reader.cpp`의 line trim,
 * numeric dataset id 판별에 집중되어 있다.
 */
namespace StringUtils {

/**
 * @brief 문자열 양끝의 공백 문자를 제거한다.
 *
 * @param[in] str 원본 문자열.
 * @return 앞뒤의 space, tab, LF, CR 문자를 제거한 새 문자열.
 *
 * @note 내부 공백은 유지한다.
 */
std::string Trim(const std::string& str);

/**
 * @brief 문자열 왼쪽의 공백 문자를 제거한다.
 *
 * @param[in] str 원본 문자열.
 * @return 왼쪽의 space, tab, LF, CR 문자를 제거한 새 문자열.
 */
std::string TrimLeft(const std::string& str);

/**
 * @brief 문자열 오른쪽의 공백 문자를 제거한다.
 *
 * @param[in] str 원본 문자열.
 * @return 오른쪽의 space, tab, LF, CR 문자를 제거한 새 문자열.
 */
std::string TrimRight(const std::string& str);

/**
 * @brief 문자열을 in-place로 소문자 변환한다.
 *
 * @param[in,out] str 변환할 문자열.
 *
 * @note 현재 구현은 C locale의 ::tolower를 쓰는 ASCII 중심 경로이다.
 */
void ToLower(std::string& str);

/**
 * @brief 문자열을 in-place로 대문자 변환한다.
 *
 * @param[in,out] str 변환할 문자열.
 *
 * @note 현재 구현은 C locale의 ::toupper를 쓰는 ASCII 중심 경로이다.
 */
void ToUpper(std::string& str);

/**
 * @brief delimiter 문자열을 기준으로 입력 문자열을 분리한다.
 *
 * @param[in] str 분리할 원본 문자열.
 * @param[in] delimiter 토큰 경계로 사용할 문자열.
 * @return delimiter를 제외한 token 목록. 끝의 빈 token도 보존된다.
 *
 * @warning delimiter가 빈 문자열이면 현재 구현은 진행할 수 없으므로 호출부에서 빈 delimiter를 넘기지 않는다.
 */
std::vector<std::string> Split(const std::string& str, const std::string& delimiter);

/**
 * @brief 문자열이 숫자 문자만 포함하는지 확인한다.
 *
 * @param[in] str 검사할 문자열.
 * @return 비어 있지 않고 모든 문자가 ::isdigit 기준 숫자이면 true.
 *
 * @note 부호, 소수점, 지수 표기, 앞뒤 공백은 숫자로 보지 않는다.
 */
bool IsNumber(const std::string& str);

}
