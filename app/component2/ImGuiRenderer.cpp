#include "ImGuiRenderer.h"

#include "Model.h"
#include "Camera2.h"


namespace vkengine {
    namespace gui {
        
        ImGuiRenderer::ImGuiRenderer(Context& context, ShaderManager& shaderManager, VkFormat colorFormat, std::string path)
            : ctx(context), shaderManager(shaderManager),
            fontImage(context), fontSampler(context), pushConsts(context), pipelineHandle(context, shaderManager)
        {
            pipelineHandle.createByName("gui", colorFormat);
            pushConsts.setStageFlags(VK_SHADER_STAGE_VERTEX_BIT);

            // ImGUI 초기화 설정
            ImGui::CreateContext();
            ImGuiStyle& style = ImGui::GetStyle();
            style.Colors[ImGuiCol_TitleBg] = ImVec4(1.0f, 0.0f, 0.0f, 1.0f);
            style.Colors[ImGuiCol_TitleBgActive] = ImVec4(1.0f, 0.0f, 0.0f, 1.0f);
            style.Colors[ImGuiCol_TitleBgCollapsed] = ImVec4(1.0f, 0.0f, 0.0f, 0.1f);
            style.Colors[ImGuiCol_MenuBarBg] = ImVec4(1.0f, 0.0f, 0.0f, 0.4f);
            style.Colors[ImGuiCol_Header] = ImVec4(0.8f, 0.0f, 0.0f, 0.4f);
            style.Colors[ImGuiCol_HeaderActive] = ImVec4(1.0f, 0.0f, 0.0f, 0.4f);
            style.Colors[ImGuiCol_HeaderHovered] = ImVec4(1.0f, 0.0f, 0.0f, 0.4f);
            style.Colors[ImGuiCol_FrameBg] = ImVec4(0.0f, 0.0f, 0.0f, 0.8f);
            style.Colors[ImGuiCol_CheckMark] = ImVec4(1.0f, 0.0f, 0.0f, 0.8f);
            style.Colors[ImGuiCol_SliderGrab] = ImVec4(1.0f, 0.0f, 0.0f, 0.4f);
            style.Colors[ImGuiCol_SliderGrabActive] = ImVec4(1.0f, 0.0f, 0.0f, 0.8f);
            style.Colors[ImGuiCol_FrameBgHovered] = ImVec4(1.0f, 1.0f, 1.0f, 0.1f);
            style.Colors[ImGuiCol_FrameBgActive] = ImVec4(1.0f, 1.0f, 1.0f, 0.2f);
            style.Colors[ImGuiCol_Button] = ImVec4(1.0f, 0.0f, 0.0f, 0.4f);
            style.Colors[ImGuiCol_ButtonHovered] = ImVec4(1.0f, 0.0f, 0.0f, 0.6f);
            style.Colors[ImGuiCol_ButtonActive] = ImVec4(1.0f, 0.0f, 0.0f, 0.8f);
            style.ScaleAllSizes(this->scale);
            ImGuiIO& io = ImGui::GetIO();
            io.FontGlobalScale = this->scale;

            {
                const cString latinFontName = path + "/Roboto-Medium.ttf";
                const cString koreanFontName =
                    path + "/NotoSansKR-Medium.ttf";

                const cFloat fontSize = 16.0f * this->scale;

                unsigned char* fontData = nullptr;
                int texWidth, texHeight;
                ImGuiIO& io = ImGui::GetIO();

                ImFontConfig config;
                config.MergeMode = false;
                // io.Fonts->AddFontFromFileTTF(latinFontName.c_str(), fontSize, &config,
                //     io.Fonts->GetGlyphRangesDefault());
                // config.MergeMode = true;
                config.OversampleH = 2;  // 폰트 품질 개선
                config.OversampleV = 1;

                io.Fonts->AddFontFromFileTTF(koreanFontName.c_str(), fontSize, &config,
                    io.Fonts->GetGlyphRangesKorean());
                    
                // 한글 폰트는 .gitignore 에 들어 있어 새로 클론하면 없을 수 있다.
                // if (std::filesystem::exists(koreanFontName))
                // {
                // }
                // else
                // {
                //     Log::printToLogger("Korean font not found, UI stays latin-only : %s",
                //         koreanFontName.c_str());
                // }

                io.Fonts->GetTexDataAsRGBA32(&fontData, &texWidth, &texHeight);

                if (!fontData)
                {
                    Log::exitToLogger("Failed to load font data from : %s", latinFontName.c_str());
                }
                
                this->fontImage.createTextureFromPixelData(fontData, texWidth, texHeight, 4, false);
            }

            fontSampler.createAnisoRepeat();
            fontImage.setSampler(fontSampler.getSampler());
            fontSet.create(this->ctx, { std::ref(fontImage) });
        }

