/**
 * @file rho_file_parser.h
 * @brief 현재 활성 코드 경로에서 참조되지 않는 legacy RHO 파일 파서 선언.
 *
 * 2026-07-30 기준 `src` 트리에서 `RhoFileParser`, `RhoParseResult` 또는
 * `rho_file_parser` 참조는 이 파일 외에는 발견되지 않았다. 기능 복구 또는
 * 삭제 여부를 결정하기 전까지 보존용 헤더로 남겨 둔다.
 */
namespace atoms {
namespace infrastructure {

struct RhoParseResult {
    bool success;
    std::string errorMessage;
    domain::ChargeDensityData data;
};

class RhoFileParser {
public:
    static RhoParseResult parse(const std::string& filePath);
    
private:
    static RhoParseResult parseVASP(const std::string& filePath);
    static RhoParseResult parseQE(const std::string& filePath);
    static RhoParseResult parseSIESTA(const std::string& filePath);
};

} // namespace infrastructure
} // namespace atoms
