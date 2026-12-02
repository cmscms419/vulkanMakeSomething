#include "PhysicalSimulation.h"
#include "log.h"


namespace vkengine
{
    PhysicalSimulation::PhysicalSimulation(cString root_path) : Application(root_path)
    {
        initializeCamera();
        initializePhysics();
    }
    PhysicalSimulation::PhysicalSimulation(const ApplicationConfig &config, cString root_path) : Application(config, root_path)
    {
        initializeCamera();
        initializePhysics();
    }
    PhysicalSimulation::~PhysicalSimulation()
    {
    }

    void PhysicalSimulation::initializePhysics()
    {
        // Box의 worldBounds — Application::cullModels()가 매 프레임 갱신하지만, onUpdate()가 그보다 먼저 실행되므로
        // 첫 프레임 물리 계산을 위해 여기서 한 번 미리 계산해둠 (docs/physics-plan.md와 동일한 주의사항)
        // models[0].getMeshes()[0].updateWorldBounds(models[0].getModelResource().modelMatrix);

        // Box의 AABB worldBounds — Box 모델의 minBounds/maxBounds를 world 좌표계로 변환한 값
        // obj를 가져오지 않고 임의의 값으로 넣음
        cVec3 boxMin = cVec3(-100.0f, -100.0f, -100.0f);
        cVec3 boxMax = cVec3(100.0f, 100.0f, 100.0f);
        AABB boxBounds = AABB(boxMin, boxMax);

        // Sphere 모델 찾기

        cUint32_t index = 0;

        for (auto &model : models)
        {
            // model.isVisible() = false; // Sphere 모델은 물리 계산용으로만 사용, 렌더링은 인스턴스로 처리

            if (model.getName() == "Sphere")
            {
                // Sphere의 반지름 — 로컬 바운드(minBounds/maxBounds)에 스케일을 곱해서 산출
                const cVec3 &sMin = model.getMeshes()[0].minBounds;
                const cVec3 &sMax = model.getMeshes()[0].maxBounds;
                cFloat sphereRadius = glm::length(sMax - sMin) * 0.5f;

                PhysicsSimulator::Config cfg;

                // cfg.objectCount = static_cast<cUint32_t>(models.size() - 1); // Box 제외
                cfg.objectCount = maxInstanceCount; // Sphere 개수
                cfg.objectRadius = sphereRadius;
                cfg.worldBounds = boxBounds;
                cfg.restitution = 1.0f; // 완전 탄성 충돌
                cfg.minSpeed = 0.0f;
                cfg.maxSpeed = 20.0f;
                cfg.respawnInvisibleFrames = 1;
                cfg.collisionCooldownFrames = 3;

                physics = std::make_unique<PhysicsSimulator>(cfg);

                this->createInstanceBuffers(cfg.objectCount, index); // Sphere 모델 인덱스 전달

                this->sphereInstanceData.reserve(cfg.objectCount);
                this->sphereInstanceData.resize(cfg.objectCount);
                break;
            }
            index++;
        }
    }

    void PhysicalSimulation::initializeCamera()
    {
        this->camera->setSpeed(this->speedCamera); // Camera 이동 속도 설정

        // 물리 프레임 간격을 60 FPS 기준으로 묶는다 (기본값은 33 ms).
        this->maxDeltaTime = 0.016f;
    }

    void PhysicalSimulation::onUpdate(cFloat deltaTime)
    {
        // 추가해야 할것
        // 랜더링 하는 것과 안하는 것
        // max : 최대 개수
        // instanceCount : 현재 개수
        // sphereInstanceData : 현재 랜더링 되어야 하는 개수
        if (physics)
        {
            physics->update(deltaTime);
        }
    }

    void PhysicalSimulation::recordFrame(VkCommandBuffer cmd, cUint32_t imageIndex)
    {
        // 인스턴스 버퍼는 프레임별이고, 여기는 펜스 대기 뒤라 GPU 가 이 버퍼를 읽고 있지 않다.
        if (this->physics)
        {
            physics->updateInstanceData(sphereInstanceData);
            updateInstanceData(sphereInstanceData.size());
        }

        Application::recordFrame(cmd, imageIndex);
    }

