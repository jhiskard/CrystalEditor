/**
 * @file data_gateway_factory.cpp
 * @brief 기본 Data gateway를 legacy infrastructure adapter에 연결한다.
 */
#include "../application/data_gateway_factory.h"

#include "legacy_atoms_template_data_gateway.h"

namespace data::application {

DataAtomsGateway& DefaultDataAtomsGateway() {
    static data::infrastructure::LegacyAtomsTemplateDataGateway gateway;
    return gateway;
}

} // namespace data::application
