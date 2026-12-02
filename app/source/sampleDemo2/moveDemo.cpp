#include "moveDemo.h"


// ---------------------------------------------------------------------------
// 자유 카메라 튜닝 값
// ---------------------------------------------------------------------------
static constexpr cFloat CAMERA_BASE_SPEED = 50.0f; // 기본 이동 속도 (units/sec)
static constexpr cFloat CAMERA_BOOST_MUL = 6.0f;  // Shift 부스트 배율
static constexpr cFloat CAMERA_SLOW_MUL = 0.2f;   // Alt 감속 배율

// Camera2 내부 sensitivity(0.001f)에 곱해지는 추가 배율.
// mouseDelta 는 (이전 좌표 - 현재 좌표) 이므로 부호를 뒤집어야
// "마우스 오른쪽 -> 시야 오른쪽", "마우스 아래 -> 시야 아래" 가 된다.
static constexpr cFloat LOOK_SENSITIVITY = 2.0f;
static constexpr cFloat INVERT_X = -1.0f;
static constexpr cFloat INVERT_Y = -1.0f;

// 시작 위치 / 시작 각도 (sponza 기준 실내 눈높이)
#define CAMERA_START_POSITION cVec3(0.0f, 10.0f, 0.0f)
static constexpr cFloat CAMERA_START_YAW = 0.0f;
static constexpr cFloat CAMERA_START_PITCH = 0.0f;

// 이 sponza 는 센티미터 스케일 모델이다. 실제 바운딩 박스가
// 3721 x 1556 x 2288 (대각선 약 4637) 이라 엔진 기본값
// near 0.1 / far 1000 으로는 씬 뒤쪽이 far 평면에 잘려 나간다.
// far 만 늘리면 far/near 비가 커져 원거리 Z-fighting 이 생기므로 near 도 함께 올린다.
static constexpr cFloat CAMERA_NEAR_PLANE = 1.0f;
static constexpr cFloat CAMERA_FAR_PLANE = 6000.0f;

namespace vkengine
{
    DemoApplication::DemoApplication(cString root_path) : Application(root_path)
    {
        this->initCamera();
    }

    DemoApplication::DemoApplication(const ApplicationConfig &config, cString root_path)
        : Application(config, root_path)
    {
        this->initCamera();
    }

    void DemoApplication::initCamera()
    {
        camera->setCameraType(object::CameraType::FreeCamera);
        camera->setPos(CAMERA_START_POSITION);
        camera->setYaw(CAMERA_START_YAW);
        camera->setPitch(CAMERA_START_PITCH);

        // yaw/pitch 로부터 dir/right 를 다시 만들기 위해 0 회전을 한 번 적용한다.
        camera->rotateDeltaRotation(cVec3(0.0f));

        // aspect 는 Application::initializeVulkanResources() 에서 이미 설정되어 있다.
        camera->setPerspectiveProjection(camera->getFov(),
                                         camera->getAspect(),
                                         CAMERA_NEAR_PLANE,
                                         CAMERA_FAR_PLANE);
        camera->update();
    }

    DemoApplication::~DemoApplication()
    {
    }

    void DemoApplication::updateCameraInput(cFloat deltaTime)
    {
        this->updateCameraLook();
        this->updateCameraMove(deltaTime);
        camera->update();
    }

    void DemoApplication::updateCameraLook()
    {
        auto &mouse = window->getMouseState();

        // mouseDelta 는 오른쪽 버튼을 누르고 드래그할 때만 채워진다 (Window.cpp 참고).
        if (mouse.mouseDelta.x == 0.0f && mouse.mouseDelta.y == 0.0f)
            return;

        // Camera2 내부에서 force * sensitivity(0.001f) 로 라디안 변환된다.
        camera->rotateDeltaRotation(
            cVec3(mouse.mouseDelta.x * LOOK_SENSITIVITY * INVERT_X,
                  mouse.mouseDelta.y * LOOK_SENSITIVITY * INVERT_Y,
                  0.0f));
    }

    void DemoApplication::updateCameraMove(cFloat deltaTime)
    {
        const auto &keys = window->getKeyboardState();

        // 속도 모디파이어
        cFloat speed = CAMERA_BASE_SPEED;
        if (keys.m_keyPressed[GLFW_KEY_LEFT_SHIFT])
            speed *= CAMERA_BOOST_MUL;
        if (keys.m_keyPressed[GLFW_KEY_LEFT_ALT])
            speed *= CAMERA_SLOW_MUL;
        camera->setSpeed(speed);

        // Camera2 의 이동 헬퍼는 dir/right/up 을 그대로 사용한다.
        //  moveForward(+) : 시선 방향 전진,  moveForward(-) : 후진
        //  moveRight(+)   : 화면 오른쪽,     moveRight(-)   : 화면 왼쪽
        //  moveUp(+)      : 월드 +Y,         moveUp(-)      : 월드 -Y
        if (keys.m_keyPressed[GLFW_KEY_W])
            camera->moveForward(deltaTime);
        if (keys.m_keyPressed[GLFW_KEY_S])
            camera->moveForward(-deltaTime);
        if (keys.m_keyPressed[GLFW_KEY_D])
            camera->moveRight(deltaTime);
        if (keys.m_keyPressed[GLFW_KEY_A])
            camera->moveRight(-deltaTime);
        if (keys.m_keyPressed[GLFW_KEY_E])
            camera->moveUp(deltaTime);
        if (keys.m_keyPressed[GLFW_KEY_Q])
            camera->moveUp(-deltaTime);  
    }
}
