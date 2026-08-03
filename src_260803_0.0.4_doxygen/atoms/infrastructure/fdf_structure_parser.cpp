/**
 * @file fdf_structure_parser.cpp
 * @brief SIESTA FDF 구조 입력 파서 구현.
 */
#include "fdf_structure_parser.h"

#include "../domain/element_database.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cctype>
#include <fstream>
#include <limits>
#include <set>
#include <sstream>
#include <stdexcept>
#include <unordered_map>

namespace atoms {
namespace infrastructure {

namespace {

/// Bohr 단위를 Angstrom으로 변환하는 계수.
constexpr float kBohrToAngstrom = 0.529177210903f;

/// 슈퍼셀 확장으로 생성할 수 있는 최대 원자 수 안전 한계.
constexpr size_t kMaxExpandedFdfAtoms = 200000;

/// 정수 슈퍼셀 행렬의 내부 좌표 판정에 사용하는 허용 오차.
constexpr double kMatrixEpsilon = 1.0e-8;

/**
 * @brief FDF 한 줄짜리 스칼라 라벨의 토큰과 리다이렉션 여부.
 */
struct ScalarEntry {
    /// 라벨 뒤에 이어지는 값 토큰 목록.
    std::vector<std::string> tokens;

    /// `< file` 형식의 외부 파일 참조 여부.
    bool redirected = false;
};

/**
 * @brief `%block`으로 선언된 FDF 블럭의 내용과 리다이렉션 여부.
 */
struct BlockEntry {
    /// 블럭 내부의 주석 제거 후 비어 있지 않은 줄 목록.
    std::vector<std::string> lines;

    /// `%block label < file` 형식의 외부 파일 참조 여부.
    bool redirected = false;
};

/**
 * @brief FDF 입력을 정규화된 라벨별 스칼라/블럭으로 1차 분류한 문서 모델.
 */
struct ParsedFdfDocument {
    /// 정규화 라벨을 키로 하는 스칼라 항목 맵.
    std::unordered_map<std::string, ScalarEntry> scalars;

    /// 정규화 라벨을 키로 하는 블럭 항목 맵.
    std::unordered_map<std::string, BlockEntry> blocks;

    /// `%include` 지시자가 발견되었는지 여부.
    bool hasInclude = false;
};

/**
 * @brief ChemicalSpeciesLabel의 종 인덱스에 연결되는 원자 번호와 라벨.
 */
struct SpeciesInfo {
    /// 원자 번호. ghost species는 절댓값으로 보정된다.
    int atomicNumber = 0;

    /// 원자 번호로 원소 기호를 찾지 못할 때 사용할 종 라벨.
    std::string label;
};

/**
 * @brief AtomicCoordinatesFormat 값을 내부 변환 경로로 분류한다.
 */
enum class CoordinateFormat {
    Angstrom,
    Bohr,
    LatticeConstant,
    Fractional
};

/**
 * @brief AtomicCoordinatesOrigin에서 지정 가능한 원점 보정 방식.
 */
enum class OriginMode {
    None,
    Explicit,
    Cop,
    Com,
    Min
};

/**
 * @brief 원점 보정 방식, 적용 축, 명시적 이동 벡터를 함께 보관한다.
 */
struct AtomicOrigin {
    /// 적용할 원점 보정 방식.
    OriginMode mode = OriginMode::None;

    /// X/Y/Z 축별 보정 적용 여부.
    bool axes[3] = {true, true, true};

    /// 명시적 원점 보정에서 사용할 Angstrom 단위 이동 벡터.
    float shift[3] = {0.0f, 0.0f, 0.0f};
};

/**
 * @brief 문자열 앞뒤 공백과 줄 끝 문자를 제거한다.
 * @param value 정리할 문자열.
 * @return 앞뒤 공백이 제거된 문자열.
 */
std::string trim(const std::string& value) {
    const size_t first = value.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) {
        return "";
    }
    const size_t last = value.find_last_not_of(" \t\r\n");
    return value.substr(first, last - first + 1);
}

/**
 * @brief 문자열을 소문자 복사본으로 변환한다.
 * @param value 변환할 문자열.
 * @return 소문자로 변환된 문자열.
 */
std::string toLowerCopy(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return value;
}

/**
 * @brief FDF 라벨 비교를 위해 구분자와 대소문자 차이를 제거한다.
 * @param value 정규화할 라벨.
 * @return 소문자와 영숫자 중심으로 정규화된 라벨.
 */
std::string normalizeFdfLabel(const std::string& value) {
    std::string normalized;
    normalized.reserve(value.size());
    for (char ch : value) {
        if (ch == '-' || ch == '_' || ch == '.') {
            continue;
        }
        normalized.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(ch))));
    }
    return normalized;
}

/**
 * @brief FDF 줄에서 `#` 뒤 주석 영역을 제거한다.
 * @param line 원본 입력 줄.
 * @return 주석이 제거된 줄.
 */
std::string stripComment(const std::string& line) {
    const size_t comment = line.find('#');
    return comment == std::string::npos ? line : line.substr(0, comment);
}

/**
 * @brief 공백으로 구분된 FDF 줄을 토큰 목록으로 나눈다.
 * @param line 토큰화할 줄.
 * @return 공백 토큰 목록.
 */
std::vector<std::string> splitTokens(const std::string& line) {
    std::vector<std::string> tokens;
    std::istringstream iss(line);
    std::string token;
    while (iss >> token) {
        tokens.push_back(token);
    }
    return tokens;
}

/**
 * @brief 토큰이 FDF 외부 파일 리다이렉션 표기인지 확인한다.
 * @param token 검사할 토큰.
 * @return `<`로 시작하는 리다이렉션 토큰이면 true.
 */
bool isRedirectToken(const std::string& token) {
    return token == "<" || (!token.empty() && token.front() == '<');
}

/**
 * @brief 지정 위치 이후 토큰 목록에 리다이렉션 표기가 있는지 확인한다.
 * @param tokens 검사할 토큰 목록.
 * @param start 검사 시작 인덱스.
 * @return 리다이렉션 표기가 있으면 true.
 */
bool hasRedirect(const std::vector<std::string>& tokens, size_t start = 0) {
    for (size_t i = start; i < tokens.size(); ++i) {
        if (isRedirectToken(tokens[i])) {
            return true;
        }
    }
    return false;
}

/**
 * @brief 현재 파서가 직접 해석하는 구조 관련 FDF 라벨인지 확인한다.
 * @param normalized 정규화된 FDF 라벨.
 * @return 구조 파싱에 필요한 라벨이면 true.
 */
