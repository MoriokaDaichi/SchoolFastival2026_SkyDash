#include "stdafx.h"
#include "BreakableBlock.h"
#include "graphics/effect/EffectEmitter.h"
#include "EffectManager.h"
#include "Player.h"
#include "ScoreManager.h"

BreakableBlock::BreakableBlock() {}
BreakableBlock::~BreakableBlock() {}

bool BreakableBlock::Start()
{
    EffectEngine::GetInstance()->ResistEffect(0, u"Assets/Effect/Block.efk");
    return true;
}

void BreakableBlock::Init(const Vector3& pos, Player* player, ScoreManager* scoreManager)
{
    m_player = player;
    m_scoreManager = scoreManager;

    InitCommon("Assets/modelData/block.tkm", pos);
}

void BreakableBlock::OnHitFromBelow()
{
    if (m_isDeleted) return;   // 既に削除予約済みなら何もしない

    // 二重削除防止フラグを立てる
    m_isDeleted = true;

    // エフェクトの発生やSEを鳴らす処理
    EffectEmitter* effectEmitter = NewGO<EffectEmitter>(0);
    effectEmitter->Init(0);
    effectEmitter->SetScale({ 30.0f,30.0f,30.0f });
    effectEmitter->SetPosition(m_position);
    effectEmitter->Play();

    EffectManager* fxMgr = NewGO<EffectManager>(0);
    fxMgr->Setup(effectEmitter, 3.0f);

    // 自分が消える前に、外部(Game)が持っている
    // このBlockへの生ポインタをリストから除外してもらう
    if (m_onDestroyed)
    {
        m_onDestroyed(this);
    }

    // 自分自身をゲームから削除
    DeleteGO(this);
}