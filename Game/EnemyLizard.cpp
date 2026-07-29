#include "stdafx.h"
#include "EnemyLizard.h"

namespace
{
	// キャラコン・回転
	const float CHARACTER_RADIUS = 30.0f;
	const float CHARACTER_HEIGHT = 60.0f;
}

EnemyLizard::EnemyLizard()
{
	m_hp = 2;
	m_canKnockback = false;

	m_animationClip.Load("Assets/animData/EnemyWalk.tka");
	m_animationClip.SetLoopFlag(true);

	m_modelRender.Init("Assets/modelData/Enemy_Nokonoko.tkm", &m_animationClip, 1);
	m_characterController.Init(CHARACTER_RADIUS, CHARACTER_HEIGHT, m_position);
	m_modelRender.SetScale(2.5f, 2.5f, 2.5f);

	EffectEngine::GetInstance()->ResistEffect(1, u"Assets/Effect/enemy.efk");
}

EnemyLizard::~EnemyLizard() {}