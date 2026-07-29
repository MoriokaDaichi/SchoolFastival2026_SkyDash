#include "stdafx.h"
#include "Coin.h"
#include "Player.h"
#include "ScoreManager.h"

namespace
{
	const int COIN_SCORE = 300;
}

Coin::Coin()
{
	//モデルを読み込む
	m_modelRender.Init("Assets/modelData/coin.tkm");
	//効果音を読み込む
	g_soundEngine->ResistWaveFileBank(0, "Assets/sound/get.wav");

	m_player = nullptr;
	m_scoreManager = nullptr;
}

Coin::~Coin()
{

}

void Coin::Init(Player* player, ScoreManager* scoreManager, const Vector3& pos)
{
	m_player = player;
	m_scoreManager = scoreManager;
	m_position = pos;

	// モデルに初期座標を反映
	m_modelRender.SetPosition(m_position);
}

void Coin::Update()
{
	if (m_isCollected) return;   // ガード追加

	//回転処理。
	Rotation();

	//描画の更新処理
	m_modelRender.Update();
	m_modelRender.SetPosition(m_position);

	if (m_player != nullptr)
	{
		Vector3 diff = m_player->m_position - m_position;
		if (diff.Length() <= 120.0f)
		{
			Collect();
		}
	}

}

//回転処理。
void Coin::Rotation()
{
	//回転を加算する。
	m_rotation.AddRotationDegY(2.0f);

	//ModelRenderに回転伝える
	m_modelRender.SetRotation(m_rotation);
}

void Coin::Collect()
{
	if (m_isCollected) return;
	m_isCollected = true;

	SoundSource* se = NewGO<SoundSource>(0);
	se->Init(0);
	se->Play(false);
	se->SetVolume(3.5f);

	if (m_scoreManager != nullptr) {
		//コンボ倍率を考慮してスコアを加算する。
		m_scoreManager->AddComboCoin(COIN_SCORE);
	}

	// 自身を削除
	DeleteGO(this);
}

void Coin::Render(RenderContext& rc)
{
	m_modelRender.Draw(rc);
}