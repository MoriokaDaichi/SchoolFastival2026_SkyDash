#include "stdafx.h"
#include "TimeManager.h"
#include <string>
#include "GameOver.h"

namespace {
    const float TIME_RE = -1.0f;
    const float LIMIT_TIME = 90.0f;
    const float UPDATE_INTERVAL = 0.01f;
}

TimeManager::TimeManager()
{
    // 背景画像の初期化
    m_bgSprite.Init("Assets/sprite/TimerBackground.dds", 1920.0f, 1080.0f);
    m_bgSprite.SetPosition({ 100.0f, -200.0f, 0.0f });
    m_bgSprite.SetScale(Vector3(1.5f, 1.5f, 1.0f));

    // コロン画像の初期化（前面・背面）
    m_colonSprite.Init("Assets/sprite/colon.dds", 206.0f, 245.0f);
    m_backColonSprite.Init("Assets/sprite/colon.dds", 206.0f, 245.0f);

    // 0～9の数字画像を一括初期化（前面・背面）
    for (int digit = 0; digit < 6; ++digit)
    {
        for (int num = 0; num < 10; ++num)
        {
            char filePath[64];
            sprintf_s(filePath, "Assets/sprite/game%d.dds", num);
            m_numberSprites[digit][num].Init(filePath, 205.0f, 245.0f);
            m_backNumberSprites[digit][num].Init(filePath, 205.0f, 245.0f);
        }
    }

    m_gameTime = LIMIT_TIME;
    m_oldGameTime = TIME_RE;

    int totalCentiseconds = static_cast<int>(m_gameTime * 100.0f);
    int totalSeconds = totalCentiseconds / 100;
    int minutes = totalSeconds / 60;
    int seconds = totalSeconds % 60;
    int centiseconds = totalCentiseconds % 100;

    m_displayDigits[0] = (minutes / 10) % 10;
    m_displayDigits[1] = minutes % 10;
    m_displayDigits[2] = (seconds / 10) % 10;
    m_displayDigits[3] = seconds % 10;
    m_displayDigits[4] = centiseconds / 10;
    m_displayDigits[5] = centiseconds % 10;
}

TimeManager::~TimeManager()
{
}

void TimeManager::Update()
{
    if (!m_isActive) {
        return;
    }
    float deltaTime = g_gameTime->GetFrameDeltaTime();
    m_gameTime -= deltaTime;

    if (m_gameTime <= 0.0f)
    {
        m_gameTime = 0.0f;

        if (!m_isGameOverTriggered)
        {
            m_isGameOverTriggered = true;
            GameOver* gameOver = NewGO<GameOver>(0, "gameover");
            gameOver->m_game = m_game;
        }
        return;
    }

    // --- 6桁分解ロジック ---
    int totalCentiseconds = static_cast<int>(m_gameTime * 100.0f);
    int totalSeconds = totalCentiseconds / 100;
    int minutes = totalSeconds / 60;
    int seconds = totalSeconds % 60;
    int centiseconds = totalCentiseconds % 100;

    m_displayDigits[0] = (minutes / 10) % 10;
    m_displayDigits[1] = minutes % 10;
    m_displayDigits[2] = (seconds / 10) % 10;
    m_displayDigits[3] = seconds % 10;
    m_displayDigits[4] = centiseconds / 10;
    m_displayDigits[5] = centiseconds % 10;

    m_bgSprite.Update();
}

