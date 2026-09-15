/**
 * @file element_database.h
 * @brief 원소 기본 물성, Jmol 색상, 주기율표 metadata lookup API를 선언한다.
 *
 * @details ElementDatabase는 atoms 기능에서 atom radius/color/name/mass/period/group 값을
 * 조회하는 기준 singleton이다. AtomsSceneRuntime의 atom 생성, bond 거리 판정, surrounding atom 생성,
 * periodic table UI가 이 API를 통해 원소 기본값을 얻는다.
 *
 * @note 이 파일은 domain 계층에 있으므로 ImGui 타입을 직접 노출하지 않는다. 색상은 Color4f로
 * 저장하고 UI 변환은 ui::widgets::ui_color_utils.h에서 처리한다.
 * @warning 원소 기본 radius나 색상 값을 바꾸면 atom 표시 크기, bond 생성 거리, periodic table UI,
 * structure import 결과의 기본 시각화가 함께 바뀐다.
 */
#pragma once

#include <string>
#include <unordered_map>
#include <vector>

#include "color.h"

namespace atoms {
namespace domain {

/**
 * @brief Periodic table UI와 filter에서 사용하는 원소 분류 category.
 */
enum class ElementClassification {
    ALL_ELEMENTS = 0,          ///< 모든 원소.
    NON_METALS,                ///< 비금속.
    ALKALI_METALS,             ///< 알칼리 금속.
    ALKALINE_EARTH_METALS,     ///< 알칼리 토금속.
    TRANSITION_METALS,         ///< 전이 금속.
    POST_TRANSITION_METALS,    ///< 전이후 금속.
    METALLOID,                 ///< 준금속.
    HALOGENS,                  ///< 할로젠.
    NOBLE_GASES,               ///< 비활성 기체.
    LANTHANIDE,                ///< 란타넘족.
    ACTINIDE                   ///< 악티늄족.
};

/**
 * @brief 원소 분류 enum을 UI 표시용 문자열로 변환한다.
 *
 * @param[in] classification 변환할 원소 분류 enum 값.
 * @return classification에 대응하는 영문 label. 알 수 없는 값이면 "Unknown".
 */
const char* getClassificationName(ElementClassification classification);

/**
 * @brief Periodic table상의 행/열 위치를 표현한다.
 *
 * @details period는 일반 주기 1~7과 f-block 표시용 8/9를 포함한다. group은 1~18 범위를
 * 기대하며, 알 수 없는 원소는 period/group 모두 0으로 반환된다.
 */
struct PeriodicTablePosition {
    int period; ///< 주기 번호. 0이면 unknown.
    int group;  ///< 족 번호. 0이면 unknown.

    /**
     * @brief unknown 위치로 초기화한다.
     */
    PeriodicTablePosition() : period(0), group(0) {}

    /**
     * @brief 지정한 period/group 위치를 생성한다.
     *
     * @param[in] p 주기 번호.
     * @param[in] g 족 번호.
     */
    PeriodicTablePosition(int p, int g) : period(p), group(g) {}
};

/**
 * @brief 하나의 화학 원소에 대한 domain 기본 metadata.
 *
 * @details atomicRadius와 covalentRadius는 현재 동일 값으로 초기화되며, covalentRadius는
 * atom 기본 반지름과 bond 생성 거리 판정에 사용된다. defaultColor는 Jmol 색상 표를 Color4f로
 * 저장한 값이다.
 */
struct ElementInfo {
    std::string symbol; ///< 원소 기호. 예: "H", "C", "O".
    std::string name; ///< 영문 원소명.
    float atomicRadius; ///< 표시용 원자 반지름 기준값.
    float covalentRadius; ///< 공유결합 반지름. atom 기본 반지름과 bond 판정에 사용된다.
    Color4f defaultColor; ///< Jmol 기본 색상.
    int atomicNumber; ///< 원자 번호 Z.
    float atomicMass; ///< 원자량 amu.
    std::string group; ///< 주기율표 족 문자열. 예: "1", "18", "Unknown".
    int period; ///< 주기 번호.
    int groupNumber; ///< 주기율표 족 번호. unknown이면 0.
    std::string classification; ///< 원소 분류 문자열. 예: "Non-metals".

    /**
     * @brief 모든 원소 metadata 필드를 지정해 생성한다.
     */
    ElementInfo(const std::string& sym, const std::string& nm,
        float aRadius, float cRadius,
        const Color4f& color,
        int atomicNum, float mass,
        const std::string& grp, int per,
        int groupNum, const std::string& classif);

    /**
     * @brief container 삽입과 기본 생성에 사용하는 default constructor.
     */
    ElementInfo() = default;
};

/**
 * @brief 원소 기호를 기준으로 기본 물성값과 주기율표 metadata를 제공하는 singleton.
 *
 * @details 첫 getInstance() 호출 시 initializeDatabase()가 정적 배열 데이터를 m_elements에 적재한다.
 * 호출자는 반환된 const ElementInfo 포인터를 소유하지 않으며, ElementDatabase lifetime 동안만
 * 유효하다고 보면 된다.
 *
 * @warning m_elements의 key와 ElementInfo::symbol은 atom 생성, bond radius 계산, periodic table UI의
 * 공통 기준이다. symbol normalization 정책을 바꾸면 이 호출부들을 함께 확인해야 한다.
 */
class ElementDatabase {
public:
    /**
     * @brief 전역 ElementDatabase singleton을 반환한다.
     *
     * @return 초기화가 완료된 ElementDatabase instance.
     */
    static ElementDatabase& getInstance();

