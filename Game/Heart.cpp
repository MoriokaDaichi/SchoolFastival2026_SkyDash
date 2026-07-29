#include "stdafx.h"
#include "Heart.h"
#include "Player.h"

Heart::Heart()
{
	//モデルを読み込む
	m_modelRender.Init("Assets/modelData/heart.tkm");
	m_modelRender.SetScale({ 30.0f, 30.0f, 30.0f });
	//効果音を読み込む
	g_soundEngine->ResistWaveFileBank(3, "Assets/sound/AppleGet.wav");

	m_player = nullptr;
}

Heart::~Heart()
{

}

void Heart::Init(Player* player,const Vector3& pos)
{
	m_player = player;
	m_position = pos;

	// モデルに初期座標を反映
	m_modelRender.SetPosition(m_position);
}


void Heart::Update()
{
	if (m_isCollected) return;   // ガード追加

	Rotation();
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
void Heart::Rotation()
{
	//回転を加算する。
	m_rotation.AddRotationDegY(2.0f);

	//ModelRenderに回転伝える
	m_modelRender.SetRotation(m_rotation);
}

void Heart::Collect()
{
	SoundSource* se = NewGO<SoundSource>(0);
	se->Init(3);
	se->Play(false);
	se->SetVolume(3.5f);

	m_player->AddHealth(1);

	if (m_onCollected) {
		m_onCollected();
	}

	// 自身を削除
	DeleteGO(this);
}

void Heart::Render(RenderContext& rc)
{
	m_modelRender.Draw(rc);
}