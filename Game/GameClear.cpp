#include "stdafx.h"
#include "GameClear.h"
#include "TimeManager.h"
#include "ScoreManager.h"
#include "Game.h"
#include "Title.h"
#include <fstream>
#include <vector>
#include <algorithm>
#include <string>
#include <cctype>

GameClear::GameClear()
{
    m_spriteGameClear.Init("Assets/sprite/GameClear.dds", 1920.0f, 1080.0f);
    m_spriteBackground.Init("Assets/sprite/Background.dds", 1920.0f, 1080.0f);
    m_spriteRanking.Init("Assets/sprite/result.dds", 1600.0f, 606.0f);
    g_soundEngine->ResistWaveFileBank(7, "Assets/sound/result.wav");
    bgm = NewGO<SoundSource>(0);
    bgm->Init(7);
    

    // 初期状態のアルファ設定
    m_spriteGameClear.SetAlpha(m_alpha);
}

void GameClear::Init()
{
    
    if (m_timeManager) {
        m_timeManager->Stop();
        float timeLeft = m_timeManager->GetGameTime();
        if (m_scoreManager) {
            int bonusScore = static_cast<int>(timeLeft * m_timeManager->TIME_SCORE_COEFFICIENT);
            m_scoreManager->AddScore(bonusScore);
            m_currentScore = m_scoreManager->m_score; 
        }
    }
}

GameClear::~GameClear()
{
}

void GameClear::SaveAndLoadRanking()
{
    std::vector<int> scores;

    // Assets/Data/score.json から読み込み
    std::ifstream ifs("Assets/Data/score.json");
    if (ifs.is_open()) {
        std::string token;
        while (ifs >> token) {
            std::string numStr = "";
            for (char c : token) {
                if (std::isdigit(static_cast<unsigned char>(c))) {
                    numStr += c;
                }
            }
            if (!numStr.empty()) {
                scores.push_back(std::stoi(numStr));
            }
        }
        ifs.close();
    }

    scores.push_back(m_currentScore);
    std::sort(scores.begin(), scores.end(), std::greater<int>());

    for (int r = 0; r < 4; ++r) {
        m_topScores[r] = (r < static_cast<int>(scores.size())) ? scores[r] : 0;
    }

    if (scores.size() > 10) {
        scores.resize(10);
    }

    std::ofstream ofs("Assets/Data/score.json");
    if (ofs.is_open()) {
        ofs << "[\n";
        for (size_t i = 0; i < scores.size(); ++i) {
            ofs << "  " << scores[i];
            if (i != scores.size() - 1) ofs << ",";
            ofs << "\n";
        }
        ofs << "]\n";
        ofs.close();
    }
}