bool isStructuralLabel(const std::string& normalized) {
    return normalized == "numberofatoms" ||
           normalized == "numberofspecies" ||
           normalized == "chemicalspecieslabel" ||
           normalized == "latticeconstant" ||
           normalized == "latticevectors" ||
           normalized == "atomiccoordinatesformat" ||
           normalized == "atomiccoordinatesandatomicspecies" ||
           normalized == "atomiccoordinatesorigin" ||
           normalized == "supercell" ||
           normalized == "zmatrix";
}

/**
 * @brief FDF 실수 표기를 float 값으로 변환한다.
 * @param token 변환할 토큰.
 * @param out 변환 결과를 저장할 값.
 * @return 토큰 전체를 실수로 변환했으면 true.
 */
bool parseFdfFloat(std::string token, float& out) {
    for (char& ch : token) {
        if (ch == 'D' || ch == 'd') {
            ch = 'e';
        }
    }
    try {
        size_t consumed = 0;
        out = std::stof(token, &consumed);
        return consumed == token.size();
    } catch (...) {
        return false;
    }
}

/**
 * @brief 정수 토큰을 int 값으로 변환한다.
 * @param token 변환할 토큰.
 * @param out 변환 결과를 저장할 값.
 * @return 토큰 전체를 정수로 변환했으면 true.
 */
bool parseInteger(const std::string& token, int& out) {
    if (token.empty()) {
        return false;
    }
    try {
        size_t consumed = 0;
        out = std::stoi(token, &consumed);
        return consumed == token.size();
    } catch (...) {
        return false;
    }
}

/**
 * @brief 실수 토큰을 변환하고 실패 시 문맥이 포함된 예외를 던진다.
 * @param token 변환할 토큰.
 * @param what 오류 메시지에 표시할 값의 의미.
 * @return 변환된 float 값.
 */
float parseFloatOrThrow(const std::string& token, const std::string& what) {
    float value = 0.0f;
    if (!parseFdfFloat(token, value)) {
        throw std::runtime_error("Invalid FDF " + what + ": " + token);
    }
    return value;
}

/**
 * @brief 정수 토큰을 변환하고 실패 시 문맥이 포함된 예외를 던진다.
 * @param token 변환할 토큰.
 * @param what 오류 메시지에 표시할 값의 의미.
 * @return 변환된 int 값.
 */
int parseIntOrThrow(const std::string& token, const std::string& what) {
    int value = 0;
    if (!parseInteger(token, value)) {
        throw std::runtime_error("Invalid FDF " + what + ": " + token);
    }
    return value;
}

/**
 * @brief 원자 번호를 표준 원소 기호로 변환한다.
 * @param atomicNumber 원자 번호.
 * @return 유효한 원자 번호이면 원소 기호, 아니면 빈 문자열.
 */
const char* symbolFromAtomicNumber(int atomicNumber) {
    static const char* symbols[] = {
        "", "H", "He", "Li", "Be", "B", "C", "N", "O", "F", "Ne",
        "Na", "Mg", "Al", "Si", "P", "S", "Cl", "Ar", "K", "Ca",
        "Sc", "Ti", "V", "Cr", "Mn", "Fe", "Co", "Ni", "Cu", "Zn",
        "Ga", "Ge", "As", "Se", "Br", "Kr", "Rb", "Sr", "Y", "Zr",
        "Nb", "Mo", "Tc", "Ru", "Rh", "Pd", "Ag", "Cd", "In", "Sn",
        "Sb", "Te", "I", "Xe", "Cs", "Ba", "La", "Ce", "Pr", "Nd",
        "Pm", "Sm", "Eu", "Gd", "Tb", "Dy", "Ho", "Er", "Tm", "Yb",
        "Lu", "Hf", "Ta", "W", "Re", "Os", "Ir", "Pt", "Au", "Hg",
        "Tl", "Pb", "Bi", "Po", "At", "Rn", "Fr", "Ra", "Ac", "Th",
        "Pa", "U", "Np", "Pu", "Am", "Cm", "Bk", "Cf", "Es", "Fm",
        "Md", "No", "Lr", "Rf", "Db", "Sg", "Bh", "Hs", "Mt", "Ds",
        "Rg", "Cn", "Nh", "Fl", "Mc", "Lv", "Ts", "Og"
    };
    const int count = static_cast<int>(sizeof(symbols) / sizeof(symbols[0]));
    if (atomicNumber <= 0 || atomicNumber >= count) {
        return "";
    }
    return symbols[atomicNumber];
}

/**
 * @brief FDF 입력을 스칼라 라벨과 `%block` 라벨로 1차 파싱한다.
 * @param stream 읽을 입력 스트림.
 * @return 정규화된 라벨 맵으로 구성된 FDF 문서 모델.
 */
ParsedFdfDocument parseDocument(std::istream& stream) {
    ParsedFdfDocument doc;
    std::string line;

    // 입력을 줄 단위로 읽으면서 주석과 빈 줄을 제거해 FDF 유효 레코드만 남긴다.
    while (std::getline(stream, line)) {
        const std::string cleaned = trim(stripComment(line));
        if (cleaned.empty()) {
            continue;
        }

        std::vector<std::string> tokens = splitTokens(cleaned);
        if (tokens.empty()) {
            continue;
        }

        // `%include`는 외부 파일을 열지 않고 존재 여부만 기록한다.
        const std::string firstLower = toLowerCopy(tokens[0]);
        if (firstLower == "%include") {
            doc.hasInclude = true;
            continue;
        }

        // `%block`은 종료 지시자까지 내부 줄을 수집하되, 리다이렉션 블럭은 내용 읽기를 생략한다.
        if (firstLower == "%block") {
            if (tokens.size() < 2) {
                continue;
            }

            const std::string key = normalizeFdfLabel(tokens[1]);
            BlockEntry block;
            block.redirected = hasRedirect(tokens, 2);

            if (!block.redirected) {
                std::string blockLine;
                while (std::getline(stream, blockLine)) {
                    const std::string blockCleaned = trim(stripComment(blockLine));
                    if (blockCleaned.empty()) {
                        continue;
                    }
                    const auto blockTokens = splitTokens(blockCleaned);
                    if (!blockTokens.empty() &&
                        toLowerCopy(blockTokens[0]) == "%endblock") {
                        break;
                    }
                    block.lines.push_back(blockCleaned);
                }
            }

            if (doc.blocks.find(key) == doc.blocks.end()) {
                doc.blocks.emplace(key, std::move(block));
            }
            continue;
        }

        // 일반 라벨은 첫 번째 등장만 보존해 이후 구조 파싱 단계에서 조회한다.
        const std::string key = normalizeFdfLabel(tokens[0]);
        if (doc.scalars.find(key) == doc.scalars.end()) {
            ScalarEntry scalar;
            scalar.redirected = hasRedirect(tokens, 1);
            if (tokens.size() > 1) {
                scalar.tokens.assign(tokens.begin() + 1, tokens.end());
            }
            doc.scalars.emplace(key, std::move(scalar));
        }
    }

    return doc;
}