        ImGuiRenderer::~ImGuiRenderer()
        {
            if (ImGui::GetCurrentContext())
            {
                ImGui::DestroyContext();
            }
        }
        
        void ImGuiRenderer::draw(const VkCommandBuffer cmd, cUint32_t frameIndex, VkImageView swapchainImageView, VkViewport viewport)
        {
            VkRenderingAttachmentInfo swapchainColorAttachment{ VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO };
            swapchainColorAttachment.imageView = swapchainImageView;
            swapchainColorAttachment.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
            swapchainColorAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_LOAD; // Preserve previous content
            swapchainColorAttachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;

            VkRenderingInfo colorOnlyRenderingInfo{ VK_STRUCTURE_TYPE_RENDERING_INFO_KHR };
            colorOnlyRenderingInfo.renderArea = { 0, 0, cUint32_t(viewport.width), cUint32_t(viewport.height) };
            colorOnlyRenderingInfo.layerCount = 1;
            colorOnlyRenderingInfo.colorAttachmentCount = 1;
            colorOnlyRenderingInfo.pColorAttachments = &swapchainColorAttachment;

            ImDrawData* imDrawData = ImGui::GetDrawData();
            int32_t vertexOffset = 0;
            int32_t indexOffset = 0;

            if ((!imDrawData) || (imDrawData->CmdListsCount == 0)) {
                return;
            }

            FrameGeometry& geometry = this->getFrameGeometry(frameIndex);

            if (geometry.vertexBuffer.getBuffer() == VK_NULL_HANDLE ||
                geometry.indexBuffer.getBuffer() == VK_NULL_HANDLE) {
                return;
            }

            vkCmdBeginRendering(cmd, &colorOnlyRenderingInfo);

            vkCmdSetViewport(cmd, 0, 1, &viewport);

            const auto temp = std::vector{ fontSet.get()};
            
            vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, this->pipelineHandle.getPipeline());
            vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, this->pipelineHandle.getPipelineLayout(), 0,
                cUint32_t(temp.size()), temp.data(), 0, NULL);

            ImGuiIO& io = ImGui::GetIO();
            auto& pc = this->pushConsts.getData();
            pc.scale = glm::vec2(2.0f / io.DisplaySize.x, 2.0f / io.DisplaySize.y);
            pc.translate = glm::vec2(-1.0f);
            pushConsts.push(cmd, this->pipelineHandle.getPipelineLayout());

            VkDeviceSize offsets[1] = { 0 };
            vkCmdBindVertexBuffers(cmd, 0, 1, &geometry.vertexBuffer.getBuffer(), offsets);
            vkCmdBindIndexBuffer(cmd, geometry.indexBuffer.getBuffer(), 0, VK_INDEX_TYPE_UINT16);

            for (cInt32_t i = 0; i < imDrawData->CmdListsCount; i++) {
                const ImDrawList* cmd_list = imDrawData->CmdLists[i];
                for (cInt32_t j = 0; j < cmd_list->CmdBuffer.Size; j++) {
                    const ImDrawCmd* pcmd = &cmd_list->CmdBuffer[j];
                    VkRect2D scissorRect;
                    
                    scissorRect.offset.x = std::max((cInt32_t)(pcmd->ClipRect.x), 0);
                    scissorRect.offset.y = std::max((cInt32_t)(pcmd->ClipRect.y), 0);
                    
                    scissorRect.extent.width = (cUint32_t)(pcmd->ClipRect.z - pcmd->ClipRect.x);
                    scissorRect.extent.height = (cUint32_t)(pcmd->ClipRect.w - pcmd->ClipRect.y);
                    
                    vkCmdSetScissor(cmd, 0, 1, &scissorRect);
                    vkCmdDrawIndexed(cmd, pcmd->ElemCount, 1, indexOffset, vertexOffset, 0);
                    
                    indexOffset += pcmd->ElemCount;
                }

                vertexOffset += cmd_list->VtxBuffer.Size;
            }