void GameClear::Update()
{
    if (m_isFadeIn)
    {
        m_alpha += m_fadeSpeed;
        if (m_alpha >= 255)
        {
            m_alpha = 255;
            m_isFadeIn = false; // フェードイン完了

            // ============================================================
            // フェード完了の瞬間重い処理を一気に走らせる
            // ============================================================

            bgm->Play(false);
            bgm->SetVolume(1.5f);

            // 1. JSONの保存と読み込み（ここで m_topScores が確定）
            SaveAndLoadRanking();

            // 2. 今回のスコア用スプライトの初期化
            Vector3 basePosition = { 0.0f, 0.0f, 0.0f };
            float digitWidth = 200.0f;

            for (int i = 0; i < 5; ++i)
            {
                int pow10 = 1;
                for (int j = 0; j < i; ++j) pow10 *= 10;
                int digitNumber = (m_currentScore / pow10) % 10;

                char filePath[64];
                sprintf_s(filePath, "Assets/sprite/%d.dds", digitNumber);

                Vector3 pos = basePosition;
                pos.x -= (i - 2.0f) * digitWidth;

                m_spriteScore[i].Init(filePath, 220.0f, 220.0f);
                m_spriteScore[i].SetPosition(pos);
                m_spriteScore[i].SetMulColor({ 1.0f, 1.0f, 1.0f, 1.0f });
            }

            // 3. ランキング用スコア用スプライトの初期化
            Vector3 rankingBasePos = { 100.0f, 180.0f, 0.0f };
            float rowHeight = 150.0f;
            float rankDigitWidth = 60.0f;
            bool isHeartPlaced = false;

            for (int r = 0; r < 4; ++r)
            {
                int score = m_topScores[r];
                Vector3 rowPos = rankingBasePos;
                rowPos.y -= r * rowHeight;

                for (int i = 0; i < 5; ++i)
                {
                    int pow10 = 1;
                    for (int j = 0; j < i; ++j) pow10 *= 10;
                    int digitNumber = (score / pow10) % 10;

                    char filePath[64];
                    sprintf_s(filePath, "Assets/sprite/%d.dds", digitNumber);

                    Vector3 pos = rowPos;
                    pos.x -= (i - 2.0f) * rankDigitWidth;

                    m_spriteRankingScore[r][i].Init(filePath, 64.0f, 64.0f);
                    m_spriteRankingScore[r][i].SetPosition(pos);
                    m_spriteRankingScore[r][i].SetMulColor({ 1.0f, 1.0f, 1.0f, 1.0f });
                }

                m_hasHeart[r] = false;
                if (score == m_currentScore && !isHeartPlaced)
                {
                    m_hasHeart[r] = true;
                    isHeartPlaced = true;

                    Vector3 heartPos = rowPos;
                    heartPos.x -= (6 - 2.0f) * rankDigitWidth;

                    m_spriteHeart[r].Init("Assets/sprite/heart.dds", 80.0f, 80.0f);
                    m_spriteHeart[r].SetPosition(heartPos);
                    m_spriteHeart[r].SetMulColor({ 1.0f, 1.0f, 1.0f, 1.0f });
                }
            }

            // 全てのスプライトロードが終わってから安全に通知
            if (m_game) m_game->NotifyFadeInFinished();
        }
        m_spriteGameClear.SetAlpha(m_alpha);
        m_spriteGameClear.Update();
    }
    else
    {
        m_spriteBackground.Update();

        if (!m_showRanking)
        {
            // 今回のリザルト表示のUpdate
            for (int i = 0; i < 5; ++i)
            {
                m_spriteScore[i].Update();
            }

            if (g_pad[0]->IsTrigger(enButtonA))
            {
                m_showRanking = true;
            }
        }
        else
        {
            // ランキング表示のUpdate
            m_spriteRanking.SetPosition({ 0.0f, -120.0f, 0.0f });
            m_spriteRanking.SetScale({ 1.4f,1.4f,1.0f });
            m_spriteRanking.Update();

            for (int r = 0; r < 4; ++r)
            {
                for (int i = 0; i < 5; ++i)
                {
                    m_spriteRankingScore[r][i].Update();
                }

                // i(桁)のループの外に出し、1フレームに1回だけUpdateされるように
                if (m_hasHeart[r])
                {
                    m_spriteHeart[r].Update();
                }
            }

            if (g_pad[0]->IsTrigger(enButtonA))
            {
                NewGO<Title>(0, "title");
                DeleteGO(this);
            }
        }
    }
}

void GameClear::Render(RenderContext& rc)
{
    if (m_isFadeIn)
    {
        m_spriteGameClear.Draw(rc);
    }
    else
    {
        m_spriteBackground.Draw(rc);

        if (!m_showRanking)
        {
            // 今回のリザルト表示の描画
            for (int i = 0; i < 5; ++i)
            {
                m_spriteScore[i].Draw(rc);
            }
        }
        else
        {
            // ランキング表示の描画
            m_spriteRanking.Draw(rc);

            for (int r = 0; r < 4; ++r)
            {
                for (int i = 0; i < 5; ++i)
                {
                    m_spriteRankingScore[r][i].Draw(rc);
                }

                if (m_hasHeart[r])
                {
                    m_spriteHeart[r].Draw(rc);
                }
            }
        }
    }
}