/**
 * @brief 정규화된 라벨에 해당하는 스칼라 항목을 찾는다.
 * @param doc 1차 파싱된 FDF 문서.
 * @param key 정규화된 FDF 라벨.
 * @return 항목 포인터, 없으면 nullptr.
 */
const ScalarEntry* findScalar(const ParsedFdfDocument& doc, const std::string& key) {
    const auto it = doc.scalars.find(key);
    return it == doc.scalars.end() ? nullptr : &it->second;
}

/**
 * @brief 정규화된 라벨에 해당하는 블럭 항목을 찾는다.
 * @param doc 1차 파싱된 FDF 문서.
 * @param key 정규화된 FDF 라벨.
 * @return 항목 포인터, 없으면 nullptr.
 */
const BlockEntry* findBlock(const ParsedFdfDocument& doc, const std::string& key) {
    const auto it = doc.blocks.find(key);
    return it == doc.blocks.end() ? nullptr : &it->second;
}

/**
 * @brief 구조 스칼라 라벨의 외부 파일 리다이렉션 사용을 거부한다.
 * @param entry 검사할 스칼라 항목.
 * @param label 오류 메시지에 표시할 정규화 라벨.
 */
void failIfRedirected(const ScalarEntry* entry, const std::string& label) {
    if (entry && entry->redirected && isStructuralLabel(label)) {
        throw std::runtime_error("FDF structural label uses unsupported file redirect: " + label);
    }
}

/**
 * @brief 구조 블럭 라벨의 외부 파일 리다이렉션 사용을 거부한다.
 * @param entry 검사할 블럭 항목.
 * @param label 오류 메시지에 표시할 정규화 라벨.
 */
void failIfRedirected(const BlockEntry* entry, const std::string& label) {
    if (entry && entry->redirected && isStructuralLabel(label)) {
        throw std::runtime_error("FDF structural block uses unsupported file redirect: " + label);
    }
}

/**
 * @brief FDF 길이 단위를 Angstrom 변환 계수로 변환한다.
 * @param unit 단위 토큰. 비어 있으면 변환하지 않는다.
 * @return Angstrom 변환 계수.
 */
float lengthUnitFactorToAngstrom(const std::string& unit) {
    if (unit.empty()) {
        return 1.0f;
    }

    const std::string normalized = normalizeFdfLabel(unit);
    if (normalized == "ang" || normalized == "angstrom" || normalized == "a") {
        return 1.0f;
    }
    if (normalized == "bohr" || normalized == "au") {
        return kBohrToAngstrom;
    }

    throw std::runtime_error("Unsupported FDF length unit: " + unit);
}

/**
 * @brief LatticeConstant 값을 Angstrom 단위로 파싱한다.
 * @param doc 1차 파싱된 FDF 문서.
 * @return Angstrom 단위 격자 상수. 라벨 생략 시 1.0.
 */
float parseLatticeConstantAng(const ParsedFdfDocument& doc) {
    const ScalarEntry* entry = findScalar(doc, "latticeconstant");
    failIfRedirected(entry, "latticeconstant");
    if (!entry) {
        return 1.0f;
    }
    if (entry->tokens.empty()) {
        throw std::runtime_error("Missing FDF LatticeConstant value");
    }

    // 값 뒤에 단위가 붙으면 지원 단위만 Angstrom 계수로 변환한다.
    const float value = parseFloatOrThrow(entry->tokens[0], "LatticeConstant");
    if (value <= 0.0f) {
        throw std::runtime_error("FDF LatticeConstant must be positive");
    }
    const std::string unit = entry->tokens.size() > 1 ? entry->tokens[1] : "";
    return value * lengthUnitFactorToAngstrom(unit);
}

/**
 * @brief 선택적인 음수가 아닌 정수 스칼라 값을 파싱한다.
 * @param doc 1차 파싱된 FDF 문서.
 * @param key 정규화된 FDF 라벨.
 * @return 값이 있으면 파싱된 정수, 없으면 -1.
 */
int parseOptionalPositiveInt(const ParsedFdfDocument& doc, const std::string& key) {
    const ScalarEntry* entry = findScalar(doc, key);
    failIfRedirected(entry, key);
    if (!entry) {
        return -1;
    }
    if (entry->tokens.empty()) {
        throw std::runtime_error("Missing FDF integer value for " + key);
    }
    const int value = parseIntOrThrow(entry->tokens[0], key);
    if (value < 0) {
        throw std::runtime_error("FDF integer value cannot be negative: " + key);
    }
    return value;
}

/**
 * @brief ChemicalSpeciesLabel 블럭을 종 인덱스 맵으로 변환한다.
 * @param doc 1차 파싱된 FDF 문서.
 * @param result 경고를 누적할 결과 객체.
 * @return 종 인덱스를 키로 하는 종 정보 맵.
 */
std::unordered_map<int, SpeciesInfo> parseSpecies(
    const ParsedFdfDocument& doc,
    FdfStructure& result) {
    // 구조 입력에서 원자 번호와 종 라벨을 연결하는 필수 블럭을 찾는다.
    const BlockEntry* block = findBlock(doc, "chemicalspecieslabel");
    failIfRedirected(block, "chemicalspecieslabel");
    if (!block) {
        throw std::runtime_error("Missing FDF ChemicalSpeciesLabel block");
    }

    // 각 줄의 species index, atomic number, label을 파싱하고 ghost species는 기본 원소로 표시한다.
    std::unordered_map<int, SpeciesInfo> species;
    for (const auto& line : block->lines) {
        const auto tokens = splitTokens(line);
        if (tokens.empty()) {
            continue;
        }
        if (tokens.size() < 3) {
            throw std::runtime_error("Invalid FDF ChemicalSpeciesLabel line: " + line);
        }

        const int index = parseIntOrThrow(tokens[0], "species index");
        int atomicNumber = parseIntOrThrow(tokens[1], "atomic number");
        if (index <= 0) {
            throw std::runtime_error("FDF species index must be positive: " + line);
        }
        if (atomicNumber < 0) {
            result.warnings.push_back("FDF ghost species are rendered as their base element: " + line);
            atomicNumber = std::abs(atomicNumber);
        }

        SpeciesInfo info;
        info.atomicNumber = atomicNumber;
        info.label = tokens[2];
        species[index] = info;
    }

    // 선택적인 NumberOfSpecies 선언이 실제 블럭 크기와 다른 경우 경고만 남긴다.
    if (species.empty()) {
        throw std::runtime_error("FDF ChemicalSpeciesLabel block is empty");
    }

    const int expectedSpecies = parseOptionalPositiveInt(doc, "numberofspecies");
    if (expectedSpecies >= 0 &&
        expectedSpecies != static_cast<int>(species.size())) {
        result.warnings.push_back("FDF NumberOfSpecies does not match ChemicalSpeciesLabel count");
    }

    return species;
}

