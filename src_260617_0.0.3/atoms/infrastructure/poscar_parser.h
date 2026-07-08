// atoms/infrastructure/poscar_parser.h
#pragma once

#include "vasp_structure_parser.h"

#include <string>

namespace atoms {
namespace infrastructure {

class PoscarParser {
public:
    struct ParseResult {
        bool success = false;
        std::string errorMessage;
        VaspStructure structure;
    };

    static ParseResult parse(const std::string& filePath);
    static ParseResult parseFromString(const std::string& content);
};

} // namespace infrastructure
} // namespace atoms
