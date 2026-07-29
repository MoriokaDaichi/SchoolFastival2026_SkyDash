#include "stdafx.h"
#include "GameOver.h"
#include "Game.h"
#include "Title.h"
#include "ScoreManager.h"
 
GameOver::GameOver()
{
	m_spriteRender.Init("Assets/sprite/GameOver.dds", 1920.0f, 1080.0f);

	// 最初は完全に透明にしておく
	m_spriteRender.SetAlpha(m_alpha);

    g_soundEngine->ResistWaveFileBank(1, "Assets/sound/GameOver.wav");
    // ワンショット再生。破棄はエンジンに任せるためポインタは保持しない
    SoundSource* se = NewGO<SoundSource>(0);
    se->Init(1);
    se->SetVolume(3.5f);
    se->Play(false);
}

GameOver::~GameOver(){}

void GameOver::Update()
{
    m_spriteRender.Update();

    // フェードイン処理
    if (m_isFadeIn)
    {
        m_alpha += m_fadeSpeed;

        if (m_alpha >= 255)
        {
            m_alpha = 255;
            m_isFadeIn = false; // フェードイン完了

            if (m_game == nullptr)
            {
                m_game = FindGO<Game>("game");
            }

            // 画面が完全に隠れたので、ここで重い削除処理を行う！
            if (m_game)
            {
                DeleteGO(m_game);
                m_game = nullptr; // 二重削除防止
            }
        }

        m_spriteRender.SetAlpha(m_alpha);
    }
    else
    {
        if (g_pad[0]->IsTrigger(enButtonA))
        {
            Title* title = NewGO<Title>(0, "title");
            DeleteGO(this);
        }
    }
}

void GameOver::Render(RenderContext& rc)
{
	m_spriteRender.Draw(rc);
}