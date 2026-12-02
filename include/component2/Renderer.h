#ifndef VK_RENDERER_INCLUDE_2_H_
#define VK_RENDERER_INCLUDE_2_H_

#include "data.h"
#include "ubo.h"

#include "DescriptorSetHandle.h"
#include "Context.h"
#include "Image2D.h"
#include "SamplerHandle.h"
#include "PipelineHandle.h"
#include "ViewFrustum.h"
#include "Model.h"
#include "UniformBuffer2.h"
#include "ShaderManager.h"

#include "RenderGraph.h"
#include "SwapChain.h"
#include "geometry.h"

#include <unordered_map>

namespace vkengine
{

    class ClothDataManagement;

    struct InstanceConfig
    {
        cUint32_t maxInstances = 0;             // 최대 인스턴스 수
        cUint32_t currentInstanceCount = 0;     // 현재 인스턴스 수
        cUint32_t currentModelIndex = 0;        // 현재 모델 인덱스
        cBool isInstanced = false;              // 인스턴싱 활성화 여부
    };

    class Renderer
    {
    public:
        // 렌더러 생성자 - Vulkan 컨텍스트, 셰이더 매니저, 프레임 수, 리소스 경로 초기화
        Renderer(Context &ctx, ShaderManager &shadermanager,
                    SwapChain &swapchain,
                    const cUint32_t &MaxFramesFlight,
                    const cString &assetsPath,
                    const cString &shaderPath);

        ~Renderer();
        void cleanup();

        void update(cUint32_t frameIndex, const FrameSceneData &scene, const std::vector<Model> &models);
        void render(
            VkCommandBuffer cmd,
            uint32_t currentFrame,
            uint32_t imageIndex,
            std::vector<Model> &models,
            VkViewport viewport,
            VkRect2D scissor);

        void buildRenderGraph(cString renderGraphFilePath);
        void resize(uint32_t width, uint32_t height);

        void initModelResources(
            std::vector<Model> &models,
            VkFormat outColorFormat,
            VkFormat depthFormat,
            cUint32_t swapChainWidth,
            cUint32_t swapChainHeight);

        void setClothData(ClothDataManagement *clothData);
        void setClothMaterial(const MaterialData &material);
        const MaterialData &getClothMaterial() const { return this->clothMaterial; }

        void cullModels(std::vector<Model> &models, const cMat4 &viewProjection);
        const CullingStats &getCullingStats() const;
        cBool isFrustumCullingEnabled() const;
        void setFrustumCullingEnabled(cBool enabled);

        // 디버그 라인(AABB 와이어프레임 등) - 매 프레임 그리고 싶은 라인을 addDebug*로 쌓은 뒤 render()를 호출하면
        // debugLine 패스에서 한 번에 그려지고, 다음 clearDebugLines() 전까지는 그대로 유지됨
        void clearDebugLines();
        void addDebugLine(const cVec3 &a, const cVec3 &b, const cVec3 &color);
        void addDebugAABB(const AABB &box, const cVec3 &color);

        void createInstanceBuffers(cUint32_t maxInstanceCount, cUint32_t modelIndex);
        void updateInstance(cUint32_t instanceCount);

        SkyOptionsUBO &getSkyOptionsUBO()
        {
            return this->skyOptionsUBO;
        }
        OptionsUBO &getOptionsUBO()
        {
            return this->optionsUBO;
        }
        PostProcessingOptionsUBO &getPostProcessingOptionsUBO()
        {
            return this->postOptionsUBO;
        }
        SSAOParamsUBO &getSSAOParamsUBO()
        {
            return this->ssaoParamsUBO;
        }
        BaseBuffer2 &getSphereinstanceBuffer(cUint32_t frameIndex)
        {
            return this->sphereinstanceBuffers[frameIndex];
        }
        DrawModelResource &getDrawInstanceResource()
        {
            return this->instanceData;
        }

    private:
        const cUint32_t MaxFramesFlight;
        const cString assetsPath;
        const cString shaderPath;

        Context &ctx;
        ShaderManager &shaderManager;
        RenderGraph renderGraph;

        // 파이프 라인 핸들 매핑 - 파이프라인 이름으로 핸들 관리
        std::unordered_map<cString, PipelineHandle> pipelines;

        // Resources
        std::vector<Model> *currentModels;
        VkViewport currentViewport;
        VkRect2D currentScissor;
        BaseBuffer2 materialStorageBuffer;
        std::vector<BaseBuffer2> sphereinstanceBuffers; // Sphere 인스턴스 데이터용 버퍼
        InstanceConfig instanceConfig;
        DrawModelResource instanceData; // 인스턴스 데이터 구조체

        TextureTable table;
        DescriptorSetHandle materialDescriptorSet;
        
        SceneDataUBO sceneDataUBO;
        SkyOptionsUBO skyOptionsUBO;
        OptionsUBO optionsUBO;
        BoneDataUBO boneDataUBO;
        PostProcessingOptionsUBO postOptionsUBO;
        SSAOParamsUBO ssaoParamsUBO;
        
        std::vector<UniformBuffer2<SceneDataUBO>> sceneDataUniform;
        std::vector<UniformBuffer2<SkyOptionsUBO>> skyOptionsUniform;
        std::vector<UniformBuffer2<OptionsUBO>> optionsUniform;
        std::vector<UniformBuffer2<BoneDataUBO>> boneDataUniform;
        std::vector<UniformBuffer2<PostProcessingOptionsUBO>> postOptionsUniform;
        std::vector<UniformBuffer2<SSAOParamsUBO>> ssaoParamsUniform;
        
