/**
 * @file data_gateway_factory.h
 * @brief DataActions가 사용할 기본 gateway provider 계약을 선언한다.
 *
 * @details Phase 8 책임 분리: application layer는 concrete legacy adapter를 include하지 않고
 * DataAtomsGateway port만 요청한다. 실제 adapter 생성은 data/infrastructure에서 구현한다.
 */
#pragma once

#include "data_atoms_gateway.h"

namespace data::application {

/**
 * @brief 현재 runtime에서 사용할 DataAtomsGateway instance를 반환한다.
 */
DataAtomsGateway& DefaultDataAtomsGateway();

} // namespace data::application