/**
 * @brief 종 정보를 렌더링 가능한 원소 기호 또는 라벨로 변환한다.
 * @param species 변환할 종 정보.
 * @return 원소 기호를 찾으면 표준 기호, 아니면 라벨 또는 "X".
 */
std::string speciesSymbol(const SpeciesInfo& species) {
    const char* symbol = symbolFromAtomicNumber(species.atomicNumber);
    if (symbol && *symbol) {
        return symbol;
    }
    return species.label.empty() ? "X" : species.label;
}

/**
 * @brief LatticeVectors 블럭을 Angstrom 단위 셀 벡터로 변환한다.
 * @param doc 1차 파싱된 FDF 문서.
 * @param latticeConstantAng Angstrom 단위 LatticeConstant.
 * @param cell 변환된 3x3 셀 벡터 출력.
 */
void parseCell(
    const ParsedFdfDocument& doc,
    float latticeConstantAng,
    float cell[3][3]) {
    // FDF 구조 표시에는 명시적인 LatticeVectors 블럭이 필요하다.
    const BlockEntry* block = findBlock(doc, "latticevectors");
    failIfRedirected(block, "latticevectors");
    if (!block) {
        throw std::runtime_error("Missing FDF LatticeVectors block");
    }
    if (block->lines.size() < 3) {
        throw std::runtime_error("FDF LatticeVectors block must have three vectors");
    }

    // 각 격자 성분은 LatticeConstant 배율을 곱해 최종 Angstrom 단위로 저장한다.
    for (int i = 0; i < 3; ++i) {
        const auto tokens = splitTokens(block->lines[static_cast<size_t>(i)]);
        if (tokens.size() < 3) {
            throw std::runtime_error("Invalid FDF LatticeVectors line: " + block->lines[static_cast<size_t>(i)]);
        }
        for (int j = 0; j < 3; ++j) {
            cell[i][j] = parseFloatOrThrow(tokens[static_cast<size_t>(j)], "lattice vector") *
                latticeConstantAng;
        }
    }
}

/**
 * @brief AtomicCoordinatesFormat 값을 내부 좌표 변환 형식으로 해석한다.
 * @param doc 1차 파싱된 FDF 문서.
 * @return 좌표 변환 형식. 생략 시 FDF 기본값인 Bohr.
 */
CoordinateFormat parseCoordinateFormat(const ParsedFdfDocument& doc) {
    const ScalarEntry* entry = findScalar(doc, "atomiccoordinatesformat");
    failIfRedirected(entry, "atomiccoordinatesformat");
    if (!entry || entry->tokens.empty()) {
        return CoordinateFormat::Bohr;
    }

    const std::string normalized = normalizeFdfLabel(entry->tokens[0]);
    if (normalized == "ang" || normalized == "notscaledcartesianang") {
        return CoordinateFormat::Angstrom;
    }
    if (normalized == "bohr" || normalized == "notscaledcartesianbohr") {
        return CoordinateFormat::Bohr;
    }
    if (normalized == "latticeconstant" || normalized == "scaledcartesian") {
        return CoordinateFormat::LatticeConstant;
    }
    if (normalized == "fractional" || normalized == "scaledbylatticevectors") {
        return CoordinateFormat::Fractional;
    }

    throw std::runtime_error("Unsupported FDF AtomicCoordinatesFormat: " + entry->tokens[0]);
}

/**
 * @brief FDF 좌표 벡터를 Angstrom 단위 Cartesian 좌표로 변환한다.
 * @param raw 입력 좌표 벡터.
 * @param format AtomicCoordinatesFormat에서 해석한 좌표 형식.
 * @param cell Angstrom 단위 기본 셀 벡터.
 * @param latticeConstantAng Angstrom 단위 LatticeConstant.
 * @param explicitUnit 좌표 줄 또는 원점 값에 직접 붙은 길이 단위.
 * @param out 변환된 Cartesian 좌표 출력.
 */
void convertVectorToCartesian(
    const float raw[3],
    CoordinateFormat format,
    const float cell[3][3],
    float latticeConstantAng,
    const std::string& explicitUnit,
    float out[3]) {
    // 명시 단위가 있으면 Cartesian 좌표에서만 허용하고 좌표 형식 기본 단위보다 우선한다.
    if (!explicitUnit.empty()) {
        if (format == CoordinateFormat::Fractional ||
            format == CoordinateFormat::LatticeConstant) {
            throw std::runtime_error("FDF explicit coordinate unit is only supported for Cartesian coordinates");
        }
        const float factor = lengthUnitFactorToAngstrom(explicitUnit);
        out[0] = raw[0] * factor;
        out[1] = raw[1] * factor;
        out[2] = raw[2] * factor;
        return;
    }

    // 명시 단위가 없으면 AtomicCoordinatesFormat별 기본 규칙으로 Cartesian 좌표를 만든다.
    switch (format) {
    case CoordinateFormat::Angstrom:
        out[0] = raw[0];
        out[1] = raw[1];
        out[2] = raw[2];
        return;
    case CoordinateFormat::Bohr:
        out[0] = raw[0] * kBohrToAngstrom;
        out[1] = raw[1] * kBohrToAngstrom;
        out[2] = raw[2] * kBohrToAngstrom;
        return;
    case CoordinateFormat::LatticeConstant:
        out[0] = raw[0] * latticeConstantAng;
        out[1] = raw[1] * latticeConstantAng;
        out[2] = raw[2] * latticeConstantAng;
        return;
    case CoordinateFormat::Fractional:
        out[0] = raw[0] * cell[0][0] + raw[1] * cell[1][0] + raw[2] * cell[2][0];
        out[1] = raw[0] * cell[0][1] + raw[1] * cell[1][1] + raw[2] * cell[2][1];
        out[2] = raw[0] * cell[0][2] + raw[1] * cell[1][2] + raw[2] * cell[2][2];
        return;
    }
}

