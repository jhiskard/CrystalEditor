/**
 * @file string_utils.cpp
 * @brief StringUtils namespace의 trim, case 변환, split, 숫자 판별 함수를 구현한다.
 *
 * @details 구현은 파일 확장자 정규화와 UNV line parsing에 필요한 최소 문자열 처리만 수행한다.
 * 구조화 파일별 parsing 정책, encoding 변환, locale-sensitive case folding은 호출부나 별도 parser가 담당한다.
 *
 * @warning std::transform/std::all_of와 ::tolower/::toupper/::isdigit을 사용한다. include chain을 정리할 때는
 * <algorithm>과 <cctype> 직접 include 보강 여부를 함께 점검한다.
 */
#include "string_utils.h"


std::string StringUtils::Trim(const std::string& str) {
    size_t first = str.find_first_not_of(" \t\n\r");
    if (first == std::string::npos) {
        return "";  // 문자열 전체가 공백이면 빈 문자열로 정규화한다.
    }
    size_t last = str.find_last_not_of(" \t\n\r");
    return str.substr(first, last - first + 1);
}

std::string StringUtils::TrimLeft(const std::string& str) {
    size_t first = str.find_first_not_of(" \t\n\r");
    if (first == std::string::npos) {
        return "";  // 문자열 전체가 공백이면 빈 문자열로 정규화한다.
    }
    return str.substr(first);
}

std::string StringUtils::TrimRight(const std::string& str) {
    size_t last = str.find_last_not_of(" \t\n\r");
    if (last == std::string::npos) {
        return "";
    }
    return str.substr(0, last + 1);
}

void StringUtils::ToLower(std::string& str) {
    std::transform(str.begin(), str.end(), str.begin(), ::tolower);
}

void StringUtils::ToUpper(std::string& str) {
    std::transform(str.begin(), str.end(), str.begin(), ::toupper);
}

std::vector<std::string> StringUtils::Split(const std::string& str, const std::string& delimiter) {
    std::vector<std::string> tokens;
    size_t start = 0;
    size_t end = str.find(delimiter, start);
    while (end != std::string::npos) {
        tokens.push_back(str.substr(start, end - start));
        start = end + delimiter.length();
        end = str.find(delimiter, start);
    }
    tokens.push_back(str.substr(start, end));
    return tokens;
}

bool StringUtils::IsNumber(const std::string& str) {
    return !str.empty() && std::all_of(str.begin(), str.end(), ::isdigit);
}
