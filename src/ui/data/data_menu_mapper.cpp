/**
 * @file data_menu_mapper.cpp
 * @brief Data menu label과 domain request 매핑 helper 구현.
 */
#include "data_menu_mapper.h"

namespace ui::data {

const char* DataMenuLabel(::data::domain::DataMenuRequest request) {
    using ::data::domain::DataMenuRequest;
    switch (request) {
    case DataMenuRequest::Isosurface:
        return "Isosurface";
    case DataMenuRequest::Surface:
        return "Surface";
    case DataMenuRequest::Volumetric:
        return "Volumetric";
    case DataMenuRequest::Plane:
        return "Plane";
    case DataMenuRequest::MagnetizationArrow:
        return "Magnetization Arrow";
    }
    return "Isosurface";
}

} // namespace ui::data