/**
 * @brief AtomicCoordinatesAndAtomicSpecies 블럭을 원자 목록으로 변환한다.
 * @param doc 1차 파싱된 FDF 문서.
 * @param species ChemicalSpeciesLabel에서 만든 종 인덱스 맵.
 * @param format 좌표 변환 형식.
 * @param baseCell Angstrom 단위 기본 셀 벡터.
 * @param latticeConstantAng Angstrom 단위 LatticeConstant.
 * @param result 경고를 누적할 결과 객체.
 * @return Angstrom 단위 Cartesian 원자 목록.
 */
std::vector<FdfStructure::Atom> parseAtoms(
    const ParsedFdfDocument& doc,
    const std::unordered_map<int, SpeciesInfo>& species,
    CoordinateFormat format,
    const float baseCell[3][3],
    float latticeConstantAng,
    FdfStructure& result) {
    // 원자 좌표와 species index가 함께 들어 있는 필수 블럭을 찾는다.
    const BlockEntry* block = findBlock(doc, "atomiccoordinatesandatomicspecies");
    failIfRedirected(block, "atomiccoordinatesandatomicspecies");
    if (!block) {
        throw std::runtime_error("Missing FDF AtomicCoordinatesAndAtomicSpecies block");
    }

    // 좌표 세 성분과 species index를 파싱한 뒤 종 정보를 실제 표시 기호로 매핑한다.
    std::vector<FdfStructure::Atom> atoms;
    atoms.reserve(block->lines.size());
    for (const auto& line : block->lines) {
        const auto tokens = splitTokens(line);
        if (tokens.empty()) {
            continue;
        }
        if (tokens.size() < 4) {
            throw std::runtime_error("Invalid FDF AtomicCoordinatesAndAtomicSpecies line: " + line);
        }

        float raw[3] = {
            parseFloatOrThrow(tokens[0], "atomic coordinate"),
            parseFloatOrThrow(tokens[1], "atomic coordinate"),
            parseFloatOrThrow(tokens[2], "atomic coordinate")
        };
        const int speciesIndex = parseIntOrThrow(tokens[3], "atomic species index");
        const auto speciesIt = species.find(speciesIndex);
        if (speciesIt == species.end()) {
            throw std::runtime_error("FDF atom references unknown species index: " + tokens[3]);
        }

        FdfStructure::Atom atom;
        atom.symbol = speciesSymbol(speciesIt->second);
        convertVectorToCartesian(raw, format, baseCell, latticeConstantAng, "", atom.cartesian);
        atoms.push_back(std::move(atom));
    }

    // 선택적인 NumberOfAtoms 선언은 불일치해도 구조 표시는 가능하므로 경고로 남긴다.
    if (atoms.empty()) {
        throw std::runtime_error("FDF AtomicCoordinatesAndAtomicSpecies block has no atoms");
    }

    const int expectedAtoms = parseOptionalPositiveInt(doc, "numberofatoms");
    if (expectedAtoms >= 0 && expectedAtoms != static_cast<int>(atoms.size())) {
        result.warnings.push_back("FDF NumberOfAtoms does not match AtomicCoordinatesAndAtomicSpecies count");
    }

    return atoms;
}

/**
 * @brief AtomicCoordinatesOrigin의 축 접미사를 X/Y/Z 적용 마스크로 변환한다.
 * @param suffix `cop-xz` 같은 원점 모드 뒤 축 접미사.
 * @param axes 변환된 축별 적용 여부.
 */
void setAxisMask(const std::string& suffix, bool axes[3]) {
    axes[0] = false;
    axes[1] = false;
    axes[2] = false;
    if (suffix.empty()) {
        axes[0] = axes[1] = axes[2] = true;
        return;
    }
    for (char ch : suffix) {
        const char upper = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
        if (upper == 'X') {
            axes[0] = true;
        } else if (upper == 'Y') {
            axes[1] = true;
        } else if (upper == 'Z') {
            axes[2] = true;
        } else {
            throw std::runtime_error("Invalid FDF AtomicCoordinatesOrigin axis suffix: " + suffix);
        }
    }
}

/**
 * @brief AtomicCoordinatesOrigin 값을 원점 보정 규칙으로 파싱한다.
 * @param doc 1차 파싱된 FDF 문서.
 * @param format 좌표 변환 형식.
 * @param baseCell Angstrom 단위 기본 셀 벡터.
 * @param latticeConstantAng Angstrom 단위 LatticeConstant.
 * @return 원점 보정 방식과 적용 축/이동 벡터.
 */
AtomicOrigin parseAtomicOrigin(
    const ParsedFdfDocument& doc,
    CoordinateFormat format,
    const float baseCell[3][3],
    float latticeConstantAng) {
    AtomicOrigin origin;

    // AtomicCoordinatesOrigin이 없으면 보정하지 않는 기본 상태를 반환한다.
    const ScalarEntry* entry = findScalar(doc, "atomiccoordinatesorigin");
    failIfRedirected(entry, "atomiccoordinatesorigin");
    if (!entry || entry->tokens.empty()) {
        return origin;
    }

    // COP/COM/MIN 계열은 좌표 값 없이 원자 집합에서 자동 보정 벡터를 계산한다.
    const std::string first = entry->tokens[0];
    const std::string lower = toLowerCopy(first);
    const size_t dash = lower.find('-');
    const std::string modePart = dash == std::string::npos ? lower : lower.substr(0, dash);
    const std::string suffix = dash == std::string::npos ? "" : lower.substr(dash + 1);
    const std::string normalizedMode = normalizeFdfLabel(modePart);

    if (normalizedMode == "cop" || normalizedMode == "com" || normalizedMode == "min") {
        if (normalizedMode == "cop") {
            origin.mode = OriginMode::Cop;
        } else if (normalizedMode == "com") {
            origin.mode = OriginMode::Com;
        } else {
            origin.mode = OriginMode::Min;
        }
        setAxisMask(suffix, origin.axes);
        return origin;
    }

    // 그 외 형식은 세 좌표 성분을 명시 원점 이동 벡터로 파싱한다.
    if (entry->tokens.size() < 3) {
        throw std::runtime_error("Invalid FDF AtomicCoordinatesOrigin value");
    }

    float raw[3] = {
        parseFloatOrThrow(entry->tokens[0], "AtomicCoordinatesOrigin"),
        parseFloatOrThrow(entry->tokens[1], "AtomicCoordinatesOrigin"),
        parseFloatOrThrow(entry->tokens[2], "AtomicCoordinatesOrigin")
    };
    const std::string unit = entry->tokens.size() > 3 ? entry->tokens[3] : "";
    convertVectorToCartesian(raw, format, baseCell, latticeConstantAng, unit, origin.shift);
    origin.mode = OriginMode::Explicit;
    return origin;
}