void TimeManager::Render(RenderContext& rc)
{
    // マップ紹介・カウントダウン中はUIを非表示にする
    if (!m_isVisible) return;

    // 1. 背景を描画
    //m_bgSprite.Draw(rc);

    // --- 座標・スケールの共通基本設定 ---
    float baseX = -100.0f;
    float baseY = 450.0f;

    const float BASE_NUM_WIDTH = 205.0f;
    const float BASE_COLON_WIDTH = 206.0f;

    Vector3 normalScale = { m_scale, m_scale, 1.0f };
    Vector3 smallScale = { m_scale * 0.6f, m_scale * 0.6f, 1.0f };

    // 各パーツのローカル相対座標（左端を0とした位置）を順次計算
    float currentX = 0.0f;
    Vector3 pos0 = { currentX, 0.0f, 0.0f };               currentX += BASE_NUM_WIDTH * m_scale;
    Vector3 pos1 = { currentX, 0.0f, 0.0f };               currentX += BASE_NUM_WIDTH * m_scale;
    Vector3 posColon = { currentX, 0.0f, 0.0f };           currentX += BASE_COLON_WIDTH * m_scale;
    Vector3 pos2 = { currentX, 0.0f, 0.0f };               currentX += BASE_NUM_WIDTH * m_scale;
    Vector3 pos3 = { currentX, 0.0f, 0.0f };               currentX += BASE_NUM_WIDTH * m_scale;
    Vector3 pos4 = { currentX, -(42.0f * m_scale), 0.0f }; currentX += BASE_NUM_WIDTH * m_scale * 0.6f;
    Vector3 pos5 = { currentX, -(42.0f * m_scale), 0.0f }; currentX += BASE_NUM_WIDTH * m_scale * 0.6f;

    float totalWidth = currentX;
    float halfWidth = totalWidth * 0.5f;
    Vector3 centerPos = { baseX + halfWidth, baseY, 0.0f };

    // 各パーツの情報をまとめて配列化
    struct TimerPart {
        nsK2Engine::SpriteRender* front;
        nsK2Engine::SpriteRender* back;
        Vector3 localPos;
        Vector3 scale;
    };

    TimerPart parts[] = {
        { &m_numberSprites[0][m_displayDigits[0]], &m_backNumberSprites[0][m_displayDigits[0]], pos0,     normalScale },
        { &m_numberSprites[1][m_displayDigits[1]], &m_backNumberSprites[1][m_displayDigits[1]], pos1,     normalScale },
        { &m_colonSprite,                          &m_backColonSprite,                          posColon, normalScale },
        { &m_numberSprites[2][m_displayDigits[2]], &m_backNumberSprites[2][m_displayDigits[2]], pos2,     normalScale },
        { &m_numberSprites[3][m_displayDigits[3]], &m_backNumberSprites[3][m_displayDigits[3]], pos3,     normalScale },
        { &m_numberSprites[4][m_displayDigits[4]], &m_backNumberSprites[4][m_displayDigits[4]], pos4,     smallScale  },
        { &m_numberSprites[5][m_displayDigits[5]], &m_backNumberSprites[5][m_displayDigits[5]], pos5,     smallScale  }
    };

    // ========================================================
    // 2. 背面タイマーの描画（全体を一括で斜めに傾ける ＆ 水色）
    // ========================================================
    {
        Vector4 lightBlueColor = { 0.4f, 0.8f, 1.0f, 1.0f };
        float backRotationDeg = 7.0f;

        Quaternion rot;
        rot.SetRotationDeg(Vector3::AxisZ, backRotationDeg);

        float rad = backRotationDeg * 3.14159265f / 180.0f;
        float cosR = cosf(rad);
        float sinR = sinf(rad);

        for (const auto& part : parts)
        {
            // 中心からの相対距離を算出して2D回転
            float relX = part.localPos.x - halfWidth;
            float relY = part.localPos.y;
            Vector3 rotatedPos = {
                centerPos.x + (relX * cosR - relY * sinR),
                centerPos.y + (relX * sinR + relY * cosR),
                0.0f
            };

            part.back->SetScale(part.scale * 1.1f);
            part.back->SetPosition(rotatedPos);
            part.back->SetRotation(rot);
            part.back->SetMulColor(lightBlueColor);
            part.back->Update();
            part.back->Draw(rc);
        }
    }

    // ========================================================
    // 3. 前面タイマーの描画（通常・水平 ＆ 白色）
    // ========================================================
    {
        Vector4 whiteColor = { 1.0f, 1.0f, 1.0f, 1.0f };

        for (const auto& part : parts)
        {
            Vector3 normalPos = { baseX + part.localPos.x, baseY + part.localPos.y, 0.0f };

            part.front->SetScale(part.scale);
            part.front->SetPosition(normalPos);
            part.front->SetRotation(Quaternion::Identity);
            part.front->SetMulColor(whiteColor);
            part.front->Update();
            part.front->Draw(rc);
        }
    }
}