    /**
     * @brief 원소 기호에 해당하는 metadata를 조회한다.
     *
     * @param[in] symbol 원소 기호. 예: "H", "C".
     * @return 등록된 ElementInfo 포인터. 없으면 nullptr.
     */
    const ElementInfo* getElementInfo(const std::string& symbol) const;

    /**
     * @brief 원소 기호가 database에 등록되어 있는지 확인한다.
     *
     * @param[in] symbol 원소 기호.
     * @return 등록되어 있으면 true.
     */
    bool hasElement(const std::string& symbol) const;

    /**
     * @brief atom 생성과 bond 판정에 사용할 기본 반지름을 조회한다.
     *
     * @param[in] symbol 원소 기호.
     * @return 등록된 원소의 covalent radius. 없으면 1.0f.
     */
    float getDefaultRadius(const std::string& symbol) const;

    /**
     * @brief 원소의 Jmol 기본 색상을 조회한다.
     *
     * @param[in] symbol 원소 기호.
     * @return 등록된 원소의 defaultColor. 없으면 중립 회색 Color4f(0.7, 0.7, 0.7, 1.0).
     */
    Color4f getDefaultColor(const std::string& symbol) const;

    /**
     * @brief 원소의 영문 이름을 조회한다.
     *
     * @param[in] symbol 원소 기호.
     * @return 등록된 원소 이름. 없으면 "Unknown".
     */
    std::string getElementName(const std::string& symbol) const;

    /**
     * @brief 원소의 원자량을 조회한다.
     *
     * @param[in] symbol 원소 기호.
     * @return 등록된 원자량. 없으면 0.0f.
     */
    float getAtomicMass(const std::string& symbol) const;

    /**
     * @brief 원소의 원자 번호를 조회한다.
     *
     * @param[in] symbol 원소 기호.
     * @return 등록된 원자 번호. 없으면 0.
     */
    int getAtomicNumber(const std::string& symbol) const;

    /**
     * @brief 원소의 periodic table 위치를 조회한다.
     *
     * @param[in] symbol 원소 기호.
     * @return period/group 위치. 없으면 (0, 0).
     */
    PeriodicTablePosition getElementPosition(const std::string& symbol) const;

    /**
     * @brief 원소 분류 문자열을 조회한다.
     *
     * @param[in] symbol 원소 기호.
     * @return 등록된 분류 문자열. 없으면 "Unknown".
     */
    std::string getElementClassification(const std::string& symbol) const;

    /**
     * @brief 지정한 분류에 속한 원소 기호 목록을 반환한다.
     *
     * @param[in] classification 조회할 분류 문자열.
     * @return atomic number 오름차순으로 정렬된 원소 기호 목록.
     */
    std::vector<std::string> getElementsByClassification(const std::string& classification) const;

    /**
     * @brief 원자 번호로 원소 분류 문자열을 조회한다.
     *
     * @param[in] Z 원자 번호.
     * @return 등록된 분류 문자열. 없으면 "Unknown".
     */
    std::string getClassificationByAtomicNumber(int Z) const;

    /**
     * @brief 원소의 족 번호를 조회한다.
     *
     * @param[in] symbol 원소 기호.
     * @return 등록된 group number. 없으면 0.
     */
    int getGroupNumber(const std::string& symbol) const;

    /**
     * @brief 원소의 주기 번호를 조회한다.
     *
     * @param[in] symbol 원소 기호.
     * @return 등록된 period number. 없으면 0.
     */
    int getPeriodNumber(const std::string& symbol) const;

    /**
     * @brief 등록된 모든 원소 기호를 반환한다.
     *
     * @return atomic number 오름차순으로 정렬된 원소 기호 목록.
     */
    std::vector<std::string> getAllSymbols() const;

    /**
     * @brief 등록된 원소 항목 수를 반환한다.
     *
     * @return m_elements size.
     */
    size_t getElementCount() const;

    /**
     * @brief 지정한 period에 속한 원소 기호 목록을 반환한다.
     *
     * @param[in] period 주기 번호.
     * @return 해당 period의 원소 기호 목록.
     */
    std::vector<std::string> getElementsByPeriod(int period) const;

    /**
     * @brief 지정한 group 문자열에 속한 원소 기호 목록을 반환한다.
     *
     * @param[in] group group 문자열. 예: "1", "18".
     * @return 해당 group의 원소 기호 목록.
     */
    std::vector<std::string> getElementsByGroup(const std::string& group) const;

private:
    /**
     * @brief singleton 내부 생성자. getInstance()에서만 사용한다.
     */
    ElementDatabase();
    ~ElementDatabase() = default;

    ElementDatabase(const ElementDatabase&) = delete;
    ElementDatabase& operator=(const ElementDatabase&) = delete;

    /**
     * @brief 정적 원소 배열 데이터를 m_elements lookup table로 적재한다.
     *
     * @post m_elements에 원소 기호별 ElementInfo가 채워진다.
     */
    void initializeDatabase();

    /**
     * @brief m_elements에 하나의 원소 metadata를 추가한다.
     */
    void addElement(const std::string& symbol, const std::string& name,
        float atomicRadius, float covalentRadius,
        const Color4f& color,
        int atomicNumber, float mass,
        const std::string& group, int period,
        int groupNumber, const std::string& classification);

    std::unordered_map<std::string, ElementInfo> m_elements; ///< symbol -> ElementInfo lookup table.
    bool m_initialized = false; ///< initializeDatabase() 완료 여부.
};

} // namespace domain
} // namespace atoms