/**
 * @brief 지정 축에 한해 모든 원자 좌표에 이동 벡터를 더한다.
 * @param atoms 이동할 원자 목록.
 * @param shift Angstrom 단위 이동 벡터.
 * @param axes 축별 적용 여부.
 */
void applyShift(std::vector<FdfStructure::Atom>& atoms, const float shift[3], const bool axes[3]) {
    for (auto& atom : atoms) {
        for (int i = 0; i < 3; ++i) {
            if (axes[i]) {
                atom.cartesian[i] += shift[i];
            }
        }
    }
}

/**
 * @brief 명시 좌표로 지정된 AtomicCoordinatesOrigin 이동을 원자 좌표에 적용한다.
 * @param atoms 보정할 원자 목록.
 * @param origin 파싱된 원점 보정 정보.
 */
void applyExplicitOrigin(std::vector<FdfStructure::Atom>& atoms, const AtomicOrigin& origin) {
    if (origin.mode != OriginMode::Explicit) {
        return;
    }
    bool axes[3] = {true, true, true};
    applyShift(atoms, origin.shift, axes);
}

/**
 * @brief 셀 벡터의 중심 좌표를 계산한다.
 * @param cell Angstrom 단위 셀 벡터.
 * @param center 계산된 중심 좌표.
 */
void cellCenter(const float cell[3][3], float center[3]) {
    for (int j = 0; j < 3; ++j) {
        center[j] = 0.5f * (cell[0][j] + cell[1][j] + cell[2][j]);
    }
}

/**
 * @brief COP/COM/MIN 방식의 자동 원점 보정을 원자 목록에 적용한다.
 * @param atoms 보정할 원자 목록.
 * @param finalCell Angstrom 단위 최종 셀 벡터.
 * @param origin 파싱된 원점 보정 정보.
 * @param result 경고를 누적할 결과 객체.
 */
void applyAutomaticOrigin(
    std::vector<FdfStructure::Atom>& atoms,
    const float finalCell[3][3],
    const AtomicOrigin& origin,
    FdfStructure& result) {
    // 자동 원점 모드가 아니거나 원자가 없으면 좌표를 그대로 둔다.
    if (origin.mode == OriginMode::None || origin.mode == OriginMode::Explicit || atoms.empty()) {
        return;
    }

    float current[3] = {0.0f, 0.0f, 0.0f};
    float target[3] = {0.0f, 0.0f, 0.0f};

    // MIN은 현재 원자 좌표의 축별 최솟값을 원점에 맞추는 방식이다.
    if (origin.mode == OriginMode::Min) {
        current[0] = current[1] = current[2] = std::numeric_limits<float>::max();
        for (const auto& atom : atoms) {
            for (int i = 0; i < 3; ++i) {
                current[i] = std::min(current[i], atom.cartesian[i]);
            }
        }
    } else {
        // COP/COM은 셀 중심을 목표점으로 삼고 현재 중심을 산술 평균 또는 질량 중심으로 계산한다.
        cellCenter(finalCell, target);
        if (origin.mode == OriginMode::Cop) {
            for (const auto& atom : atoms) {
                current[0] += atom.cartesian[0];
                current[1] += atom.cartesian[1];
                current[2] += atom.cartesian[2];
            }
            const float invCount = 1.0f / static_cast<float>(atoms.size());
            current[0] *= invCount;
            current[1] *= invCount;
            current[2] *= invCount;
        } else if (origin.mode == OriginMode::Com) {
            // COM은 원소 데이터베이스의 원자 질량을 사용하며, 모르는 질량은 1.0으로 대체한다.
            const auto& elementDB = atoms::domain::ElementDatabase::getInstance();
            double totalMass = 0.0;
            double weighted[3] = {0.0, 0.0, 0.0};
            for (const auto& atom : atoms) {
                double mass = static_cast<double>(elementDB.getAtomicMass(atom.symbol));
                if (mass <= 0.0) {
                    result.warnings.push_back("FDF AtomicCoordinatesOrigin COM used fallback mass for " + atom.symbol);
                    mass = 1.0;
                }
                totalMass += mass;
                weighted[0] += static_cast<double>(atom.cartesian[0]) * mass;
                weighted[1] += static_cast<double>(atom.cartesian[1]) * mass;
                weighted[2] += static_cast<double>(atom.cartesian[2]) * mass;
            }
            if (totalMass <= 0.0) {
                return;
            }
            current[0] = static_cast<float>(weighted[0] / totalMass);
            current[1] = static_cast<float>(weighted[1] / totalMass);
            current[2] = static_cast<float>(weighted[2] / totalMass);
        }
    }

    // 계산된 현재 기준점을 목표점으로 옮기는 이동 벡터를 만들고 지정 축에만 적용한다.
    float shift[3] = {0.0f, 0.0f, 0.0f};
    for (int i = 0; i < 3; ++i) {
        shift[i] = target[i] - current[i];
    }
    applyShift(atoms, shift, origin.axes);
}

/**
 * @brief 3x3 정수 행렬의 행렬식을 계산한다.
 * @param m 계산 대상 행렬.
 * @return 행렬식 값.
 */
int determinant3x3(const int m[3][3]) {
    return m[0][0] * (m[1][1] * m[2][2] - m[1][2] * m[2][1]) -
           m[0][1] * (m[1][0] * m[2][2] - m[1][2] * m[2][0]) +
           m[0][2] * (m[1][0] * m[2][1] - m[1][1] * m[2][0]);
}

/**
 * @brief 3x3 정수 행렬의 역행렬을 double 행렬로 계산한다.
 * @param m 원본 정수 행렬.
 * @param inv 계산된 역행렬 출력.
 * @param det 원본 행렬의 0이 아닌 행렬식.
 */
void inverse3x3(const int m[3][3], double inv[3][3], int det) {
    const double invDet = 1.0 / static_cast<double>(det);
    inv[0][0] =  (m[1][1] * m[2][2] - m[1][2] * m[2][1]) * invDet;
    inv[0][1] = -(m[0][1] * m[2][2] - m[0][2] * m[2][1]) * invDet;
    inv[0][2] =  (m[0][1] * m[1][2] - m[0][2] * m[1][1]) * invDet;
    inv[1][0] = -(m[1][0] * m[2][2] - m[1][2] * m[2][0]) * invDet;
    inv[1][1] =  (m[0][0] * m[2][2] - m[0][2] * m[2][0]) * invDet;
    inv[1][2] = -(m[0][0] * m[1][2] - m[0][2] * m[1][0]) * invDet;
    inv[2][0] =  (m[1][0] * m[2][1] - m[1][1] * m[2][0]) * invDet;
    inv[2][1] = -(m[0][0] * m[2][1] - m[0][1] * m[2][0]) * invDet;
    inv[2][2] =  (m[0][0] * m[1][1] - m[0][1] * m[1][0]) * invDet;
}

