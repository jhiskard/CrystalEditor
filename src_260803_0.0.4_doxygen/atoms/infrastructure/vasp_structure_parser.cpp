/**
 * @file vasp_structure_parser.cpp
 * @brief POSCAR/CONTCAR 구조 파서 구현.
 */
#include "vasp_structure_parser.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <fstream>
#include <sstream>
#include <unordered_set>

namespace atoms {
namespace infrastructure {

namespace {

/**
 * @brief 문자열 앞뒤의 공백과 줄 끝 문자를 제거한다.
 * @param str 정리할 문자열.
 * @return 앞뒤 공백이 제거된 문자열.
 */
std::string trim(const std::string& str) {
    const size_t first = str.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) {
        return "";
    }
    const size_t last = str.find_last_not_of(" \t\r\n");
    return str.substr(first, last - first + 1);
}

/**
 * @brief 공백으로 구분된 한 줄을 토큰 목록으로 분리한다.
 * @param str 분리할 문자열.
 * @return 공백 토큰 목록.
 */
std::vector<std::string> split(const std::string& str) {
    std::vector<std::string> tokens;
    std::istringstream iss(str);
    std::string token;
    while (iss >> token) {
        tokens.push_back(token);
    }
    return tokens;
}

/**
 * @brief 필수 입력 줄을 읽고 실패 시 결과 객체에 오류를 기록한다.
 * @param stream 입력 스트림.
 * @param line 읽은 줄을 저장할 문자열.
 * @param what 오류 메시지에 표시할 줄의 의미.
 * @param result 오류 메시지를 기록할 파싱 결과.
 * @return 줄을 읽었으면 true, EOF 또는 입력 실패이면 false.
 */
bool readRequiredLine(std::istream& stream, std::string& line, const char* what, VaspStructure& result) {
    if (!std::getline(stream, line)) {
        result.errorMessage = std::string("Failed to read ") + what;
        return false;
    }
    return true;
}

/**
 * @brief 문자열 토큰이 부호가 허용된 정수 형식인지 확인한다.
 * @param token 검사할 토큰.
 * @return 정수 토큰이면 true.
 */
bool isIntegerToken(const std::string& token) {
    if (token.empty()) {
        return false;
    }
    size_t i = 0;
    if (token[0] == '-' || token[0] == '+') {
        i = 1;
    }
    if (i >= token.size()) {
        return false;
    }
    for (; i < token.size(); ++i) {
        if (!std::isdigit(static_cast<unsigned char>(token[i]))) {
            return false;
        }
    }
    return true;
}

/**
 * @brief VASP 실수 표기를 C++ 표준 실수 표기로 정규화해 변환한다.
 * @param token 변환할 실수 토큰.
 * @return 변환된 float 값.
 */
float parseVaspFloat(const std::string& token) {
    std::string value = token;
    for (char& c : value) {
        if (c == 'D' || c == 'd' || c == 'E') {
            c = 'e';
        }
    }
    return std::stof(value);
}

/**
 * @brief 실수 토큰 목록을 float 목록으로 변환한다.
 * @param tokens 변환할 토큰 목록.
 * @param values 변환 결과를 저장할 목록.
 * @return 모든 토큰을 변환했으면 true.
 */
bool parseFloatTokens(const std::vector<std::string>& tokens, std::vector<float>& values) {
    values.clear();
    values.reserve(tokens.size());
    try {
        for (const auto& token : tokens) {
            values.push_back(parseVaspFloat(token));
        }
    } catch (...) {
        return false;
    }
    return true;
}

/**
 * @brief 3x3 행렬의 행렬식을 계산한다.
 * @param matrix 행렬식 계산 대상.
 * @return 행렬식 값.
 */
float determinant(const float matrix[3][3]) {
    return matrix[0][0] * (matrix[1][1] * matrix[2][2] - matrix[1][2] * matrix[2][1]) -
           matrix[0][1] * (matrix[1][0] * matrix[2][2] - matrix[1][2] * matrix[2][0]) +
           matrix[0][2] * (matrix[1][0] * matrix[2][1] - matrix[1][1] * matrix[2][0]);
}

/**
 * @brief 원소 기호 정규화에 사용하는 유효 원소 기호 집합을 반환한다.
 * @return 표준 원소 기호 집합.
 */
const std::unordered_set<std::string>& elementSymbols() {
    static const std::unordered_set<std::string> symbols = {
        "H",  "He", "Li", "Be", "B",  "C",  "N",  "O",  "F",  "Ne",
        "Na", "Mg", "Al", "Si", "P",  "S",  "Cl", "Ar", "K",  "Ca",
        "Sc", "Ti", "V",  "Cr", "Mn", "Fe", "Co", "Ni", "Cu", "Zn",
        "Ga", "Ge", "As", "Se", "Br", "Kr", "Rb", "Sr", "Y",  "Zr",
        "Nb", "Mo", "Tc", "Ru", "Rh", "Pd", "Ag", "Cd", "In", "Sn",
        "Sb", "Te", "I",  "Xe", "Cs", "Ba", "La", "Ce", "Pr", "Nd",
        "Pm", "Sm", "Eu", "Gd", "Tb", "Dy", "Ho", "Er", "Tm", "Yb",
        "Lu", "Hf", "Ta", "W",  "Re", "Os", "Ir", "Pt", "Au", "Hg",
        "Tl", "Pb", "Bi", "Po", "At", "Rn", "Fr", "Ra", "Ac", "Th",
        "Pa", "U",  "Np", "Pu", "Am", "Cm", "Bk", "Cf", "Es", "Fm",
        "Md", "No", "Lr", "Rf", "Db", "Sg", "Bh", "Hs", "Mt", "Ds",
        "Rg", "Cn", "Nh", "Fl", "Mc", "Lv", "Ts", "Og"
    };
    return symbols;
}

/**
 * @brief 종(species) 토큰에서 표준 원소 기호를 추출한다.
 * @param token 원소명, POTCAR 이름, 제목 토큰 등으로 사용된 문자열.
 * @return 인식 가능한 원소 기호, 실패 시 빈 문자열.
 */
std::string canonicalElementSymbol(const std::string& token) {
    std::string letters;
    for (char c : token) {
        if (std::isalpha(static_cast<unsigned char>(c))) {
            letters.push_back(c);
        } else if (!letters.empty()) {
            break;
        }
    }
    if (letters.empty() || letters.size() > 2) {
        return "";
    }

    letters[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(letters[0])));
    if (letters.size() == 2) {
        letters[1] = static_cast<char>(std::tolower(static_cast<unsigned char>(letters[1])));
    }
    return elementSymbols().count(letters) ? letters : "";
}

/**
 * @brief VASP 4 형식처럼 원소 줄이 없는 경우 제목에서 원소명을 추론한다.
 * @param title POSCAR 첫 줄의 시스템 이름.
 * @param count 필요한 종 개수.
 * @return 추론된 원소 기호 목록. 부족한 항목은 "X"로 채운다.
 */
std::vector<std::string> inferElementsFromTitle(const std::string& title, size_t count) {
    std::vector<std::string> elements;
    std::istringstream iss(title);
    std::string token;
    while (iss >> token && elements.size() < count) {
        std::string symbol = canonicalElementSymbol(token);
        if (!symbol.empty()) {
            elements.push_back(symbol);
        }
    }
    while (elements.size() < count) {
        elements.push_back("X");
    }
    return elements;
}

/**
 * @brief 원소 줄의 종 토큰을 표준 원소 기호로 정규화한다.
 * @param token 원소 또는 종 토큰.
 * @return 표준 원소 기호로 인식되면 정규화 값, 아니면 원본 토큰.
 */
std::string normalizeSpeciesToken(const std::string& token) {
    const std::string canonical = canonicalElementSymbol(token);
    return canonical.empty() ? token : canonical;
}

/**
 * @brief 모든 토큰이 정수 토큰인지 확인한다.
 * @param tokens 검사할 토큰 목록.
 * @return 비어 있지 않고 모든 토큰이 정수이면 true.
 */
bool allIntegerTokens(const std::vector<std::string>& tokens) {
    return !tokens.empty() &&
           std::all_of(tokens.begin(), tokens.end(), [](const std::string& token) {
               return isIntegerToken(token);
           });
}

/**
 * @brief 원자 개수 줄을 정수 목록으로 변환하고 음수 개수를 거부한다.
 * @param tokens 원자 개수 토큰 목록.
 * @param counts 변환된 원자 개수 목록.
 * @param errorMessage 실패 시 설정할 오류 메시지.
 * @return 유효한 개수 목록을 얻었으면 true.
 */
bool parseCounts(const std::vector<std::string>& tokens, std::vector<int>& counts, std::string& errorMessage) {
    counts.clear();
    try {
        for (const auto& token : tokens) {
            const int count = std::stoi(token);
            if (count < 0) {
                errorMessage = "Negative atom count: " + token;
                return false;
            }
            counts.push_back(count);
        }
    } catch (...) {
        errorMessage = "Invalid atom count line";
        return false;
    }
    return !counts.empty();
}

} // namespace

