#pragma once
#include "camera/CameraCollisionSolver.h"

namespace nsK2Engine {
    class SimpleCollisionCamera {
    public:
        SimpleCollisionCamera() {}
        ~SimpleCollisionCamera() {}

        void Init(Camera& camera, float sphereCollisionRadius);
        void Update(const Vector3& target, const Vector3& position);

    private:
        Camera* m_camera = nullptr;
        CameraCollisionSolver m_collisionSolver;
    };
}