            vkCmdEndRendering(cmd);
        }

        void ImGuiRenderer::resize(cUint32_t width, cUint32_t height)
        {
            ImGuiIO& io = ImGui::GetIO();
            io.DisplaySize = ImVec2((float)(width), (float)(height));
        }
        
        ImGuiRenderer::FrameGeometry& ImGuiRenderer::getFrameGeometry(cUint32_t frameIndex)
        {
            while (this->frameGeometries.size() <= frameIndex)
            {
                this->frameGeometries.push_back(std::make_unique<FrameGeometry>(this->ctx));
            }
            return *this->frameGeometries[frameIndex];
        }

        bool ImGuiRenderer::update(cUint32_t frameIndex)
        {
            ImDrawData* imDrawData = ImGui::GetDrawData();
            bool updateCmdBuffers = false;

            if (!imDrawData) {
                return false;
            }

            if ((imDrawData->TotalVtxCount == 0) || (imDrawData->TotalIdxCount == 0)) {
                return false;
            }

            FrameGeometry& geometry = this->getFrameGeometry(frameIndex);

            const auto grow = [](cInt32_t required) -> cUint32_t {
                return static_cast<cUint32_t>(required + required / 2);
            };

            if ((geometry.vertexBuffer.getBuffer() == VK_NULL_HANDLE) ||
                (imDrawData->TotalVtxCount > cInt(geometry.vertexCapacity)))
            {
                geometry.vertexCapacity = grow(imDrawData->TotalVtxCount);
                geometry.vertexBuffer.createVertexBuffer(geometry.vertexCapacity * sizeof(ImDrawVert), nullptr);
                updateCmdBuffers = true;
            }

            if ((geometry.indexBuffer.getBuffer() == VK_NULL_HANDLE) ||
                (imDrawData->TotalIdxCount > cInt(geometry.indexCapacity)))
            {
                geometry.indexCapacity = grow(imDrawData->TotalIdxCount);
                geometry.indexBuffer.createIndexBuffer(geometry.indexCapacity * sizeof(ImDrawIdx), nullptr);
                updateCmdBuffers = true;
            }

            ImDrawVert* vtxDst = (ImDrawVert*)geometry.vertexBuffer.getMapped();
            ImDrawIdx* idxDst = (ImDrawIdx*)geometry.indexBuffer.getMapped();

            for (int n = 0; n < imDrawData->CmdListsCount; n++) {
                const ImDrawList* cmd_list = imDrawData->CmdLists[n];
                memcpy(vtxDst, cmd_list->VtxBuffer.Data, cmd_list->VtxBuffer.Size * sizeof(ImDrawVert));
                memcpy(idxDst, cmd_list->IdxBuffer.Data, cmd_list->IdxBuffer.Size * sizeof(ImDrawIdx));
                vtxDst += cmd_list->VtxBuffer.Size;
                idxDst += cmd_list->IdxBuffer.Size;
            }

            geometry.vertexBuffer.flush();
            geometry.indexBuffer.flush();

            return updateCmdBuffers;
        }
        
        PipelineHandle& ImGuiRenderer::getPipelineHandle()
        {
            return this->pipelineHandle;
        }

        // =================================================================
        // 패널
        // =================================================================

        void drawLightControls(LightSettings& light)
        {
            ImGui::SliderFloat("빛 세기", &light.intensity, 0.0f, 100.0f);

            // TODO: IS there a way to determine directionalLightColor from time of day? bright morning sun
            // to noon white light to golden sunset color.

            ImGui::SliderFloat("빛 고도", &light.elevation, -90.0f, 90.0f, "%.1f°");
            ImGui::SliderFloat("빛 방위", &light.azimuth, -180.0f, 180.0f, "%.1f°");

            // Display current light direction for debugging
            const cVec3 lightDir = light.getDirection();
            ImGui::Text("빛 방향 : (%.2f, %.2f, %.2f)", lightDir.x, lightDir.y, lightDir.z);
        }

        void drawRenderOptionControls(OptionsUBO& options)
        {
            ImGui::Separator();
            ImGui::Text("렌더링 옵션");

            bool textureOn = options.textureOn != 0;
            bool shadowOn = options.shadowOn != 0;
            bool discardOn = options.discardOn != 0;

            if (ImGui::Checkbox("텍스처", &textureOn))
            {
                options.textureOn = textureOn ? 1 : 0;
            }
            if (ImGui::Checkbox("그림자", &shadowOn))
            {
                options.shadowOn = shadowOn ? 1 : 0;
            }
            if (ImGui::Checkbox("알파 버림", &discardOn))
            {
                options.discardOn = discardOn ? 1 : 0;
            }
        }

        void drawCullingControls(cBool& cullingEnabled, const CullingStats& stats)
        {
            ImGui::Separator();
            ImGui::Text("절두체 컬링");

            ImGui::Checkbox("절두체 컬링 사용", &cullingEnabled);

            ImGui::Text("전체 메시 : %u", stats.totalMeshes);
            ImGui::Text("그려짐   : %u", stats.renderedMeshes);
            ImGui::Text("잘림     : %u", stats.culledMeshes);

            if (stats.totalMeshes > 0)
            {
                float cullPercent = (float)stats.culledMeshes / stats.totalMeshes * 100.0f;
                ImGui::Text("잘린 비율 : %.1f%%", cullPercent);
            }
        }

        void drawModelListControls(std::vector<Model>& models)
        {
            ImGui::Separator();

            for (uint32_t i = 0; i < models.size(); i++)
            {
                auto& m = models[i];
                char labelBuffer[128];

                // 모델 이름
                cString modelName = m.getName().empty() ? "이름 없음" : m.getName();
                snprintf(labelBuffer, sizeof(labelBuffer), "모델 %u - %s", i, modelName.c_str());

                if (ImGui::TreeNode(labelBuffer))
                {
                    // Visible 체크박스
                    snprintf(labelBuffer, sizeof(labelBuffer), "보이기##%u", i);
                    ImGui::Checkbox(labelBuffer, &m.isVisible());

                    float* coeffs = m.getModelResource().coeffs;

                    snprintf(labelBuffer, sizeof(labelBuffer), "발광##%u", i);
                    ImGui::SliderFloat(labelBuffer, &coeffs[2], 0.0f, 10.0f);

                    snprintf(labelBuffer, sizeof(labelBuffer), "금속성##%u", i);
                    ImGui::SliderFloat(labelBuffer, &coeffs[4], 0.0f, 1.0f);

                    snprintf(labelBuffer, sizeof(labelBuffer), "거칠기##%u", i);
                    ImGui::SliderFloat(labelBuffer, &coeffs[5], 0.0f, 1.0f);

                    ImGui::TreePop();
                }
            }
        }

        void drawCameraWindow(object::Camera2& camera)
        {
            ImGui::SetNextWindowPos(ImVec2(1970, 10), ImGuiCond_FirstUseEver);
            ImGui::SetNextWindowSize(ImVec2(400, 430), ImGuiCond_FirstUseEver);

            if (!ImGui::Begin("카메라 설정"))
            {
                ImGui::End();
                return;
            }

            cVec3 cameraPosition = camera.getPos();
            cFloat yaw = camera.getYaw();
            cFloat pitch = camera.getPitch();

            // Camera Information Display
            if (ImGui::CollapsingHeader("카메라 정보", ImGuiTreeNodeFlags_DefaultOpen))
            {
                ImGui::Text("위치 : (%.2f, %.2f, %.2f)", cameraPosition.x, cameraPosition.y, cameraPosition.z);
                ImGui::Text("Yaw / Pitch : (%.2f, %.2f)", yaw, pitch);
            }

            // Camera Position Controls
            if (ImGui::CollapsingHeader("위치 조절", ImGuiTreeNodeFlags_DefaultOpen))
            {
                glm::vec3 tempPosition = camera.getPos();
                if (ImGui::SliderFloat3("위치", &tempPosition.x, -50.0f, 50.0f, "%.2f"))
                {
                    camera.setPos(tempPosition);
                }

                // Quick position buttons
                if (ImGui::Button("위치 초기화"))
                {
                    camera.setPos(glm::vec3(0.0f, 0.0f, -2.5f));
                }
                ImGui::SameLine();
                if (ImGui::Button("원점 보기"))
                {
                    camera.setPos(glm::vec3(0.0f, 0.0f, 5.0f));
                }
            }

            // Camera Rotation Controls
            if (ImGui::CollapsingHeader("회전 조절", ImGuiTreeNodeFlags_DefaultOpen))
            {
                // Quick rotation buttons
                if (ImGui::Button("회전 초기화"))
                {
                    camera.setPitch(cFloat(0.0f));
                    camera.setYaw(cFloat(0.0f));
                }
                ImGui::SameLine();
            }

            // Controls Information
            if (ImGui::CollapsingHeader("조작법"))
            {
                ImGui::Text("키보드");
                ImGui::BulletText("WASD : 앞 / 뒤 / 좌 / 우 이동");
                ImGui::BulletText("Q / E : 위 / 아래 이동");
                ImGui::BulletText("F2 : 카메라 모드 전환");
                ImGui::BulletText("F3 : 카메라 정보를 콘솔에 출력");

                ImGui::Separator();
                ImGui::Text("마우스");
                ImGui::BulletText("왼쪽 드래그 : 시점 회전");
                ImGui::BulletText("오른쪽 드래그 : 확대 / 축소");
                ImGui::BulletText("가운데 드래그 : 평행 이동");
                ImGui::BulletText("휠 : 확대 / 축소");
            }

            ImGui::End();
        }

        void drawHDRWindow(SkyOptionsUBO& sky)
        {
            ImGui::SetNextWindowPos(ImVec2(480, 10), ImGuiCond_FirstUseEver);
            ImGui::SetNextWindowSize(ImVec2(470, 380), ImGuiCond_FirstUseEver);

            if (!ImGui::Begin("HDR 스카이박스 설정"))
            {
                ImGui::End();
                return;
            }

            // HDR Environment Controls
            if (ImGui::CollapsingHeader("HDR 환경", ImGuiTreeNodeFlags_DefaultOpen))
            {
                ImGui::SliderFloat("환경광 세기", &sky.environmentIntensity, 0.0f, 10.0f, "%.2f");
            }

            // Environment Map Controls
            if (ImGui::CollapsingHeader("환경 맵", ImGuiTreeNodeFlags_DefaultOpen))
            {
                ImGui::SliderFloat("거칠기 단계", &sky.roughnessLevel, 0.0f, 8.0f, "%.1f");

                bool useIrradiance = sky.useIrradianceMap != 0;
                if (ImGui::Checkbox("Irradiance 맵 사용", &useIrradiance))
                {
                    sky.useIrradianceMap = useIrradiance ? 1 : 0;
                }
                ImGui::SameLine();
                if (ImGui::Button("?"))
                {
                    // Optional: Add click action here if needed
                }
                if (ImGui::IsItemHovered())
                {
                    ImGui::SetTooltip("미리 필터링한 환경 맵(선명한 반사)과 "
                                      "irradiance 맵(부드러운 조명)을 번갈아 쓴다");
                }
            }

            // Debug Visualization
            if (ImGui::CollapsingHeader("디버그 표시"))
            {
                bool showMipLevels = sky.showMipLevels != 0;
                if (ImGui::Checkbox("밉 단계 보기", &showMipLevels))
                {
                    sky.showMipLevels = showMipLevels ? 1 : 0;
                }

                bool showCubeFaces = sky.showCubeFaces != 0;
                if (ImGui::Checkbox("큐브 면 보기", &showCubeFaces))
                {
                    sky.showCubeFaces = showCubeFaces ? 1 : 0;
                }
            }

            // Simplified Presets
            if (ImGui::CollapsingHeader("프리셋"))
            {
                if (ImGui::Button("기본값"))
                {
                    sky.environmentIntensity = 1.0f;
                    sky.roughnessLevel = 0.5f;
                    sky.useIrradianceMap = 0;
                    sky.showMipLevels = 0;
                    sky.showCubeFaces = 0;
                }
                ImGui::SameLine();
                if (ImGui::Button("노출 높게"))
                {
                    sky.environmentIntensity = 1.5f;
                }
                ImGui::SameLine();
                if (ImGui::Button("노출 낮게"))
                {
                    sky.environmentIntensity = 0.8f;
                }

                if (ImGui::Button("선명한 반사"))
                {
                    sky.roughnessLevel = 0.0f;
                    sky.useIrradianceMap = 0;
                }
                ImGui::SameLine();
                if (ImGui::Button("부드러운 조명"))
                {
                    sky.useIrradianceMap = 1;
                }
            }

            ImGui::End();
        }

        void drawPostProcessingWindow(PostProcessingOptionsUBO& post)
        {
            ImGui::SetNextWindowPos(ImVec2(960, 10), ImGuiCond_FirstUseEver);
            ImGui::SetNextWindowSize(ImVec2(520, 620), ImGuiCond_FirstUseEver);

            if (!ImGui::Begin("후처리 설정"))
            {
                ImGui::End();
                return;
            }

            // Tone Mapping Controls
            if (ImGui::CollapsingHeader("톤 매핑", ImGuiTreeNodeFlags_DefaultOpen))
            {
                const char* toneMappingNames[] = {"끄기", "Reinhard", "ACES",
                                                  "Uncharted 2", "GT (Gran Turismo)", "Lottes",
                                                  "Exponential", "Reinhard Extended", "Luminance",
                                                  "Hable"};
                ImGui::Combo("톤 매핑 방식", &post.toneMappingType,
                             toneMappingNames, IM_ARRAYSIZE(toneMappingNames));

                ImGui::SliderFloat("노출", &post.exposure, 0.1f, 5.0f, "%.2f");
                ImGui::SliderFloat("감마", &post.gamma, 1.0f / 2.2f, 2.2f, "%.2f");

                if (post.toneMappingType == 7)
                { // Reinhard Extended
                    ImGui::SliderFloat("최대 흰색", &post.maxWhite, 1.0f, 20.0f, "%.1f");
                }
            }

            // Color Grading Controls
            if (ImGui::CollapsingHeader("색 보정", ImGuiTreeNodeFlags_DefaultOpen))
            {
                ImGui::SliderFloat("대비", &post.contrast, 0.0f, 3.0f, "%.2f");
                ImGui::SliderFloat("밝기", &post.brightness, -1.0f, 1.0f, "%.2f");
                ImGui::SliderFloat("채도", &post.saturation, 0.0f, 2.0f, "%.2f");
                ImGui::SliderFloat("생동감", &post.vibrance, -1.0f, 1.0f, "%.2f");
            }

            // Effects Controls
            if (ImGui::CollapsingHeader("효과"))
            {
                ImGui::SliderFloat("비네트 세기", &post.vignetteStrength, 0.0f, 1.0f, "%.2f");
                if (post.vignetteStrength > 0.0f)
                {
                    ImGui::SliderFloat("비네트 반경", &post.vignetteRadius, 0.1f, 1.5f, "%.2f");
                }

                ImGui::SliderFloat("필름 그레인", &post.filmGrainStrength, 0.0f, 0.2f, "%.3f");
                ImGui::SliderFloat("색수차", &post.chromaticAberration, 0.0f, 5.0f, "%.1f");
            }

            // Debug Controls
            if (ImGui::CollapsingHeader("디버그 표시"))
            {
                const char* debugModeNames[] = {"끄기", "톤 매핑 비교", "색 채널", "분할 비교"};
                ImGui::Combo("디버그 모드", &post.debugMode, debugModeNames, IM_ARRAYSIZE(debugModeNames));

                if (post.debugMode == 2)
                { // Color Channels
                    const char* channelNames[] = {"전체", "R 만", "G 만", "B 만", "알파", "휘도"};
                    ImGui::Combo("채널 보기", &post.showOnlyChannel, channelNames, IM_ARRAYSIZE(channelNames));
                }

                if (post.debugMode == 3)
                { // Split Comparison
                    ImGui::SliderFloat("분할 위치", &post.debugSplit, 0.0f, 1.0f, "%.2f");
                }
            }

            // Presets
            if (ImGui::CollapsingHeader("프리셋"))
            {
                if (ImGui::Button("기본값"))
                {
                    post.toneMappingType = 2; // ACES
                    post.exposure = 1.0f;
                    post.gamma = 2.2f;
                    post.contrast = 1.0f;
                    post.brightness = 0.0f;
                    post.saturation = 1.0f;
                    post.vibrance = 0.0f;
                    post.vignetteStrength = 0.0f;
                    post.filmGrainStrength = 0.0f;
                    post.chromaticAberration = 0.0f;
                    post.debugMode = 0;
                }
                ImGui::SameLine();
                if (ImGui::Button("시네마틱"))
                {
                    post.toneMappingType = 3; // Uncharted 2
                    post.exposure = 1.2f;
                    post.contrast = 1.1f;
                    post.saturation = 0.9f;
                    post.vignetteStrength = 0.3f;
                    post.vignetteRadius = 0.8f;
                    post.filmGrainStrength = 0.02f;
                }

                if (ImGui::Button("대비 높게"))
                {
                    post.contrast = 1.5f;
                    post.brightness = 0.1f;
                    post.saturation = 1.3f;
                    post.vignetteStrength = 0.2f;
                }
                ImGui::SameLine();
                if (ImGui::Button("대비 낮게"))
                {
                    post.contrast = 0.7f;
                    post.brightness = 0.05f;
                    post.saturation = 0.8f;
                }

                if (ImGui::Button("톤 매핑 비교"))
                {
                    post.debugMode = 1;
                    post.exposure = 2.0f;
                }
            }

            ImGui::End();
        }

        void drawSSAOWindow(SSAOParamsUBO& ssao)
        {
            ImGui::SetNextWindowPos(ImVec2(1490, 10), ImGuiCond_FirstUseEver);
            ImGui::SetNextWindowSize(ImVec2(470, 420), ImGuiCond_FirstUseEver);

            if (!ImGui::Begin("SSAO 설정"))
            {
                ImGui::End();
                return;
            }

            // ssaoSampleCount == 0 이면 ssao.comp / lightdeferred.comp 양쪽에서 SSAO를 건너뛴다.
            // 토글로 껐다 켤 때 이전 샘플 수를 잃지 않도록 보관한다.
            static cInt savedSampleCount = 16;

            cBool enabled = ssao.ssaoSampleCount > 0;
            if (ImGui::Checkbox("SSAO 사용", &enabled))
            {
                if (enabled)
                {
                    ssao.ssaoSampleCount = (savedSampleCount > 0) ? savedSampleCount : 16;
                }
                else
                {
                    savedSampleCount = ssao.ssaoSampleCount;
                    ssao.ssaoSampleCount = 0;
                }
            }
            if (ImGui::IsItemHovered())
            {
                // SSAO에서 오는 아티팩트인지 디퍼드 조명에서 오는지 가르는 실험용 토글
                ImGui::SetTooltip("끄면 SSAO 결과가 간접광에 반영되지 않는다.");
            }

            ImGui::Separator();

            ImGui::BeginDisabled(!enabled);

            if (ImGui::CollapsingHeader("파라미터", ImGuiTreeNodeFlags_DefaultOpen))
            {
                ImGui::SliderInt("샘플 수", &ssao.ssaoSampleCount, 1, 64);
                if (ImGui::IsItemHovered())
                {
                    ImGui::SetTooltip("픽셀당 샘플 수. 많을수록 노이즈가 줄지만 비용이 비례해 늘어난다.");
                }

                ImGui::SliderFloat("반경", &ssao.ssaoRadius, 0.01f, 5.0f, "%.3f",
                                   ImGuiSliderFlags_Logarithmic);
                if (ImGui::IsItemHovered())
                {
                    // 씬 스케일에 맞아야 한다. 너무 크면 접촉 그림자 대신 넓은 번짐이 생긴다.
                    ImGui::SetTooltip("월드 공간 탐색 반경. 씬 스케일에 맞아야 한다.");
                }

                ImGui::SliderFloat("바이어스", &ssao.ssaoBias, 0.0f, 0.2f, "%.4f");
                if (ImGui::IsItemHovered())
                {
                    // 너무 작으면 표면에 줄무늬, 너무 크면 접촉 그림자가 사라진다.
                    ImGui::SetTooltip("자기 가림으로 생기는 줄무늬를 막는 깊이 오프셋.");
                }

                ImGui::SliderFloat("강도", &ssao.ssaoPower, 0.1f, 8.0f, "%.2f");
                if (ImGui::IsItemHovered())
                {
                    ImGui::SetTooltip("AO 에 적용하는 지수. 클수록 대비가 세진다.");
                }
            }

            ImGui::EndDisabled();

            ImGui::Separator();
            ImGui::TextDisabled("반경=%.3f  바이어스=%.4f  샘플=%d  강도=%.2f",
                                ssao.ssaoRadius, ssao.ssaoBias,
                                ssao.ssaoSampleCount, ssao.ssaoPower);

            ImGui::End();
        }
    }
}