VaspStructure VaspStructureParser::parse(std::istream& stream) {
    VaspStructure result;
    std::string line;

    // 시스템 이름과 배율 줄은 POSCAR 구조 블럭의 필수 헤더이므로 먼저 검증한다.
    if (!readRequiredLine(stream, line, "system name", result)) {
        return result;
    }
    result.systemName = trim(line);

    if (!readRequiredLine(stream, line, "scale factor", result)) {
        return result;
    }
    const auto scaleTokens = split(line);
    std::vector<float> scaleValues;
    if ((scaleTokens.size() != 1 && scaleTokens.size() != 3) ||
        !parseFloatTokens(scaleTokens, scaleValues)) {
        result.errorMessage = "Invalid POSCAR scale factor line: " + line;
        return result;
    }

    result.scale = scaleValues.front();

    // 배율 적용 전 원시 격자 벡터를 세 줄 모두 읽어 후속 배율 처리의 기준으로 사용한다.
    float rawLattice[3][3] = {};
    for (int i = 0; i < 3; ++i) {
        if (!readRequiredLine(stream, line, "lattice vector", result)) {
            return result;
        }
        const auto tokens = split(line);
        if (tokens.size() < 3) {
            result.errorMessage = "Invalid lattice vector: " + line;
            return result;
        }
        try {
            rawLattice[i][0] = parseVaspFloat(tokens[0]);
            rawLattice[i][1] = parseVaspFloat(tokens[1]);
            rawLattice[i][2] = parseVaspFloat(tokens[2]);
        } catch (...) {
            result.errorMessage = "Failed to parse lattice vector: " + line;
            return result;
        }
    }

    // 한 개의 배율은 모든 격자 축에 동일하게 적용하며, 음수는 VASP의 목표 부피 규칙으로 해석한다.
    if (scaleValues.size() == 1) {
        float factor = scaleValues[0];
        if (factor == 0.0f) {
            result.errorMessage = "POSCAR scale factor cannot be zero";
            return result;
        }
        if (factor < 0.0f) {
            const float rawVolume = std::fabs(determinant(rawLattice));
            if (rawVolume <= 0.0f) {
                result.errorMessage = "Cannot apply negative POSCAR target volume to a zero-volume lattice";
                return result;
            }
            factor = std::cbrt(std::fabs(scaleValues[0]) / rawVolume);
        }
        result.coordinateScale = {factor, factor, factor};
        for (int i = 0; i < 3; ++i) {
            for (int j = 0; j < 3; ++j) {
                result.lattice[i][j] = rawLattice[i][j] * factor;
            }
        }
    } else {
        // 세 개의 배율은 축별 Cartesian 스케일로 사용하므로 모두 양수인지 확인한 뒤 열 방향으로 적용한다.
        for (float value : scaleValues) {
            if (value <= 0.0f) {
                result.errorMessage = "POSCAR three scale factors must be positive";
                return result;
            }
        }
        result.coordinateScale = {scaleValues[0], scaleValues[1], scaleValues[2]};
        for (int i = 0; i < 3; ++i) {
            for (int j = 0; j < 3; ++j) {
                result.lattice[i][j] = rawLattice[i][j] * result.coordinateScale[j];
            }
        }
    }

    // 원소 줄이 생략된 VASP 4 형식은 첫 번째 토큰 줄이 곧 원자 개수 목록이다.
    if (!readRequiredLine(stream, line, "element or count line", result)) {
        return result;
    }
    auto tokens = split(line);
    if (tokens.empty()) {
        result.errorMessage = "Empty POSCAR element/count line";
        return result;
    }

    if (allIntegerTokens(tokens)) {
        if (!parseCounts(tokens, result.atomCounts, result.errorMessage)) {
            return result;
        }
        result.elements = inferElementsFromTitle(result.systemName, result.atomCounts.size());
    } else {
        // VASP 5 이상 형식에서는 원소/종 이름 줄 다음에 같은 길이의 원자 개수 줄이 온다.
        result.elements.clear();
        result.elements.reserve(tokens.size());
        for (const auto& token : tokens) {
            result.elements.push_back(normalizeSpeciesToken(token));
        }

        if (!readRequiredLine(stream, line, "atom counts", result)) {
            return result;
        }
        tokens = split(line);
        if (!parseCounts(tokens, result.atomCounts, result.errorMessage)) {
            return result;
        }
        if (result.atomCounts.size() != result.elements.size()) {
            result.errorMessage = "Element/count line length mismatch in POSCAR";
            return result;
        }
    }

    // Selective dynamics 줄은 선택 사항이며, 존재하면 다음 줄에서 실제 좌표계를 다시 읽는다.
    if (!readRequiredLine(stream, line, "coordinate type", result)) {
        return result;
    }
    std::string coordLine = trim(line);
    if (!coordLine.empty() && (coordLine[0] == 'S' || coordLine[0] == 's')) {
        result.hasSelectiveDynamics = true;
        if (!readRequiredLine(stream, line, "coordinate type after Selective dynamics", result)) {
            return result;
        }
        coordLine = trim(line);
    }
    if (coordLine.empty()) {
        result.errorMessage = "Missing POSCAR coordinate type";
        return result;
    }

    // 좌표계 첫 글자로 Direct와 Cartesian/Kartesian을 구분한다.
    const char coord = static_cast<char>(std::toupper(static_cast<unsigned char>(coordLine[0])));
    if (coord == 'D') {
        result.isDirect = true;
    } else if (coord == 'C' || coord == 'K') {
        result.isDirect = false;
    } else {
        result.errorMessage = "Unsupported POSCAR coordinate type: " + coordLine;
        return result;
    }

    // 원자 개수 합계만큼 좌표 줄을 읽고, Cartesian 좌표는 POSCAR 배율 규칙에 맞춰 축별 배율을 반영한다.
    int totalAtoms = 0;
    for (int count : result.atomCounts) {
        totalAtoms += count;
    }
    result.positions.reserve(static_cast<size_t>(totalAtoms));
    for (int i = 0; i < totalAtoms; ++i) {
        if (!readRequiredLine(stream, line, "atom position", result)) {
            result.errorMessage += " " + std::to_string(i);
            return result;
        }
        tokens = split(line);
        if (tokens.size() < 3) {
            result.errorMessage = "Invalid POSCAR atom position: " + line;
            return result;
        }
        try {
            std::array<float, 3> pos = {
                parseVaspFloat(tokens[0]),
                parseVaspFloat(tokens[1]),
                parseVaspFloat(tokens[2])
            };
            if (!result.isDirect) {
                pos[0] *= result.coordinateScale[0];
                pos[1] *= result.coordinateScale[1];
                pos[2] *= result.coordinateScale[2];
            }
            result.positions.push_back(pos);
        } catch (...) {
            result.errorMessage = "Failed to parse POSCAR atom position: " + line;
            return result;
        }
    }

    // 모든 필수 구조 레코드를 읽었을 때만 성공 상태로 반환한다.
    result.success = true;
    return result;
}

VaspStructure VaspStructureParser::parseFromString(const std::string& content) {
    // 문자열 입력도 스트림 파서 하나로 처리해 파일 입력과 동일한 규칙을 공유한다.
    std::istringstream stream(content);
    return parse(stream);
}

bool VaspStructureParser::looksLikePoscar(std::istream& stream) {
    // 판별 과정에서 스트림을 소비하므로 가능한 경우 호출 전 위치로 되돌린다.
    const std::streampos originalPos = stream.tellg();
    VaspStructure parsed = parse(stream);
    if (originalPos != std::streampos(-1)) {
        stream.clear();
        stream.seekg(originalPos);
    }
    return parsed.success;
}

bool VaspStructureParser::looksLikePoscarFile(const std::string& filePath) {
    // 파일 열기에 성공한 경우에만 스트림 기반 판별 로직에 위임한다.
    std::ifstream file(filePath);
    if (!file.is_open()) {
        return false;
    }
    return looksLikePoscar(file);
}

} // namespace infrastructure
} // namespace atoms
