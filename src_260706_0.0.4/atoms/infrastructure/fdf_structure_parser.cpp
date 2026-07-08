// atoms/infrastructure/fdf_structure_parser.cpp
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

constexpr float kBohrToAngstrom = 0.529177210903f;
constexpr size_t kMaxExpandedFdfAtoms = 200000;
constexpr double kMatrixEpsilon = 1.0e-8;

struct ScalarEntry {
    std::vector<std::string> tokens;
    bool redirected = false;
};

struct BlockEntry {
    std::vector<std::string> lines;
    bool redirected = false;
};

struct ParsedFdfDocument {
    std::unordered_map<std::string, ScalarEntry> scalars;
    std::unordered_map<std::string, BlockEntry> blocks;
    bool hasInclude = false;
};

struct SpeciesInfo {
    int atomicNumber = 0;
    std::string label;
};

enum class CoordinateFormat {
    Angstrom,
    Bohr,
    LatticeConstant,
    Fractional
};

enum class OriginMode {
    None,
    Explicit,
    Cop,
    Com,
    Min
};

struct AtomicOrigin {
    OriginMode mode = OriginMode::None;
    bool axes[3] = {true, true, true};
    float shift[3] = {0.0f, 0.0f, 0.0f};
};

std::string trim(const std::string& value) {
    const size_t first = value.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) {
        return "";
    }
    const size_t last = value.find_last_not_of(" \t\r\n");
    return value.substr(first, last - first + 1);
}

std::string toLowerCopy(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return value;
}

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

std::string stripComment(const std::string& line) {
    const size_t comment = line.find('#');
    return comment == std::string::npos ? line : line.substr(0, comment);
}

std::vector<std::string> splitTokens(const std::string& line) {
    std::vector<std::string> tokens;
    std::istringstream iss(line);
    std::string token;
    while (iss >> token) {
        tokens.push_back(token);
    }
    return tokens;
}

bool isRedirectToken(const std::string& token) {
    return token == "<" || (!token.empty() && token.front() == '<');
}

bool hasRedirect(const std::vector<std::string>& tokens, size_t start = 0) {
    for (size_t i = start; i < tokens.size(); ++i) {
        if (isRedirectToken(tokens[i])) {
            return true;
        }
    }
    return false;
}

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

float parseFloatOrThrow(const std::string& token, const std::string& what) {
    float value = 0.0f;
    if (!parseFdfFloat(token, value)) {
        throw std::runtime_error("Invalid FDF " + what + ": " + token);
    }
    return value;
}

int parseIntOrThrow(const std::string& token, const std::string& what) {
    int value = 0;
    if (!parseInteger(token, value)) {
        throw std::runtime_error("Invalid FDF " + what + ": " + token);
    }
    return value;
}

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

