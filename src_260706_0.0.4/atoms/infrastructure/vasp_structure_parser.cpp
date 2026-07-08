// atoms/infrastructure/vasp_structure_parser.cpp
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

std::string trim(const std::string& str) {
    const size_t first = str.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) {
        return "";
    }
    const size_t last = str.find_last_not_of(" \t\r\n");
    return str.substr(first, last - first + 1);
}

std::vector<std::string> split(const std::string& str) {
    std::vector<std::string> tokens;
    std::istringstream iss(str);
    std::string token;
    while (iss >> token) {
        tokens.push_back(token);
    }
    return tokens;
}

bool readRequiredLine(std::istream& stream, std::string& line, const char* what, VaspStructure& result) {
    if (!std::getline(stream, line)) {
        result.errorMessage = std::string("Failed to read ") + what;
        return false;
    }
    return true;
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

float parseVaspFloat(const std::string& token) {
    std::string value = token;
    for (char& c : value) {
        if (c == 'D' || c == 'd' || c == 'E') {
            c = 'e';
        }
    }
    return std::stof(value);
}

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

float determinant(const float matrix[3][3]) {
    return matrix[0][0] * (matrix[1][1] * matrix[2][2] - matrix[1][2] * matrix[2][1]) -
           matrix[0][1] * (matrix[1][0] * matrix[2][2] - matrix[1][2] * matrix[2][0]) +
           matrix[0][2] * (matrix[1][0] * matrix[2][1] - matrix[1][1] * matrix[2][0]);
}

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

std::string normalizeSpeciesToken(const std::string& token) {
    const std::string canonical = canonicalElementSymbol(token);
    return canonical.empty() ? token : canonical;
}

bool allIntegerTokens(const std::vector<std::string>& tokens) {
    return !tokens.empty() &&
           std::all_of(tokens.begin(), tokens.end(), [](const std::string& token) {
               return isIntegerToken(token);
           });
}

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

    const char coord = static_cast<char>(std::toupper(static_cast<unsigned char>(coordLine[0])));
    if (coord == 'D') {
        result.isDirect = true;
    } else if (coord == 'C' || coord == 'K') {
        result.isDirect = false;
    } else {
        result.errorMessage = "Unsupported POSCAR coordinate type: " + coordLine;
        return result;
    }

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

    result.success = true;
    return result;
}

VaspStructure VaspStructureParser::parseFromString(const std::string& content) {
    std::istringstream stream(content);
    return parse(stream);
}

bool VaspStructureParser::looksLikePoscar(std::istream& stream) {
    const std::streampos originalPos = stream.tellg();
    VaspStructure parsed = parse(stream);
    if (originalPos != std::streampos(-1)) {
        stream.clear();
        stream.seekg(originalPos);
    }
    return parsed.success;
}

bool VaspStructureParser::looksLikePoscarFile(const std::string& filePath) {
    std::ifstream file(filePath);
    if (!file.is_open()) {
        return false;
    }
    return looksLikePoscar(file);
}

} // namespace infrastructure
} // namespace atoms
