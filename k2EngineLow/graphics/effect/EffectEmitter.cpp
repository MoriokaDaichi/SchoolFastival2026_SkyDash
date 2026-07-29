#include "k2EngineLowPreCompile.h"
#include "EffectEmitter.h"

namespace nsK2EngineLow {
	EffectEmitter::EffectEmitter() : m_lifeTime(-1.0f)
	{

	}

	EffectEmitter::~EffectEmitter()
	{

	}

	void EffectEmitter::Init(const int number)
	{
		m_effect.Init(number);
		m_lifeTime = -1.0f; // 初期化
	}

	void EffectEmitter::Update()
	{
		m_effect.Update();
	}
}