ParsedFdfDocument parseDocument(std::istream& stream) {
    ParsedFdfDocument doc;
    std::string line;

    while (std::getline(stream, line)) {
        const std::string cleaned = trim(stripComment(line));
        if (cleaned.empty()) {
            continue;
        }

        std::vector<std::string> tokens = splitTokens(cleaned);
        if (tokens.empty()) {
            continue;
        }

        const std::string firstLower = toLowerCopy(tokens[0]);
        if (firstLower == "%include") {
            doc.hasInclude = true;
            continue;
        }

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

const ScalarEntry* findScalar(const ParsedFdfDocument& doc, const std::string& key) {
    const auto it = doc.scalars.find(key);
    return it == doc.scalars.end() ? nullptr : &it->second;
}

const BlockEntry* findBlock(const ParsedFdfDocument& doc, const std::string& key) {
    const auto it = doc.blocks.find(key);
    return it == doc.blocks.end() ? nullptr : &it->second;
}

void failIfRedirected(const ScalarEntry* entry, const std::string& label) {
    if (entry && entry->redirected && isStructuralLabel(label)) {
        throw std::runtime_error("FDF structural label uses unsupported file redirect: " + label);
    }
}

void failIfRedirected(const BlockEntry* entry, const std::string& label) {
    if (entry && entry->redirected && isStructuralLabel(label)) {
        throw std::runtime_error("FDF structural block uses unsupported file redirect: " + label);
    }
}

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

float parseLatticeConstantAng(const ParsedFdfDocument& doc) {
    const ScalarEntry* entry = findScalar(doc, "latticeconstant");
    failIfRedirected(entry, "latticeconstant");
    if (!entry) {
        return 1.0f;
    }
    if (entry->tokens.empty()) {
        throw std::runtime_error("Missing FDF LatticeConstant value");
    }

    const float value = parseFloatOrThrow(entry->tokens[0], "LatticeConstant");
    if (value <= 0.0f) {
        throw std::runtime_error("FDF LatticeConstant must be positive");
    }
    const std::string unit = entry->tokens.size() > 1 ? entry->tokens[1] : "";
    return value * lengthUnitFactorToAngstrom(unit);
}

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

std::unordered_map<int, SpeciesInfo> parseSpecies(
    const ParsedFdfDocument& doc,
    FdfStructure& result) {
    const BlockEntry* block = findBlock(doc, "chemicalspecieslabel");
    failIfRedirected(block, "chemicalspecieslabel");
    if (!block) {
        throw std::runtime_error("Missing FDF ChemicalSpeciesLabel block");
    }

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

std::string speciesSymbol(const SpeciesInfo& species) {
    const char* symbol = symbolFromAtomicNumber(species.atomicNumber);
    if (symbol && *symbol) {
        return symbol;
    }
    return species.label.empty() ? "X" : species.label;
}

void parseCell(
    const ParsedFdfDocument& doc,
    float latticeConstantAng,
    float cell[3][3]) {
    const BlockEntry* block = findBlock(doc, "latticevectors");
    failIfRedirected(block, "latticevectors");
    if (!block) {
        throw std::runtime_error("Missing FDF LatticeVectors block");
    }
    if (block->lines.size() < 3) {
        throw std::runtime_error("FDF LatticeVectors block must have three vectors");
    }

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

void convertVectorToCartesian(
    const float raw[3],
    CoordinateFormat format,
    const float cell[3][3],
    float latticeConstantAng,
    const std::string& explicitUnit,
    float out[3]) {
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

std::vector<FdfStructure::Atom> parseAtoms(
    const ParsedFdfDocument& doc,
    const std::unordered_map<int, SpeciesInfo>& species,
    CoordinateFormat format,
    const float baseCell[3][3],
    float latticeConstantAng,
    FdfStructure& result) {
    const BlockEntry* block = findBlock(doc, "atomiccoordinatesandatomicspecies");
    failIfRedirected(block, "atomiccoordinatesandatomicspecies");
    if (!block) {
        throw std::runtime_error("Missing FDF AtomicCoordinatesAndAtomicSpecies block");
    }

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

    if (atoms.empty()) {
        throw std::runtime_error("FDF AtomicCoordinatesAndAtomicSpecies block has no atoms");
    }

    const int expectedAtoms = parseOptionalPositiveInt(doc, "numberofatoms");
    if (expectedAtoms >= 0 && expectedAtoms != static_cast<int>(atoms.size())) {
        result.warnings.push_back("FDF NumberOfAtoms does not match AtomicCoordinatesAndAtomicSpecies count");
    }

    return atoms;
}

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

AtomicOrigin parseAtomicOrigin(
    const ParsedFdfDocument& doc,
    CoordinateFormat format,
    const float baseCell[3][3],
    float latticeConstantAng) {
    AtomicOrigin origin;
    const ScalarEntry* entry = findScalar(doc, "atomiccoordinatesorigin");
    failIfRedirected(entry, "atomiccoordinatesorigin");
    if (!entry || entry->tokens.empty()) {
        return origin;
    }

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

void applyShift(std::vector<FdfStructure::Atom>& atoms, const float shift[3], const bool axes[3]) {
    for (auto& atom : atoms) {
        for (int i = 0; i < 3; ++i) {
            if (axes[i]) {
                atom.cartesian[i] += shift[i];
            }
        }
    }
}

void applyExplicitOrigin(std::vector<FdfStructure::Atom>& atoms, const AtomicOrigin& origin) {
    if (origin.mode != OriginMode::Explicit) {
        return;
    }
    bool axes[3] = {true, true, true};
    applyShift(atoms, origin.shift, axes);
}

void cellCenter(const float cell[3][3], float center[3]) {
    for (int j = 0; j < 3; ++j) {
        center[j] = 0.5f * (cell[0][j] + cell[1][j] + cell[2][j]);
    }
}

void applyAutomaticOrigin(
    std::vector<FdfStructure::Atom>& atoms,
    const float finalCell[3][3],
    const AtomicOrigin& origin,
    FdfStructure& result) {
    if (origin.mode == OriginMode::None || origin.mode == OriginMode::Explicit || atoms.empty()) {
        return;
    }

    float current[3] = {0.0f, 0.0f, 0.0f};
    float target[3] = {0.0f, 0.0f, 0.0f};

    if (origin.mode == OriginMode::Min) {
        current[0] = current[1] = current[2] = std::numeric_limits<float>::max();
        for (const auto& atom : atoms) {
            for (int i = 0; i < 3; ++i) {
                current[i] = std::min(current[i], atom.cartesian[i]);
            }
        }
    } else {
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

    float shift[3] = {0.0f, 0.0f, 0.0f};
    for (int i = 0; i < 3; ++i) {
        shift[i] = target[i] - current[i];
    }
    applyShift(atoms, shift, origin.axes);
}

int determinant3x3(const int m[3][3]) {
    return m[0][0] * (m[1][1] * m[2][2] - m[1][2] * m[2][1]) -
           m[0][1] * (m[1][0] * m[2][2] - m[1][2] * m[2][0]) +
           m[0][2] * (m[1][0] * m[2][1] - m[1][1] * m[2][0]);
}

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

bool parseSuperCell(const ParsedFdfDocument& doc, int matrix[3][3]) {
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

std::vector<std::array<int, 3>> superCellTranslations(const int m[3][3], int det) {
    double inv[3][3] = {};
    inverse3x3(m, inv, det);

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

    std::vector<std::array<int, 3>> translations(unique.begin(), unique.end());
    if (translations.size() != static_cast<size_t>(std::abs(det))) {
        throw std::runtime_error("FDF SuperCell translation count does not match determinant");
    }
    return translations;
}

std::vector<FdfStructure::Atom> expandSuperCell(
    const std::vector<FdfStructure::Atom>& baseAtoms,
    const float baseCell[3][3],
    const int m[3][3],
    int det) {
    const size_t multiplier = static_cast<size_t>(std::abs(det));
    if (baseAtoms.size() > kMaxExpandedFdfAtoms / std::max<size_t>(multiplier, 1)) {
        throw std::runtime_error("FDF SuperCell expansion exceeds atom count safety limit");
    }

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

FdfStructure parseDocumentToStructure(ParsedFdfDocument&& doc) {
    FdfStructure result;

    if (findBlock(doc, "zmatrix") != nullptr) {
        throw std::runtime_error("FDF Zmatrix geometry is not supported by the structure importer.");
    }

    const float latticeConstantAng = parseLatticeConstantAng(doc);
    const auto species = parseSpecies(doc, result);

    float baseCell[3][3] = {};
    parseCell(doc, latticeConstantAng, baseCell);

    const CoordinateFormat coordinateFormat = parseCoordinateFormat(doc);
    std::vector<FdfStructure::Atom> baseAtoms =
        parseAtoms(doc, species, coordinateFormat, baseCell, latticeConstantAng, result);

    const AtomicOrigin origin =
        parseAtomicOrigin(doc, coordinateFormat, baseCell, latticeConstantAng);
    applyExplicitOrigin(baseAtoms, origin);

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

    applyAutomaticOrigin(finalAtoms, finalCell, origin, result);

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
    std::istringstream stream(content);
    return parse(stream);
}

bool FdfStructureParser::looksLikeFdfStructure(std::istream& stream) {
    const std::streampos originalPos = stream.tellg();
    ParsedFdfDocument doc = parseDocument(stream);
    if (originalPos != std::streampos(-1)) {
        stream.clear();
        stream.seekg(originalPos);
    }

    if (findBlock(doc, "zmatrix") != nullptr) {
        return true;
    }
    return findBlock(doc, "chemicalspecieslabel") != nullptr &&
           findBlock(doc, "atomiccoordinatesandatomicspecies") != nullptr;
}

bool FdfStructureParser::looksLikeFdfStructureFile(const std::string& filePath) {
    std::ifstream file(filePath);
    if (!file.is_open()) {
        return false;
    }
    return looksLikeFdfStructure(file);
}

} // namespace infrastructure
} // namespace atoms
