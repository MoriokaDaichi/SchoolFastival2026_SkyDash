#include "stdafx.h"
#include "Star.h"
#include "Player.h"
#include "ScoreManager.h"
#include "Game.h"

namespace {
	const int STAR_SCORE = 1500;
}

Star::Star()
{
	//モデルを読み込む
	m_modelRender.Init("Assets/modelData/star.tkm");
	//効果音を読み込む
	g_soundEngine->ResistWaveFileBank(0, "Assets/sound/get.wav");
}

Star::~Star()
{
}

void Star::Update()
{
	if (m_isCollected) return;

	//回転処理。
	Rotation();

	//描画の更新処理
	m_modelRender.Update();
	m_modelRender.SetPosition(m_position);

	if (m_player == nullptr) return;

	Vector3 diff = m_player->m_position - m_position;
	if (diff.Length() <= 120.0f)
	{
		m_isCollected = true;

		SoundSource* se = NewGO<SoundSource>(0);
		se->Init(0);
		se->Play(false);
		se->SetVolume(3.5f);

		if (m_scoreManager != nullptr) m_scoreManager->AddScore(STAR_SCORE);
		if (m_game != nullptr) m_game->SetIsClear(true);
	}
}

void Star::Rotation()
{
	//回転を加算する。
	m_rotation.AddRotationDegY(2.0f);

	//ModelRenderに回転伝える
	m_modelRender.SetRotation(m_rotation);
}

void Star::Render(RenderContext& rc)
{
	m_modelRender.Draw(rc);
}