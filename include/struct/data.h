#ifndef INCLUDE_DATA_H
#define INCLUDE_DATA_H

#include "common.h"
#include "type.h"

constexpr cInt WIDTH = 1920;
constexpr cInt HEIGHT = 1080;
constexpr cInt MAX_FRAMES = 4;
constexpr cInt MAX_FRAMES_IN_FLIGHT = 2;
constexpr cInt MAX_FRAMES_IN_FLIGHT_UI_VERSION = 3;
constexpr cInt CREATESURFACE_VKWIN32SURFACECREATEINFOKHR = 0;
constexpr cInt MAX_BONES = 256; // 이 bone 수는 PC 기준으로 임시로 지정, 모바일 이나 다른 확경에서는 또 다르게 설정해야 한다

extern const std::vector<const char *> validationLayers;
extern const std::vector<const char *> coreDeviceExtensions;
extern const std::vector<VkDynamicState> dynamicStates;
extern const cString RESOURCE_PATH;
extern const cString SHADER_PATH;
extern const cString MODEL_PATH;
extern const cString TEXTURE_PATH;
extern const cString TEST_TEXTURE_PATH;
extern const cString TEST_TEXTURE_PATH_ARRAY0;
extern const cString TEST_TEXTURE_PATH_ARRAY1;
extern const cString TEST_TEXTURE_PATH_ARRAY2;
extern const cString TEST_TEXTURE_PATH_ARRAY3;
extern const cString TEST_TEXTURE_PATH_ARRAY4;
extern const cString TEST_TEXTURE_PATH_ARRAY5;
extern const cString CUBE_TEXTURE_PATH;
extern const cString DUMMY_TEXTURE_PATH;
extern const cBool enableValidationLayers;

extern const std::vector<Vertex> cube;
extern const std::vector<Vertex> skyboxVertices;
extern const std::vector<Vertex> DepthTestVertices;
extern const std::vector<Vertex> SquareTestVertices;
extern const std::vector<cUint32_t> DepthTestIndices;
extern const std::vector<cUint32_t> SquareTestIndices_;
extern const std::vector<cUint32_t> cubeindices_;
extern const std::vector<cUint32_t> skyboxIndices;

// 방향광 설정. GUI 가 값을 바꾸고, Application 이 매 프레임 FrameSceneData 로 옮겨 Renderer 에 넘긴다.
struct LightSettings
{
    cVec3 color{1.0f};
    cFloat intensity = 28.454f;
    cFloat elevation = 65.2f;  // 고도 (도)
    cFloat azimuth = -143.8f;  // 방위 (도)

    // 구면 좌표 -> 표면에서 빛을 향하는 단위 벡터
    cVec3 getDirection() const
    {
        const cFloat elevationRad = glm::radians(this->elevation);
        const cFloat azimuthRad = glm::radians(this->azimuth);
        return cVec3(glm::cos(elevationRad) * glm::sin(azimuthRad),
                     glm::sin(elevationRad),
                     glm::cos(elevationRad) * glm::cos(azimuthRad));
    }

    cVec3 getRadiance() const
    {
        return this->intensity * this->color;
    }
};

// 프러스텀 컬링 결과 (GUI 표시용)
struct CullingStats
{
    cUint32_t totalMeshes = 0;
    cUint32_t culledMeshes = 0;
    cUint32_t renderedMeshes = 0;
};

// Application -> Renderer 로 매 프레임 넘기는 씬 값. Renderer 가 SceneDataUBO 로 옮겨 올린다.
struct FrameSceneData
{
    cMat4 view{1.0f};
    cMat4 projection{1.0f};
    cMat4 lightSpaceMatrix{1.0f};
    cVec3 cameraPos{0.0f};
    cVec3 lightDir{0.0f, 1.0f, 0.0f};
    cVec3 lightColor{1.0f};
};

#endif // INCLUDE_DATA_H