/**
 * @brief SuperCell 블럭을 3x3 정수 행렬로 파싱한다.
 * @param doc 1차 파싱된 FDF 문서.
 * @param matrix 파싱된 슈퍼셀 행렬 출력. 블럭이 없으면 단위 행렬.
 * @return SuperCell 블럭이 존재하면 true.
 */
bool parseSuperCell(const ParsedFdfDocument& doc, int matrix[3][3]) {
    // SuperCell이 생략된 경우에도 호출자가 그대로 사용할 수 있도록 단위 행렬로 초기화한다.
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            matrix[i][j] = (i == j) ? 1 : 0;
        }
    }

    const BlockEntry* block = findBlock(doc, "supercell");
    failIfRedirected(block, "supercell");
    if (!block) {
        return false;
    }

    // 블럭이 있으면 세 줄의 정수 행렬을 엄격하게 읽는다.
    if (block->lines.size() < 3) {
        throw std::runtime_error("FDF SuperCell block must have three rows");
    }

    for (int i = 0; i < 3; ++i) {
        const auto tokens = splitTokens(block->lines[static_cast<size_t>(i)]);
        if (tokens.size() < 3) {
            throw std::runtime_error("Invalid FDF SuperCell row: " + block->lines[static_cast<size_t>(i)]);
        }
        for (int j = 0; j < 3; ++j) {
            matrix[i][j] = parseIntOrThrow(tokens[static_cast<size_t>(j)], "SuperCell matrix");
        }
    }

    return true;
}

/**
 * @brief 기본 셀과 SuperCell 행렬을 곱해 최종 셀 벡터를 만든다.
 * @param baseCell Angstrom 단위 기본 셀 벡터.
 * @param m 슈퍼셀 정수 행렬.
 * @param finalCell 계산된 최종 셀 벡터 출력.
 */
void makeSuperCellVectors(const float baseCell[3][3], const int m[3][3], float finalCell[3][3]) {
    for (int i = 0; i < 3; ++i) {
        for (int k = 0; k < 3; ++k) {
            finalCell[i][k] =
                static_cast<float>(m[i][0]) * baseCell[0][k] +
                static_cast<float>(m[i][1]) * baseCell[1][k] +
                static_cast<float>(m[i][2]) * baseCell[2][k];
        }
    }
}

/**
 * @brief SuperCell 행렬이 요구하는 기본 셀 병진 벡터 목록을 계산한다.
 * @param m 슈퍼셀 정수 행렬.
 * @param det 슈퍼셀 행렬식.
 * @return 기본 셀 기준 정수 병진 벡터 목록.
 */
std::vector<std::array<int, 3>> superCellTranslations(const int m[3][3], int det) {
    // 정수 격자점이 슈퍼셀 내부 좌표 [0, 1)에 들어가는지 확인하기 위해 역행렬을 준비한다.
    double inv[3][3] = {};
    inverse3x3(m, inv, det);

    // 슈퍼셀 꼭짓점의 정수 좌표 범위를 감싼 뒤 한 칸씩 여유를 둬 후보 병진 벡터를 만든다.
    int minCoeff[3] = {0, 0, 0};
    int maxCoeff[3] = {0, 0, 0};
    bool initialized = false;
    for (int mask = 0; mask < 8; ++mask) {
        int coeff[3] = {0, 0, 0};
        for (int row = 0; row < 3; ++row) {
            if ((mask & (1 << row)) == 0) {
                continue;
            }
            coeff[0] += m[row][0];
            coeff[1] += m[row][1];
            coeff[2] += m[row][2];
        }
        if (!initialized) {
            minCoeff[0] = maxCoeff[0] = coeff[0];
            minCoeff[1] = maxCoeff[1] = coeff[1];
            minCoeff[2] = maxCoeff[2] = coeff[2];
            initialized = true;
        } else {
            for (int i = 0; i < 3; ++i) {
                minCoeff[i] = std::min(minCoeff[i], coeff[i]);
                maxCoeff[i] = std::max(maxCoeff[i], coeff[i]);
            }
        }
    }

    for (int i = 0; i < 3; ++i) {
        minCoeff[i] -= 1;
        maxCoeff[i] += 1;
    }

    // 후보 정수 벡터를 슈퍼셀 내부 좌표로 변환해 기본 영역에 들어오는 병진만 채택한다.
    std::set<std::array<int, 3>> unique;
    for (int n0 = minCoeff[0]; n0 <= maxCoeff[0]; ++n0) {
        for (int n1 = minCoeff[1]; n1 <= maxCoeff[1]; ++n1) {
            for (int n2 = minCoeff[2]; n2 <= maxCoeff[2]; ++n2) {
                const double n[3] = {
                    static_cast<double>(n0),
                    static_cast<double>(n1),
                    static_cast<double>(n2)
                };
                double u[3] = {0.0, 0.0, 0.0};
                for (int col = 0; col < 3; ++col) {
                    u[col] = n[0] * inv[0][col] +
                             n[1] * inv[1][col] +
                             n[2] * inv[2][col];
                }

                if (u[0] >= -kMatrixEpsilon && u[0] < 1.0 - kMatrixEpsilon &&
                    u[1] >= -kMatrixEpsilon && u[1] < 1.0 - kMatrixEpsilon &&
                    u[2] >= -kMatrixEpsilon && u[2] < 1.0 - kMatrixEpsilon) {
                    unique.insert({n0, n1, n2});
                }
            }
        }
    }

    // 병진 개수는 슈퍼셀 부피 배율인 행렬식 절댓값과 같아야 한다.
    std::vector<std::array<int, 3>> translations(unique.begin(), unique.end());
    if (translations.size() != static_cast<size_t>(std::abs(det))) {
        throw std::runtime_error("FDF SuperCell translation count does not match determinant");
    }
    return translations;
}

/**
 * @brief 기본 원자 목록을 SuperCell 병진 벡터만큼 복제한다.
 * @param baseAtoms 기본 셀 원자 목록.
 * @param baseCell Angstrom 단위 기본 셀 벡터.
 * @param m 슈퍼셀 정수 행렬.
 * @param det 슈퍼셀 행렬식.
 * @return 확장된 슈퍼셀 원자 목록.
 */
