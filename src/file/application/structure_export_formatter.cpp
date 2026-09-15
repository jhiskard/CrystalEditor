/**
 * @file structure_export_formatter.cpp
 * @brief XSF/CIF/MOL export text formatter를 구현한다.
 */
#include "structure_export_formatter.h"

#include "../../atoms/infrastructure/cell_manager.h"
#include "../../atoms/domain/element_database.h"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <sstream>

namespace file::application {
namespace {

double vectorLength(const float v[3]) {
    return std::sqrt(static_cast<double>(v[0]) * v[0] +
                     static_cast<double>(v[1]) * v[1] +
                     static_cast<double>(v[2]) * v[2]);
}

double vectorDot(const float a[3], const float b[3]) {
    return static_cast<double>(a[0]) * b[0] +
           static_cast<double>(a[1]) * b[1] +
           static_cast<double>(a[2]) * b[2];
}

constexpr double kPi = 3.14159265358979323846;

double angleDeg(const float a[3], const float b[3]) {
    const double lenA = vectorLength(a);
    const double lenB = vectorLength(b);
    if (lenA <= 0.0 || lenB <= 0.0) {
        return 90.0;
    }
    double cosTheta = vectorDot(a, b) / (lenA * lenB);
    cosTheta = std::clamp(cosTheta, -1.0, 1.0);
    return std::acos(cosTheta) * 180.0 / kPi;
}

} // namespace

std::string TrimExtension(const std::string& name) {
    if (name.empty()) {
        return name;
    }
    const size_t slashPos = name.find_last_of("/\\");
    const size_t dotPos = name.find_last_of('.');
    if (dotPos == std::string::npos) {
        return name;
    }
    if (slashPos != std::string::npos && dotPos < slashPos) {
        return name;
    }
    return name.substr(0, dotPos);
}

std::string MakeExportFileName(const std::string& baseName, const char* extension) {
    std::string trimmed = baseName;
    if (trimmed.empty()) {
        trimmed = "structure";
    }
    std::string ext = extension ? extension : "";
    if (!ext.empty() && ext.front() != '.') {
        ext = "." + ext;
    }
    return trimmed + ext;
}

std::string BuildXsfContent(const ExportData& data) {
    std::ostringstream oss;
    oss.setf(std::ios::fixed);
    oss << "CRYSTAL\n";
    oss << "PRIMVEC\n";
    for (int i = 0; i < 3; ++i) {
        oss << std::setprecision(8)
            << data.cell[i][0] << " "
            << data.cell[i][1] << " "
            << data.cell[i][2] << "\n";
    }
    oss << "PRIMCOORD\n";
    oss << data.atoms.size() << " 1\n";

    const auto& elementDB = atoms::domain::ElementDatabase::getInstance();
    for (const auto& atom : data.atoms) {
        int atomicNumber = elementDB.getAtomicNumber(atom.symbol);
        if (atomicNumber < 0) {
            atomicNumber = 0;
        }
        oss << atomicNumber << " "
            << std::setprecision(8)
            << atom.position[0] << " "
            << atom.position[1] << " "
            << atom.position[2] << "\n";
    }
    return oss.str();
}

std::string BuildCifContent(const ExportData& data) {
    std::ostringstream oss;
    oss.setf(std::ios::fixed);
    const double aLen = vectorLength(data.cell[0]);
    const double bLen = vectorLength(data.cell[1]);
    const double cLen = vectorLength(data.cell[2]);
    const double alpha = angleDeg(data.cell[1], data.cell[2]);
    const double beta = angleDeg(data.cell[0], data.cell[2]);
    const double gamma = angleDeg(data.cell[0], data.cell[1]);

    std::string name = data.name.empty() ? "structure" : data.name;
    oss << "data_" << name << "\n";
    oss << "_symmetry_space_group_name_H-M    'P 1'\n";
    oss << "_cell_length_a    " << std::setprecision(6) << aLen << "\n";
    oss << "_cell_length_b    " << std::setprecision(6) << bLen << "\n";
    oss << "_cell_length_c    " << std::setprecision(6) << cLen << "\n";
    oss << "_cell_angle_alpha " << std::setprecision(6) << alpha << "\n";
    oss << "_cell_angle_beta  " << std::setprecision(6) << beta << "\n";
    oss << "_cell_angle_gamma " << std::setprecision(6) << gamma << "\n";
    oss << "loop_\n";
    oss << "_atom_site_label\n";
    oss << "_atom_site_type_symbol\n";
    oss << "_atom_site_fract_x\n";
    oss << "_atom_site_fract_y\n";
    oss << "_atom_site_fract_z\n";

    float inv[3][3];
    atoms::domain::calculateInverseMatrix(data.cell, inv);
    int index = 1;
    for (const auto& atom : data.atoms) {
        float frac[3] = {0.0f, 0.0f, 0.0f};
        atoms::domain::cartesianToFractional(atom.position, frac, inv);
        oss << atom.symbol << index << " " << atom.symbol << " "
            << std::setprecision(6)
            << frac[0] << " " << frac[1] << " " << frac[2] << "\n";
        ++index;
    }

    return oss.str();
}

std::string BuildMolContent(const ExportData& data) {
    std::ostringstream oss;
    oss.setf(std::ios::fixed);
    std::string name = data.name.empty() ? "structure" : data.name;
    oss << name << "\n";
    oss << "Crystal-Viewer\n\n";

    const int atomCount = static_cast<int>(data.atoms.size());
    oss << std::setw(3) << atomCount
        << std::setw(3) << 0
        << "  0  0  0  0  0  0  0  0  0  0999 V2000\n";

    for (const auto& atom : data.atoms) {
        oss << std::setw(10) << std::setprecision(4) << atom.position[0]
            << std::setw(10) << std::setprecision(4) << atom.position[1]
            << std::setw(10) << std::setprecision(4) << atom.position[2]
            << " " << std::setw(2) << atom.symbol
            << " 0  0  0  0  0  0  0  0  0  0  0  0\n";
    }
    oss << "M  END\n";
    return oss.str();
}

} // namespace file::application