    void PhysicalSimulation::onGui()
    {
        if (!physics)
        {
            return;
        }

        // physical simulation 전용 GUI
        static float scale = 1.4f;

        ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0);
        ImGui::SetNextWindowPos(ImVec2(10 * scale, 10 * scale), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSize(ImVec2(0, 0), ImGuiCond_FirstUseEver);
        ImGui::Begin("Physical Simulation Control", nullptr, ImGuiWindowFlags_AlwaysAutoResize);

        PhysicsSimulator::Config cfg = physics->getConfig();

        // cFloat speed = physics->getSimulationSpeed();
        // if (ImGui::SliderFloat("Simulation Speed", &speed, 0.0f, 10.0f))
        // {
        //     physics->setSimulationSpeed(speed);
        // }

        cFloat radius = physics->getRadius(); // 모든 Sphere가 동일한 반지름을 가지므로 첫 번째 Sphere의 반지름을 사용

        if (ImGui::SliderFloat("Sphere Radius", &radius, 0.1f, 5.0f))
        {
            cfg.objectRadius = radius;
        }

        cInt objectCount = static_cast<cInt>(physics->getObjectCount());

        if (ImGui::SliderInt("instance Count", &objectCount, 1, static_cast<int>(maxInstanceCount)))
        {
            cfg.objectCount = static_cast<cUint32_t>(objectCount);
        }

        cFloat maxSpeed = cfg.maxSpeed;

        if (ImGui::SliderFloat("instance max Speed", &maxSpeed, cfg.minSpeed, 20.0f))
        {
            cfg.maxSpeed = maxSpeed;
        }

        gui::drawLightControls(this->light);

        ImGui::Text("Rendering Instance Count %d", static_cast<cInt>(this->sphereInstanceData.size()));

        ImGui::End();
        ImGui::PopStyleVar();

        this->physics->updateConfig(cfg);
    }

    void PhysicalSimulation::createInstanceBuffers(cUint32_t maxInstanceCount, cUint32_t modelIndex)
    {
        if (this->models.empty() || modelIndex >= this->models.size())
        {
            vkengine::Log::exitToLogger("Models are not set or invalid model index. Cannot create instance buffers.");
        }

        this->renderer.createInstanceBuffers(maxInstanceCount, modelIndex);

        DrawModelResource resource = this->models[modelIndex].getModelResource();

        this->renderer.getDrawInstanceResource().materialIndex = this->models[modelIndex].getMeshes()[0].materialIndex;
        this->renderer.getDrawInstanceResource().modelMatrix = glm::scale(cMat4(1.0f), cVec3(this->physics->getRadius()));
        std::fill(std::begin(this->renderer.getDrawInstanceResource().coeffs), std::end(this->renderer.getDrawInstanceResource().coeffs), 0.0f);
        
        this->renderer.getDrawInstanceResource().coeffs[0] = resource.coeffs[0];
        this->renderer.getDrawInstanceResource().coeffs[1] = resource.coeffs[1];
        this->renderer.getDrawInstanceResource().coeffs[2] = resource.coeffs[2];
        this->renderer.getDrawInstanceResource().coeffs[3] = resource.coeffs[3];
        this->renderer.getDrawInstanceResource().coeffs[4] = resource.coeffs[4];
        this->renderer.getDrawInstanceResource().coeffs[5] = resource.coeffs[5];
    }

    void PhysicalSimulation::updateInstanceData(cUint32_t currentInstanceCount)
    {
        this->renderer.getSphereinstanceBuffer(currentFrame).updateData(sphereInstanceData.data(), sizeof(InstanceData) * currentInstanceCount, 0);
        this->renderer.updateInstance(currentInstanceCount);

        cMat4 modelMatrix = glm::scale(cMat4(1.0f), cVec3(this->physics->getRadius()));

        this->renderer.getDrawInstanceResource().modelMatrix = modelMatrix; // Transpose of the inverse for normal transformation
    }
}