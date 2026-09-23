/**
 * @file utilities_menu_mapper.cpp
 * @brief Utilities menu label mapping 구현.
 */
#include "utilities_menu_mapper.h"

namespace ui::utilities {

const char* UtilitiesMenuLabel(::utilities::domain::UtilitiesMenuRequest request) {
    switch (request) {
    case ::utilities::domain::UtilitiesMenuRequest::BrillouinZone:
        return "Brillouin Zone";
    case ::utilities::domain::UtilitiesMenuRequest::LatticePlane:
        return "Lattice Plane";
    }
    return "Brillouin Zone";
}

} // namespace ui::utilities
