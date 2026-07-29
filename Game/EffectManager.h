#pragma once
#include "graphics/effect/EffectEmitter.h"

class EffectManager : public IGameObject
{
public:
    EffectManager() {}
    ~EffectManager() {}

    // 初期化（管理したいエフェクトのポインタと、消したい秒数を渡す）
    void Setup(nsK2EngineLow::EffectEmitter* emitter, float lifeTime)
    {
        m_emitter = emitter;
        m_lifeTime = lifeTime;
    }

    void Update() override
    {
        if (m_emitter == nullptr) {
            DeleteGO(this);
            return;
        }

        // カウントダウン
        m_lifeTime -= g_gameTime->GetFrameDeltaTime();

        // 時間が来たら強制停止して削除
        if (m_lifeTime <= 0.0f)
        {
            m_emitter->Stop();       // 外から確実に停止！
            DeleteGO(m_emitter);     // エフェクトEmitterを削除
            DeleteGO(this);         // 自分（マネージャー）も削除
        }
    }

private:
    nsK2EngineLow::EffectEmitter* m_emitter = nullptr;
    float m_lifeTime = 0.0f;
};