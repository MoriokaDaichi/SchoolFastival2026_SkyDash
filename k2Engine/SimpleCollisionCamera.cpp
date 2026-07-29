#include "k2EnginePreCompile.h"
#include "SimpleCollisionCamera.h"

namespace nsK2Engine {
    void SimpleCollisionCamera::Init(Camera& camera, float sphereCollisionRadius) {
        m_camera = &camera;
        m_collisionSolver.Init(sphereCollisionRadius);
    }

    void SimpleCollisionCamera::Update(const Vector3& target, const Vector3& position) {
        if (m_camera == nullptr) return;

        // NaN判定用のラムダ
        auto is_nan_vec = [](const Vector3& v) {
            return std::isnan(v.x) || std::isnan(v.y) || std::isnan(v.z);
            };

        // 引数が NaN の場合は、安全のために前回の正常な位置を維持するか、
        // 最悪の事態を防ぐため原点(0,0,0)などの安全な値を代入する
        Vector3 safeTarget = is_nan_vec(target) ? Vector3(0.0f, 0.0f, 0.0f) : target;
        Vector3 safePosition = is_nan_vec(position) ? Vector3(0.0f, 100.0f, -350.0f) : position;

        // 指定された位置にカメラを置く
        m_camera->SetTarget(safeTarget);
        m_camera->SetPosition(safePosition);

        // 地形との当たり判定を行い、埋まっていたら押し戻す
        Vector3 resultPos;
        if (m_collisionSolver.Execute(resultPos, safePosition, safeTarget)) {
            // 結果が NaN でない場合のみ適用する
            if (!is_nan_vec(resultPos)) {
                m_camera->SetPosition(resultPos);
            }
        }

        // === 【超重要】エンジン内部のカメラ座標が NaN になっていないか最終チェック ===
        // もしすでに内部が NaN なら、有効な値で強制上書きして初期化し直す
        if (is_nan_vec(m_camera->GetPosition()) || is_nan_vec(m_camera->GetTarget())) {
            m_camera->SetPosition(Vector3(0.0f, 100.0f, -350.0f));
            m_camera->SetTarget(Vector3(0.0f, 0.0f, 0.0f));
        }

        // ビュー行列・プロジェクション行列の更新
        m_camera->Update();
    }
}