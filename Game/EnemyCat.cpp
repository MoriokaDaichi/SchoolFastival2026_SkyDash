#include "stdafx.h"
#include "EnemyCat.h"

namespace
{
	// キャラコン・回転
	const float CHARACTER_RADIUS = 25.0f;
	const float CHARACTER_HEIGHT = 50.0f;
}

EnemyCat::EnemyCat()
{
    m_hp = 1; // 1回で倒れる

    m_animationClip.Load("Assets/animData/CatWalk.tka");
    m_animationClip.SetLoopFlag(true);

    m_modelRender.Init("Assets/modelData/Enemy_Cat.tkm", &m_animationClip, 1);

    // キャラコン・スケールなどの初期化
    m_characterController.Init(CHARACTER_RADIUS, CHARACTER_HEIGHT, m_position);
    m_modelRender.SetScale(2.0f, 2.0f, 2.0f);

    EffectEngine::GetInstance()->ResistEffect(1, u"Assets/Effect/enemy.efk");
}

EnemyCat::~EnemyCat() {}