#include "stdafx.h"
#include "HpManager.h"
#include "Player.h"

HpManager::HpManager()
{
    // ご提示いただいた画像のオリジナルサイズを設定
    const float ORIGINAL_UI_WIDTH = 400.0f;
    const float ORIGINAL_UI_HEIGHT = 400.0f;
    const float ORIGINAL_NUM_WIDTH = 700.0f;
    const float ORIGINAL_NUM_HEIGHT = 735.0f;

    // 1. HPUI.dds (ベース画像) の初期化
    m_hpUiSprite.Init("Assets/sprite/HPUI.dds", ORIGINAL_UI_WIDTH, ORIGINAL_UI_HEIGHT);

    // 2. HP0.dds ～ HP5.dds の初期化
    for (int i = 0; i <= 5; ++i)
    {
        char filePath[64];
        sprintf_s(filePath, "Assets/sprite/HP%d.dds", i);
        m_hpNumberSprites[i].Init(filePath, ORIGINAL_NUM_WIDTH, ORIGINAL_NUM_HEIGHT);
    }
}

HpManager::~HpManager()
{
}

void HpManager::Update()
{
    m_hpUiSprite.Update();
}

void HpManager::Render(RenderContext& rc)
{
    // マップ紹介・カウントダウン中はUIを非表示にする
    if (!m_isVisible) return;
    if (!m_player) return;

    // 現在のプレイヤーのHPを取得 (0～5の範囲にクランプ)
    int currentHp = m_player->GetHealth();
    if (currentHp < 0) currentHp = 0;
    if (currentHp > 5) currentHp = 5;

    Vector3 uiScale = { m_scale, m_scale, 1.0f };

    // HPUI全体（ベース画像＋数字）に適用する色
    Vector4 lightBlueColor = { 0.4f, 0.8f, 1.0f, 1.0f };
    Vector4 redColor = { 1.0f, 0.0f, 0.0f, 1.0f };

    // --- 正確なサイズ換算 (オリジナルサイズ × スケール) ---
    float scaledUiWidth = 1000.0f * m_scale * 0.5f;
    float scaledNumWidth = 700.0f * m_scale * 0.5f;

    // --- 座標計算 ---
    // HPUI.dds の配置位置 (中心座標になります)
    Vector3 uiPos = { m_baseX, m_baseY + 30.0f, 0.0f };

    // HPUIの右隣に数字をぴったり並べるためのオフセット（それぞれの【半幅】を足す）
    float offset = (scaledUiWidth * 0.5f) + (scaledNumWidth * 0.5f);
    float Yoffset = 72.0f * m_scale;

    // 数字の配置位置
    Vector3 numPos = { m_baseX + offset - 15.0f, m_baseY + Yoffset + 20.0f, 0.0f };

    // HPUI.dds (ベース画像) の描画
    m_hpUiSprite.SetScale(uiScale);
    m_hpUiSprite.SetPosition(uiPos);
    m_hpUiSprite.SetMulColor(redColor);
    m_hpUiSprite.Update();
    m_hpUiSprite.Draw(rc);

    // 現在のHPに対応する数字画像の描画
    m_hpNumberSprites[currentHp].SetScale(uiScale * 0.5f);
    m_hpNumberSprites[currentHp].SetPosition(numPos);
    m_hpNumberSprites[currentHp].SetMulColor(lightBlueColor);
    m_hpNumberSprites[currentHp].Update();
    m_hpNumberSprites[currentHp].Draw(rc);
}