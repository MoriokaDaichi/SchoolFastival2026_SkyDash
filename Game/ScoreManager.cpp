#include "stdafx.h"
#include "ScoreManager.h"
#include "ComboManager.h"
#include <string>

using namespace std;

ScoreManager::ScoreManager()
{
    // 0～9の数字画像を一括初期化
    for (int digit = 0; digit < MAX_DIGITS; ++digit)
    {
        for (int num = 0; num < 10; ++num)
        {
            char filePath[64];
            sprintf_s(filePath, "Assets/sprite/game%d.dds", num);
            // 画像サイズはTimeManagerと同じ 205x245 を想定
            m_numberSprites[digit][num].Init(filePath, 205.0f, 245.0f);
        }
    }

    // 加算スコア表示用の数字画像も別途初期化(本体スコアと使い回さない)
    for (int digit = 0; digit < MAX_ADDED_DIGITS; ++digit)
    {
        for (int num = 0; num < 10; ++num)
        {
            char filePath[64];
            sprintf_s(filePath, "Assets/sprite/game%d.dds", num);
            m_addedScoreSprites[digit][num].Init(filePath, 205.0f, 245.0f);
        }
    }

    //コンボ管理クラスの生成・初期化。
    m_comboManager = new ComboManager();
    m_comboManager->Init();
}

ScoreManager::~ScoreManager()
{
    delete m_comboManager;
    m_comboManager = nullptr;
}

void ScoreManager::Update()
{
    //表示スコアを実スコアへ少しずつ近づける(即座に反映せず、カウントアップする演出)
    if (m_displayScore < m_score)
    {
        int diff = m_score - m_displayScore;
        int step = diff / SCORE_COUNT_UP_DIVISOR;
        if (step < 1) { step = 1; }
        m_displayScore += step;
        if (m_displayScore > m_score) { m_displayScore = m_score; }
    }
    else if (m_displayScore > m_score)
    {
        //減算時は演出せずそのまま追従させる
        m_displayScore = m_score;
    }

    int tempScore = m_displayScore;
    for (int i = MAX_DIGITS - 1; i >= 0; --i)
    {
        m_displayDigits[i] = tempScore % 10;
        tempScore /= 10;
    }

    //加算スコアポップアップの表示時間を減らす
    if (m_addedScoreDisplayFrames > 0)
    {
        --m_addedScoreDisplayFrames;
    }

    m_comboManager->Update();
}

void ScoreManager::AddScore(int amount)
{
    m_score += amount;
    if (m_score < 0) { m_score = 0; }

    //プラスの加算のみポップアップ表示する(減算はここでは表示しない)
    if (amount > 0)
    {
        ShowAddedScore(amount);
    }
}

void ScoreManager::ShowAddedScore(int amount)
{
    m_addedScore = amount;
    m_addedScoreDisplayFrames = ADDED_SCORE_DISPLAY_FRAMES;

    int temp = amount;
    for (int i = MAX_ADDED_DIGITS - 1; i >= 0; --i)
    {
        m_addedScoreDigits[i] = temp % 10;
        temp /= 10;
    }
}

void ScoreManager::AddComboCoin(int baseScore)
{
    //コンボを1段階進め、その時点の倍率でスコアを加算する。
    m_comboManager->OnCoinCollected();
    int multiplier = m_comboManager->GetMultiplier();
    AddScore(baseScore * multiplier);
}

void ScoreManager::Render(RenderContext& rc)
{
    // マップ紹介・カウントダウン中はUIを非表示にする
    if (!m_isVisible) return;

    float baseX = 600.0f;
    float baseY = 475.0f;

    const float BASE_NUM_WIDTH = 205.0f;
    const float BASE_NUM_HEIGHT = 245.0f;
    Vector3 normalScale = { m_scale, m_scale, 1.0f };
    Vector4 lightBlueColor = { 0.4f, 0.8f, 1.0f, 1.0f };

    // 各桁の表示処理
    float currentX = 0.0f;
    for (int i = 0; i < MAX_DIGITS; ++i)
    {
        // 現在の桁の数字を取得
        int currentNum = m_displayDigits[i];
        nsK2Engine::SpriteRender* sprite = &m_numberSprites[i][currentNum];

        // 座標の計算（左から順に並べる）
        Vector3 normalPos = { baseX + currentX, baseY, 0.0f };
        currentX += BASE_NUM_WIDTH * m_scale;

        // スプライトのトランスフォーム設定と描画
        sprite->SetScale(normalScale);
        sprite->SetPosition(normalPos);
        sprite->SetRotation(Quaternion::Identity);
        sprite->SetMulColor(lightBlueColor);
        sprite->Update();
        sprite->Draw(rc);
    }

    // 加算されたスコアをスコア表示のすぐ下に一定時間だけポップアップ表示する
    if (m_addedScoreDisplayFrames > 0)
    {
        // 本体スコアと同じ大きさで表示する
        Vector3 addedScale = normalScale;
        // メインスコアと同じ色にする(フェード用にアルファのみ変更)
        Vector4 addedColor = lightBlueColor;

        // 経過時間に応じて上へ移動させながら徐々にフェードアウトさせる
        int elapsedFrames = ADDED_SCORE_DISPLAY_FRAMES - m_addedScoreDisplayFrames;
        float progress = (float)elapsedFrames / (float)ADDED_SCORE_DISPLAY_FRAMES; // 0.0(開始)～1.0(終了)
        float riseOffset = m_addedScoreRiseDistance * progress;
        addedColor.w = 1.0f - progress;

        // メインスコアの下に少し余白を空けて配置(Y座標は上が正のため減算)し、上昇分を加算する
        float addedY = baseY - (BASE_NUM_HEIGHT * m_scale) - 10.0f + riseOffset;

        // 加算スコアの桁を本体スコアの下位桁と同じ列(X座標)に揃える
        // 例: MAX_DIGITS=5, MAX_ADDED_DIGITS=4 なら、加算スコアの0桁目は本体スコアの1桁目(千の位)に対応する
        const int digitColumnOffset = MAX_DIGITS - MAX_ADDED_DIGITS;

        bool skipLeadingZero = true;
        for (int i = 0; i < MAX_ADDED_DIGITS; ++i)
        {
            int num = m_addedScoreDigits[i];

            // 上位桁の不要な0は表示しない(全桁0の場合は最後の1桁だけ表示)
            if (skipLeadingZero && num == 0 && i != MAX_ADDED_DIGITS - 1)
            {
                continue;
            }
            skipLeadingZero = false;

            // 本体スコアとは別の専用スプライトを使用(使い回すと本体側の表示が消えるため)
            nsK2Engine::SpriteRender* sprite = &m_addedScoreSprites[i][num];

            // 本体スコア側の同じ桁位置(列)と同じX座標にする
            float addedX = (digitColumnOffset + i) * BASE_NUM_WIDTH * m_scale;
            Vector3 addedPos = { baseX + addedX, addedY, 0.0f };

            sprite->SetScale(addedScale);
            sprite->SetPosition(addedPos);
            sprite->SetRotation(Quaternion::Identity);
            sprite->SetMulColor(addedColor);
            sprite->Update();
            sprite->Draw(rc);
        }
    }

    m_comboManager->Render(rc);
}