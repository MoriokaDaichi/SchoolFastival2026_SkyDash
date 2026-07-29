#include "stdafx.h"
#include "Enemy.h"
#include "ScoreManager.h"
#include "graphics/effect/EffectEmitter.h"

namespace
{
    // キャラコン・回転
    const float ROTATION_SLERP_SPEED = 0.15f;    // 回転の滑らかさ

    // --- ここからエネミー用の移動定数 ---
    const float ENEMY_SPEED = 200.0f;            // 敵の移動速度
    const float ARRIVE_THRESHOLD = 30.0f;        // ウェイポイントに到着したとみなす距離
    const float GRAVITY = -40.0f;                 // 重力
    const float GROUND_Y_SPEED = -10.0f;         // 接地維持用の下方向速度
}

Enemy::Enemy()
{
    g_soundEngine->ResistWaveFileBank(5, "Assets/sound/enemy.wav");
    g_soundEngine->ResistWaveFileBank(6, "Assets/sound/trample.wav");
}

Enemy::~Enemy()
{
}

void Enemy::Update()
{
    // 移動処理
    Move();

    // 回転処理
    Rotation();

    // アニメーション再生
    m_modelRender.PlayAnimation(0);

    // モデルの座標・回転更新
    m_modelRender.SetPosition(m_position);
    m_modelRender.SetRotation(m_rotation);

    m_modelRender.Update();
}

void Enemy::Move()
{
    // ノックバック中の処理(ポーズ中でも、既に発生していたノックバックは自然に収まらせる)
    if (m_isKnockback) {
        m_knockbackTimer -= g_gameTime->GetFrameDeltaTime();
        if (m_knockbackTimer <= 0.0f) {
            m_isKnockback = false;
        }

        // 重力適用
        if (!m_characterController.IsOnGround()) {
            m_moveSpeed.y += GRAVITY;
        }

        // 最終移動ベクトルの合成と適用
        Vector3 horizontalVelocity = m_moveDirection * m_horizontalSpeed;
        m_moveSpeed.x = horizontalVelocity.x;
        m_moveSpeed.z = horizontalVelocity.z;
        m_position = m_characterController.Execute(m_moveSpeed, g_gameTime->GetFrameDeltaTime());
        return; // 通常巡回はスキップ
    }

    // ポーズ中などは巡回移動を止める
    if (m_isInputLocked) {
        m_horizontalSpeed = 0.0f;
        return;
    }

    // 巡回ルートが設定されていない場合は動かない
    if (m_patrolPoints.empty()) return;

    // 現在の目標地点を取得
    Vector3 targetPoint = m_patrolPoints[m_currentPointIndex];

    // 目標地点への方向ベクトルを計算 (Y軸は無視して水平移動にする)
    Vector3 diff = targetPoint - m_position;
    diff.y = 0.0f;

    // 目標地点との距離を確認
    float distance = diff.Length();

    if (distance < ARRIVE_THRESHOLD)
    {
        // 目標地点に近づいたら、次のポイントへインデックスを切り替える
        m_currentPointIndex++;

        // 最後のポイントを超えたら、最初のポイント（0）に戻る
        if (m_currentPointIndex >= m_patrolPoints.size())
        {
            m_currentPointIndex = 0;
        }
        return;
    }

    // 移動方向の正規化
    m_moveDirection = diff;
    m_moveDirection.Normalize();

    // 速度の設定
    m_horizontalSpeed = ENEMY_SPEED;

    // 接地・重力判定
    bool isOnGround = m_characterController.IsOnGround();
    if (isOnGround)
    {
        m_moveSpeed.y = GROUND_Y_SPEED;
    }
    else
    {
        m_moveSpeed.y += GRAVITY; // 空中にいる場合は重力をかける
    }

    // 水平移動速度を合成
    Vector3 horizontalVelocity = m_moveDirection * m_horizontalSpeed;
    m_moveSpeed.x = horizontalVelocity.x;
    m_moveSpeed.z = horizontalVelocity.z;

    // キャラクターコントローラーを実行し、新しい座標を取得
    m_position = m_characterController.Execute(m_moveSpeed, g_gameTime->GetFrameDeltaTime());

    // 接地によるY速度のリセット
    if (m_characterController.IsOnGround())
    {
        m_moveSpeed.y = 0.0f;
    }
}

void Enemy::OnStomped()
{
    // ワンショット再生。破棄はエンジンに任せるためポインタは保持しない
    SoundSource* trampleSe = NewGO<SoundSource>(0);
    trampleSe->Init(6);
    trampleSe->SetVolume(5.0f);
    trampleSe->Play(false);

    // 踏まれたらHPを減らす
    m_hp--;

    //エフェクトの生成
    EffectEmitter* effectEmitter = NewGO<EffectEmitter>(0);
    effectEmitter->Init(1);
    effectEmitter->SetScale({ 30.0f,30.0f,30.0f });
    effectEmitter->SetPosition(m_position);
    effectEmitter->Play();

    //スコア加算
    m_scoreManager->AddScore(1000);

    // HPが0になったら消滅
    if (m_hp <= 0)
    {
        // 自分が消える前に、外部(Game/Player)が持っている
        // このEnemyへの生ポインタをリストから除外してもらう
        if (m_onDestroyed)
        {
            m_onDestroyed(this);
        }
        DeleteGO(this);
    }
}

void Enemy::ApplyKnockback(const Vector3& direction, float force, float upPower)
{
    if (!m_canKnockback) return;
    m_isKnockback = true;
    m_knockbackTimer = 0.25f; // Playerの KNOCKBACK_DURATION（0.25f）と統一

    m_moveDirection = direction;
    m_horizontalSpeed = force;

    m_moveSpeed.y = upPower; // Playerと同じ高さに跳ね上げる

    // ワンショット再生。破棄はエンジンに任せるためポインタは保持しない
    SoundSource* knockbackSe = NewGO<SoundSource>(0);
    knockbackSe->Init(5);
    knockbackSe->SetVolume(5.0f);
    knockbackSe->Play(false);
}

void Enemy::Rotation()
{
    // 移動速度がある時に目標の向きへ回転させる
    if (m_horizontalSpeed > 0.01f)
    {
        // 進行方向から目標クォータニオンを作成
        m_targetRotation.SetRotationYFromDirectionXZ(m_moveDirection);

        // 球面線形補間（Slerp）でじわじわ滑らかに向きを変える
        m_rotation.Slerp(ROTATION_SLERP_SPEED, m_rotation, m_targetRotation);
    }
}

void Enemy::Render(RenderContext& rc)
{
    // 画面にエネミーを描画
    m_modelRender.Draw(rc);
}