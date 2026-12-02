#ifndef PHYSICAL_SIMULATION_H_
#define PHYSICAL_SIMULATION_H_

#include "Application.h"
#include "PhysicsSimulator.h"

#include <memory>

namespace vkengine
{
    class PhysicalSimulation : public Application
    {
    public:
        PhysicalSimulation(cString root_path);
        PhysicalSimulation(const ApplicationConfig &config, cString root_path);
        ~PhysicalSimulation();

    protected:
        void onUpdate(cFloat deltaTime) override;
        void onGui() override;
        void recordFrame(VkCommandBuffer cmd, cUint32_t imageIndex) override;

    private:
        void initializePhysics();
        void initializeCamera();
        void createInstanceBuffers(cUint32_t maxInstanceCount, cUint32_t modelIndex);
        void updateInstanceData(cUint32_t currentInstanceCount);


        std::unique_ptr<PhysicsSimulator> physics;
        std::vector<InstanceData> sphereInstanceData; // Sphere 인스턴스 데이터

        cUint32_t maxInstanceCount = 15000;           // 최대객수
        cFloat speedCamera = 30.0f;                   // Camera 이동 속도
    };
}

#endif // PHYSICAL_SIMULATION_H_