std::vector<FdfStructure::Atom> expandSuperCell(
    const std::vector<FdfStructure::Atom>& baseAtoms,
    const float baseCell[3][3],
    const int m[3][3],
    int det) {
    // 비정상적으로 큰 입력이 UI를 멈추지 않도록 확장 후 원자 수를 제한한다.
    const size_t multiplier = static_cast<size_t>(std::abs(det));
    if (baseAtoms.size() > kMaxExpandedFdfAtoms / std::max<size_t>(multiplier, 1)) {
        throw std::runtime_error("FDF SuperCell expansion exceeds atom count safety limit");
    }

    // 각 병진 벡터를 Cartesian 이동량으로 바꾼 뒤 기본 원자를 복제한다.
    const auto translations = superCellTranslations(m, det);
    std::vector<FdfStructure::Atom> expanded;
    expanded.reserve(baseAtoms.size() * translations.size());

    for (const auto& translation : translations) {
        float shift[3] = {
            static_cast<float>(translation[0]) * baseCell[0][0] +
                static_cast<float>(translation[1]) * baseCell[1][0] +
                static_cast<float>(translation[2]) * baseCell[2][0],
            static_cast<float>(translation[0]) * baseCell[0][1] +
                static_cast<float>(translation[1]) * baseCell[1][1] +
                static_cast<float>(translation[2]) * baseCell[2][1],
            static_cast<float>(translation[0]) * baseCell[0][2] +
                static_cast<float>(translation[1]) * baseCell[1][2] +
                static_cast<float>(translation[2]) * baseCell[2][2]
        };

        for (const auto& baseAtom : baseAtoms) {
            FdfStructure::Atom atom = baseAtom;
            atom.cartesian[0] += shift[0];
            atom.cartesian[1] += shift[1];
            atom.cartesian[2] += shift[2];
            expanded.push_back(std::move(atom));
        }
    }

    return expanded;
}

/**
 * @brief 1차 파싱된 FDF 문서를 렌더링 가능한 구조 데이터로 변환한다.
 * @param doc 스칼라/블럭으로 분류된 FDF 문서.
 * @return 파싱 성공 상태의 FDF 구조 결과.
 */
FdfStructure parseDocumentToStructure(ParsedFdfDocument&& doc) {
    FdfStructure result;

    // Z-matrix 입력은 구조 파일 판별에는 사용하지만 현재 좌표 변환 파이프라인에서는 지원하지 않는다.
    if (findBlock(doc, "zmatrix") != nullptr) {
        throw std::runtime_error("FDF Zmatrix geometry is not supported by the structure importer.");
    }

    // 격자 상수, 종 정의, 기본 셀을 먼저 파싱해 좌표 변환의 기준계를 만든다.
    const float latticeConstantAng = parseLatticeConstantAng(doc);
    const auto species = parseSpecies(doc, result);

    float baseCell[3][3] = {};
    parseCell(doc, latticeConstantAng, baseCell);

    // 원자 좌표는 선언된 AtomicCoordinatesFormat에 따라 Angstrom Cartesian 좌표로 정규화한다.
    const CoordinateFormat coordinateFormat = parseCoordinateFormat(doc);
    std::vector<FdfStructure::Atom> baseAtoms =
        parseAtoms(doc, species, coordinateFormat, baseCell, latticeConstantAng, result);

    // 명시 원점 이동은 슈퍼셀 확장 전 기본 원자 좌표에 먼저 적용한다.
    const AtomicOrigin origin =
        parseAtomicOrigin(doc, coordinateFormat, baseCell, latticeConstantAng);
    applyExplicitOrigin(baseAtoms, origin);

    // SuperCell 블럭이 있으면 셀과 원자 목록을 함께 확장하고, 없으면 기본 셀을 최종 셀로 사용한다.
    int superCell[3][3] = {};
    const bool hasSuperCell = parseSuperCell(doc, superCell);
    float finalCell[3][3] = {};
    std::vector<FdfStructure::Atom> finalAtoms;
    if (hasSuperCell) {
        const int det = determinant3x3(superCell);
        if (det == 0) {
            throw std::runtime_error("FDF SuperCell matrix determinant cannot be zero");
        }
        makeSuperCellVectors(baseCell, superCell, finalCell);
        finalAtoms = expandSuperCell(baseAtoms, baseCell, superCell, det);
    } else {
        for (int i = 0; i < 3; ++i) {
            for (int j = 0; j < 3; ++j) {
                finalCell[i][j] = baseCell[i][j];
            }
        }
        finalAtoms = std::move(baseAtoms);
    }

    // COP/COM/MIN 자동 원점 보정은 최종 셀과 최종 원자 목록 기준으로 수행한다.
    applyAutomaticOrigin(finalAtoms, finalCell, origin, result);

    // 모든 후처리 결과를 공개 결과 객체에 복사하고 성공 상태로 마감한다.
    result.hasCell = true;
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            result.cellVectors[i][j] = finalCell[i][j];
        }
    }
    result.atoms = std::move(finalAtoms);
    result.success = true;
    return result;
}

} // namespace

FdfStructure FdfStructureParser::parse(std::istream& stream) {
    FdfStructure result;
    try {
        // 공개 API는 문서 스캔과 구조 변환을 연결하고 예외 기반 오류를 결과 객체로 변환한다.
        result = parseDocumentToStructure(parseDocument(stream));
    } catch (const std::exception& e) {
        result.success = false;
        result.errorMessage = e.what();
    } catch (...) {
        result.success = false;
        result.errorMessage = "Unknown error while parsing FDF structure";
    }
    return result;
}

FdfStructure FdfStructureParser::parseFromString(const std::string& content) {
    // 문자열 입력도 스트림 파서 하나로 처리해 파일 입력과 동일한 규칙을 공유한다.
    std::istringstream stream(content);
    return parse(stream);
}

bool FdfStructureParser::looksLikeFdfStructure(std::istream& stream) {
    // 판별 과정에서 스트림을 소비하므로 가능한 경우 호출 전 위치로 되돌린다.
    const std::streampos originalPos = stream.tellg();
    ParsedFdfDocument doc = parseDocument(stream);
    if (originalPos != std::streampos(-1)) {
        stream.clear();
        stream.seekg(originalPos);
    }

    // Zmatrix는 현재 가져오기는 실패하지만 FDF 구조 입력으로는 인식한다.
    if (findBlock(doc, "zmatrix") != nullptr) {
        return true;
    }
    return findBlock(doc, "chemicalspecieslabel") != nullptr &&
           findBlock(doc, "atomiccoordinatesandatomicspecies") != nullptr;
}

bool FdfStructureParser::looksLikeFdfStructureFile(const std::string& filePath) {
    // 파일 열기에 성공한 경우에만 스트림 기반 판별 로직에 위임한다.
    std::ifstream file(filePath);
    if (!file.is_open()) {
        return false;
    }
    return looksLikeFdfStructure(file);
}

} // namespace infrastructure
} // namespace atoms
