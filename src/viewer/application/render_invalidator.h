/**
 * @file render_invalidator.h
 * @brief application service가 사용하는 render invalidation port를 선언한다.
 *
 * @details feature code가 legacy VtkViewer singleton에 직접 의존하지 않고
 * Viewer 갱신을 요청할 수 있게 하는 작은 interface이다. Phase 2에서는 계약과
 * legacy adapter만 추가하고 기존 runtime caller는 아직 재연결하지 않는다.
 */
#pragma once

namespace viewer::application {

class IRenderInvalidator {
public:
    virtual ~IRenderInvalidator() = default;

    /**
     * @brief 다음 frame에서 Viewer scene을 다시 렌더링하도록 요청한다.
     */
    virtual void RequestRender() = 0;
};

} // namespace viewer::application
