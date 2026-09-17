/**
 * @file charge_density_window_controller.h
 * @brief Charge Density UI가 사용하는 application-level data boundary를 선언한다.
 */
#pragma once

#include "../domain/grid_data_entry.h"
#include "../../common/colormap.h"

#include <array>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

class AtomsSceneRuntime;

namespace data::application {

enum class ChargeDensitySlicePlane {
    XY = 0,
    XZ = 1,
    YZ = 2,
    Miller = 3
};

struct ChargeDensityGridBlock {
    std::string label;
    std::array<int, 3> gridShape = {0, 0, 0};
    std::vector<float> density;
    float minValue = 0.0f;
    float maxValue = 0.0f;
};

struct ChargeDensityGridData {
    bool success = false;
    std::string errorMessage;
    float lattice[3][3] = {};
    float gridOrigin[3] = {0.0f, 0.0f, 0.0f};
    data::domain::GridCoordinateConvention coordinateConvention =
        data::domain::GridCoordinateConvention::PeriodicPoint;
    std::array<int, 3> gridShape = {0, 0, 0};
    std::vector<float> density;
    float minValue = 0.0f;
    float maxValue = 0.0f;
    std::vector<ChargeDensityGridBlock> volumetricBlocks;
};

struct ChargeDensityGridMeshEntry {
    int32_t id = -1;
    std::string name;
    bool visible = false;
};

struct ChargeDensityAtomSampleSource {
    uint32_t id = 0;
    uint32_t originalAtomId = 0;
    std::string symbol;
    std::array<float, 3> position = {0.0f, 0.0f, 0.0f};
    bool isSurrounding = false;
    size_t originalSerial = 0;
};

struct MagnetizationArrowSample {
    std::array<double, 3> start = {0.0, 0.0, 0.0};
    std::array<double, 3> vector = {0.0, 0.0, 0.0};
    double magnitude = 0.0;
    uint32_t atomId = 0;
    std::string element;
    std::string label;
    bool visible = true;
    bool isSurrounding = false;
    uint32_t originalAtomId = 0;
};

class ChargeDensityRenderSession {
public:
    virtual ~ChargeDensityRenderSession() = default;

    virtual bool loadFromFile(const std::string& filePath) = 0;
    virtual bool loadFromGridData(const ChargeDensityGridData& data) = 0;
    virtual void clear() = 0;

    virtual void setIsosurfaceValue(float value) = 0;
    virtual void setIsosurfaceColor(float r, float g, float b, float alpha) = 0;
    virtual void setIsosurfaceVisible(bool visible) = 0;
    virtual void addIsosurface(float value, float r, float g, float b, float alpha) = 0;
    virtual void setIsosurfaceColorForValue(float value, float r, float g, float b, float alpha) = 0;
    virtual void clearIsosurfaces() = 0;

    virtual void setSlicePlane(ChargeDensitySlicePlane plane) = 0;
    virtual void setSlicePosition(float position) = 0;
    virtual void setSliceMillerIndices(int h, int k, int l) = 0;
    virtual void setSliceVisible(bool visible) = 0;
    virtual bool isSliceVisible() const = 0;
    virtual bool getSliceValues(
        std::vector<float>& values,
        int& width,
        int& height,
        int millerMaxResolution) const = 0;
    virtual bool captureRenderedSliceImage(
        std::vector<uint8_t>& pixels,
        int& width,
        int& height) = 0;

    virtual void setColorMap(common::ColorMapPreset colorMap) = 0;
    virtual void setValueRange(float minValue, float maxValue) = 0;
    virtual void setColorCurve(float midpoint, float sharpness) = 0;

    virtual bool hasData() const = 0;
    virtual std::array<int, 3> getGridShape() const = 0;
    virtual float getMinValue() const = 0;
    virtual float getMaxValue() const = 0;
};

class MagnetizationArrowRenderSession {
public:
    virtual ~MagnetizationArrowRenderSession() = default;

    virtual void setSamples(std::vector<MagnetizationArrowSample> samples) = 0;
    virtual void setVisible(bool visible) = 0;
    virtual void setArrowScaleFactor(float value) = 0;
    virtual void setArrowLengthScale(float value) = 0;
    virtual void setHeadScaleFactor(float value) = 0;
    virtual void setHeadRadiusFactor(float value) = 0;
    virtual void setHeadHeightFactor(float value) = 0;
    virtual void setColor(float r, float g, float b) = 0;
    virtual void rebuild() = 0;
    virtual void clear() = 0;
};

class ChargeDensityWindowController {
public:
    static std::unique_ptr<ChargeDensityRenderSession> CreateRenderSession(
        AtomsSceneRuntime* atomsSceneRuntime);
    static std::unique_ptr<MagnetizationArrowRenderSession> CreateMagnetizationArrowSession();

    static ChargeDensityGridData ParseChargeDensityFile(const std::string& filePath);
    static ChargeDensityGridData BuildGridData(const data::domain::GridDataEntry& entry);
    static void DownloadSlicePng(
        const uint8_t* data,
        int width,
        int height,
        const std::string& filename);

    static int32_t GetCurrentStructureId(AtomsSceneRuntime* atomsSceneRuntime);
    static int32_t GetChargeDensityStructureId(AtomsSceneRuntime* atomsSceneRuntime);
    static void SetChargeDensityStructureIdToCurrent(AtomsSceneRuntime* atomsSceneRuntime);
    static bool IsStructureVisible(AtomsSceneRuntime* atomsSceneRuntime, int32_t structureId);
    static bool IsAtomVisible(AtomsSceneRuntime* atomsSceneRuntime, uint32_t atomId);
    static bool IsAtomGroupVisible(AtomsSceneRuntime* atomsSceneRuntime, const std::string& symbol);
    static std::string GetLoadedFileName(AtomsSceneRuntime* atomsSceneRuntime);
    static std::string GetStructureName(AtomsSceneRuntime* atomsSceneRuntime, int32_t structureId);

    static std::vector<ChargeDensityGridMeshEntry> CollectGridMeshes(
        AtomsSceneRuntime* atomsSceneRuntime);
    static void SetGridMeshVisible(int32_t meshId, bool visible);
    static common::ColorMapPreset GetGridMeshColorMapPreset(int32_t meshId);

    static std::vector<ChargeDensityAtomSampleSource> GetMagnetizationAtomSources(
        AtomsSceneRuntime* atomsSceneRuntime);
};

} // namespace data::application
