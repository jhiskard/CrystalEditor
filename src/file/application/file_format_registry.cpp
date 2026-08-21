/**
 * @file file_format_registry.cpp
 * @brief structure import format 판별 규칙을 구현한다.
 *
 * @details Phase 5 책임 분리: FileLoader에 있던 extension/content detector를 옮겼다.
 * parser class 위치와 routing 우선순위는 Phase 4 계약을 그대로 보존한다.
 */
#include "file_format_registry.h"

#include "../../atoms/infrastructure/fdf_structure_parser.h"
#include "../../atoms/infrastructure/vasp_structure_parser.h"
#include "../../common/string_utils.h"

#include <cctype>
#include <fstream>
#include <sstream>
#include <vector>

namespace file::application {
namespace {

std::string trimCopy(const std::string& value) {
    const size_t first = value.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) {
        return "";
    }
    const size_t last = value.find_last_not_of(" \t\r\n");
    return value.substr(first, last - first + 1);
}

std::vector<std::string> splitTokens(const std::string& value) {
    std::vector<std::string> tokens;
    std::istringstream iss(value);
    std::string token;
    while (iss >> token) {
        tokens.push_back(token);
    }
    return tokens;
}

std::string fileExtensionLower(const std::string& fileName) {
    const size_t dot = fileName.find_last_of('.');
    if (dot == std::string::npos || dot + 1 >= fileName.size()) {
        return "";
    }
    std::string extension = fileName.substr(dot + 1);
    StringUtils::ToLower(extension);
    return extension;
}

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

bool isVaspGridShapeLine(const std::string& line) {
    const auto tokens = splitTokens(line);
    if (tokens.size() != 3) {
        return false;
    }
    if (!isIntegerToken(tokens[0]) || !isIntegerToken(tokens[1]) || !isIntegerToken(tokens[2])) {
        return false;
    }
    try {
        return std::stoi(tokens[0]) > 0 &&
               std::stoi(tokens[1]) > 0 &&
               std::stoi(tokens[2]) > 0;
    } catch (...) {
        return false;
    }
}

bool containsDatagrid3d(const std::string& filePath) {
    std::ifstream fin(filePath);
    if (!fin) {
        return false;
    }
    std::string line;
    while (std::getline(fin, line)) {
        if (line.find("DATAGRID_3D") != std::string::npos) {
            return true;
        }
    }
    return false;
}

bool looksLikeChgcar(const std::string& filePath) {
    std::ifstream file(filePath);
    if (!file.is_open()) {
        return false;
    }

    auto structure = atoms::infrastructure::VaspStructureParser::parse(file);
    if (!structure.success) {
        return false;
    }

    std::string line;
    while (std::getline(file, line)) {
        const std::string trimmed = trimCopy(line);
        if (trimmed.empty()) {
            continue;
        }
        return isVaspGridShapeLine(trimmed);
    }
    return false;
}

bool looksLikeXsfStructure(const std::string& filePath) {
    std::ifstream file(filePath);
    if (!file.is_open()) {
        return false;
    }

    bool hasPrimvec = false;
    bool hasPrimcoordOrAtoms = false;
    std::string token;
    while (file >> token) {
        if (token == "PRIMVEC") {
            hasPrimvec = true;
        } else if (token == "PRIMCOORD" || token == "ATOMS") {
            hasPrimcoordOrAtoms = true;
        }
        if (hasPrimvec && hasPrimcoordOrAtoms) {
            return true;
        }
    }
    return false;
}

} // namespace

file::domain::StructureFileKind DetectStructureFileKind(
    const std::string& filePath,
    const std::string& fileName) {
    using file::domain::StructureFileKind;

    if (containsDatagrid3d(filePath)) {
        return StructureFileKind::XsfGrid;
    }

    const std::string extension = fileExtensionLower(fileName);
    if (extension == "xsf") {
        return StructureFileKind::Xsf;
    }
    if (extension == "cif") {
        return StructureFileKind::Cif;
    }
    if (extension == "mol") {
        return StructureFileKind::Mol;
    }
    if (extension == "fdf") {
        return StructureFileKind::Fdf;
    }

    if (looksLikeChgcar(filePath)) {
        return StructureFileKind::Chgcar;
    }
    if (looksLikeXsfStructure(filePath)) {
        return StructureFileKind::Xsf;
    }
    if (atoms::infrastructure::FdfStructureParser::looksLikeFdfStructureFile(filePath)) {
        return StructureFileKind::Fdf;
    }

    std::string fileLower = fileName;
    StringUtils::ToLower(fileLower);
    if (fileLower == "poscar" || fileLower == "contcar" ||
        fileLower.find("poscar") != std::string::npos ||
        fileLower.find("contcar") != std::string::npos ||
        atoms::infrastructure::VaspStructureParser::looksLikePoscarFile(filePath)) {
        return StructureFileKind::Poscar;
    }

    return StructureFileKind::Unknown;
}

} // namespace file::application
