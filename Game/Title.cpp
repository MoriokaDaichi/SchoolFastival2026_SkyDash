#include "stdafx.h"
#include "Title.h"
#include "Game.h"
#include "ScoreManager.h"

Title::Title()
{
    // タイトル画像の初期化
    m_spriteTitle.Init("Assets/sprite/title.dds", 1920.0f, 1080.0f);
    m_spriteTitle.SetAlpha(static_cast<int>(m_alphaTitle));

    // ゲームスタート表示の初期化
    m_spriteGameStart.Init("Assets/sprite/AGameStart.dds", 596.0f, 142.0f);
    m_spriteGameStart.SetAlpha(static_cast<int>(m_alphaGameStart));
    m_spriteGameStart.SetScale(Vector3(1.0f, 1.0f, 1.0f));
    m_spriteGameStart.SetPosition(Vector3(0.0f, -200.0f, 0.0f));

    // ローディング画像の初期化（最初は完全に透明）
    m_spriteLoading.Init("Assets/sprite/load.dds", 1920.0f, 1080.0f);
    m_spriteLoading.SetAlpha(static_cast<int>(m_alphaLoad));
}

Title::~Title()
{
}

void Title::Update()
{
    m_spriteTitle.Update();
    m_spriteGameStart.Update();
    m_spriteLoading.Update();

    switch (m_state)
    {
    case EnTitleState::WaitInput:
    {
        // 「Aゲームスタート」表示をゆっくり明滅＆パルスさせる
        m_blinkTimer += m_blinkSpeed;
        float t = (sinf(m_blinkTimer) + 1.0f) * 0.5f; // 0.0〜1.0

        // アルファの明滅
        m_alphaGameStart = m_blinkAlphaMin + (m_blinkAlphaMax - m_blinkAlphaMin) * t;
        m_spriteGameStart.SetAlpha(static_cast<int>(m_alphaGameStart));

        // スケールの呼吸アニメーション
        float scale = m_blinkScaleMin + (m_blinkScaleMax - m_blinkScaleMin) * t;
        m_spriteGameStart.SetScale(Vector3(scale, scale, 1.0f));

        // Aボタンが押されたら演出ステートへ
        if (g_pad[0]->IsTrigger(enButtonA))
        {
            m_state = EnTitleState::PressEffect;
            m_pressEffectFrame = 0;
        }
        break;
    }

    case EnTitleState::PressEffect:
    {
        m_pressEffectFrame++;
        float progress = static_cast<float>(m_pressEffectFrame) / static_cast<float>(m_pressEffectDuration);
        if (progress > 1.0f) progress = 1.0f;

        // 前半で一気に拡大、後半で通常サイズへ戻す「パンチ」動作
        float scale;
        if (progress < 0.3f)
        {
            // 0→0.3の間で 1.0 → ピークまで拡大
            float p = progress / 0.3f;
            scale = 1.0f + (m_pressEffectScalePeak - 1.0f) * p;
        }
        else
        {
            // 0.3→1.0の間で ピーク → 1.0 に戻す
            float p = (progress - 0.3f) / 0.7f;
            scale = m_pressEffectScalePeak + (1.0f - m_pressEffectScalePeak) * p;
        }
        m_spriteGameStart.SetScale(Vector3(scale, scale, 1.0f));

        // 3フレームごとにアルファを反転させて高速フラッシュ
        if ((m_pressEffectFrame / 3) % 2 == 0)
        {
            m_alphaGameStart = 255.0f;
        }
        else
        {
            m_alphaGameStart = 60.0f;
        }
        m_spriteGameStart.SetAlpha(static_cast<int>(m_alphaGameStart));

        // 演出が終わったらフェードアウトへ
        if (m_pressEffectFrame >= m_pressEffectDuration)
        {
            m_alphaGameStart = 255.0f;
            m_spriteGameStart.SetAlpha(static_cast<int>(m_alphaGameStart));
            m_spriteGameStart.SetScale(Vector3(1.0f, 1.0f, 1.0f));
            m_state = EnTitleState::FadeOut;
        }
        break;
    }

    case EnTitleState::FadeOut:
        // title.dds をフェードアウト、load.dds をフェードイン
        m_alphaTitle -= m_fadeSpeed;
        m_alphaLoad += m_fadeSpeed;

        // 値のクランプ（範囲制限）
        if (m_alphaTitle <= 0.0f) m_alphaTitle = 0.0f;
        if (m_alphaLoad >= 255.0f) m_alphaLoad = 255.0f;

        // ゲームスタート表示もタイトルと一緒にフェードアウト
        m_alphaGameStart = m_alphaTitle;

        m_spriteTitle.SetAlpha(static_cast<int>(m_alphaTitle));
        m_spriteGameStart.SetAlpha(static_cast<int>(m_alphaGameStart));
        m_spriteLoading.SetAlpha(static_cast<int>(m_alphaLoad));

        // ローディング画面が完全に表示されたら次のステートへ
        if (m_alphaLoad >= 255.0f)
        {
            m_state = EnTitleState::Loading;
        }
        break;

    case EnTitleState::Loading:
        // load.dds が完全に表示されたので、ここで Game を生成！
        m_Game = NewGO<Game>(0, "game");

        // 自分（Title）を削除
        DeleteGO(this);
        break;
    }
}

void Title::Render(RenderContext& rc)
{
    // 状態に応じて描画順を制御、または両方描画
    if (m_alphaTitle > 0.0f)
    {
        m_spriteTitle.Draw(rc);
    }

    if (m_alphaGameStart > 0.0f)
    {
        m_spriteGameStart.Draw(rc);
    }

    if (m_alphaLoad > 0.0f)
    {
        m_spriteLoading.Draw(rc);
    }
}