        std::vector<DescriptorSetHandle> SceneSkyOptionsStates{};
        std::vector<DescriptorSetHandle> SceneOptionsBoneDataSets{};
        std::vector<DescriptorSetHandle> PostDescriptorSets{};
        std::vector<DescriptorSetHandle> lightDeferredDescriptorSets{};
        std::vector<DescriptorSetHandle> ssaoDescriptorSets{};
        std::vector<DescriptorSetHandle> physicsInstanceDescriptorSets; // Sphere 인스턴스 데이터용 디스크립터셋
        DescriptorSetHandle ssaoBlurDescriptorSet;

        SamplerHandle samplerLinearRepeat;
        SamplerHandle samplerLinearClamp;
        SamplerHandle samplerAnisoRepeat;
        SamplerHandle samplerAnisoClamp;
        SamplerHandle samplerShadowMap;

        DescriptorSetHandle skyDescriptorSet;
        DescriptorSetHandle shadowMapSet;

        // 디버그 라인 렌더링 (AABB 와이어프레임 등)
        static constexpr cUint32_t kMaxDebugLineVertices = 65536;
        std::vector<LineVertex> debugLineVertices;
        std::vector<BaseBuffer2> debugLineVertexBuffers; // per frame-in-flight, host-visible + mapped
        std::vector<DescriptorSetHandle> debugLineDescriptorSets;

        // 천 렌더링 — 버퍼는 ClothDataManagement 가 들고 있고 여기서는 빌려 쓴다.
        // set 0 = SceneDataUBO (debugLine 과 같은 레이아웃) / set 1 = 천 정점 SSBO / set 2 = materialDescriptorSet
        ClothDataManagement *clothData = nullptr;
        std::vector<DescriptorSetHandle> clothDescriptorSets;

        // 전역 머티리얼 버퍼에서 천이 쓰는 칸. initModelResources() 가 모델 머티리얼 뒤에 하나 예약한다.
        // 천은 모델 로드 경로를 타지 않고 Application 생성 뒤에 만들어지므로 미리 자리를 잡아 둔다.
        cUint32_t clothMaterialIndex = 0;
        MaterialData clothMaterial{};     // GUI 가 편집하는 CPU 사본
        cBool clothMaterialDirty = false; // true 면 다음 render() 에서 GPU 로 올린다

        // clothMaterialDirty 일 때 머티리얼 버퍼의 천 칸을 커맨드 버퍼 안에서 갱신한다.
        void flushClothMaterial(VkCommandBuffer cmd);

        // 애니메이션 모델의 본 행렬을 boneDataUBO 에 옮긴다 (업로드는 update() 가 한다).
        void updateBoneData(const std::vector<Model> &models);

        ViewFrustum viewFrustum{};
        cBool frustumCullingEnabled{true};
        CullingStats cullingStats;
        std::unordered_map<cString, std::shared_ptr<Image2D>> images;

        // 랜더링을 위한 리소스 생성 함수들
        // PBR, 스카이박스, 포스트 프로세싱, 쉐도우 맵 파이프라인 생성
        // 렌더 타겟, 텍스처, 샘플러, 스카이박스 IBL 텍스처 생성
        // Scene, Sky, Options, BoneData, PostProcessing 유니폼 버퍼 및 디스크립터 셋 생성
        void createPipelines(const VkFormat colorFormat, const VkFormat depthFormat);
        void createTextures(cUint32_t swapchainWidth, cUint32_t swapchainHeight);
        void createUniformBuffers();

        void makeShadowMap(VkCommandBuffer cmd, cUint32_t currentFrame, cUint32_t imageIndex);
        void makePBRDeferredPass(VkCommandBuffer cmd, cUint32_t currentFrame, cUint32_t imageIndex);
        void makeSSAOPass(VkCommandBuffer cmd, cUint32_t currentFrame, cUint32_t imageIndex);
        void makeSSAOBlurPass(VkCommandBuffer cmd, cUint32_t currentFrame, cUint32_t imageIndex);
        void makeLightDeferredPass(VkCommandBuffer cmd, cUint32_t currentFrame, cUint32_t imageIndex);
        void makePostProcessPass(VkCommandBuffer cmd, cUint32_t currentFrame, cUint32_t imageIndex);
        void makeSkyboxProcessPass(VkCommandBuffer cmd, cUint32_t currentFrame, cUint32_t imageIndex);
        void makeDebugLinePass(VkCommandBuffer cmd, cUint32_t currentFrame, cUint32_t imageIndex);
        void makeInstancePass(VkCommandBuffer cmd, cUint32_t currentFrame, cUint32_t imageIndex);
        void makeClothPass(VkCommandBuffer cmd, cUint32_t currentFrame, cUint32_t imageIndex);

        // Helper functions for creating rendering structures
        // 컬러 어태치먼트 정보 생성
        VkRenderingAttachmentInfo
        createColorAttachment(VkImageView imageView,
                              VkAttachmentLoadOp loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR,
                              VkClearColorValue clearColor = {0.0f, 0.0f, 0.0f, 0.0f},
                              VkImageView resolveImageView = VK_NULL_HANDLE,
                              VkResolveModeFlagBits resolveMode = VK_RESOLVE_MODE_NONE) const;

        // 깊이 어태치먼트 정보 생성
        VkRenderingAttachmentInfo
        createDepthAttachment(VkImageView imageView,
                              VkAttachmentLoadOp loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR,
                              float clearDepth = 1.0f, VkImageView resolveImageView = VK_NULL_HANDLE,
                              VkResolveModeFlagBits resolveMode = VK_RESOLVE_MODE_NONE) const;
    };
}

#endif // !VK_RENDERER_INCLUDE_H_
