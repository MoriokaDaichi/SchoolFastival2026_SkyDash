#include "stdafx.h"
#include "ItemBlock.h"
#include "Player.h"
#include "ScoreManager.h"

namespace {
    const int COIN_SCORE = 500;
    const int HEART_SOUND_BANK_ID = 3;
    const int COIN_SOUND_BANK_ID = 0;
}

ItemBlock::ItemBlock() {}
ItemBlock::~ItemBlock() {}

bool ItemBlock::Start()
{
    g_soundEngine->ResistWaveFileBank(COIN_SOUND_BANK_ID, "Assets/sound/get.wav");
    g_soundEngine->ResistWaveFileBank(HEART_SOUND_BANK_ID, "Assets/sound/AppleGet.wav");
    return true;
}

void ItemBlock::Init(const Vector3& pos, Player* player, ScoreManager* scoreManager, enItemType itemType)
{
    m_player = player;
    m_scoreManager = scoreManager;
    m_itemType = itemType;

    InitCommon("Assets/modelData/HatenaBlock.tkm", pos);
    m_emptyModelRender.Init("Assets/modelData/block_empty.tkm");
    m_emptyModelRender.SetPosition(pos);
}

void ItemBlock::Update()
{
    if (m_isEmptyModelVisible)
    {
        // 叩かれた後は「空っぽブロック」を更新する
        m_emptyModelRender.Update();
    }
    else
    {
        // 叩かれる前は「？」ブロックを更新する
        Block::Update();
    }

    // アイテムの飛び出す演出処理
    if (m_isCoinAnimating)
    {
        m_coinPosition.y += 10.0f;

        // 目標の高さに達したかチェック
        if (m_coinPosition.y >= m_coinTargetY)
        {
            // 演出フラグをOFFにして、動くのを止める
            m_isCoinAnimating = false;
        }

        // アイテムモデルに座標を反映して更新
        m_coinModelRender.SetPosition(m_coinPosition);
        m_coinRotation.AddRotationDegY(2.0f);
        m_coinModelRender.SetRotation(m_coinRotation);
        m_coinModelRender.Update();
    }
}

void ItemBlock::Render(RenderContext& rc)
{
    if (m_isEmptyModelVisible)
    {
        // 叩かれた後は「空っぽブロック」を描画する
        m_emptyModelRender.Draw(rc);
    }
    else
    {
        // 叩かれる前は「？」ブロックを描画する
        Block::Render(rc);
    }

    // 演出中のみ、アイテムのモデルを描画する
    if (m_isCoinAnimating)
    {
        m_coinModelRender.Draw(rc);
    }
}

void ItemBlock::OnHitFromBelow()
{
    if (m_isHit) return; // すでに叩かれていたら何もしない
    m_isHit = true;

    if (m_itemType == enItemType_Coin)
    {
        SoundSource* se = NewGO<SoundSource>(0);
        se->Init(COIN_SOUND_BANK_ID);
        se->Play(false);
        se->SetVolume(3.5f);

        if (m_scoreManager != nullptr) {
            m_scoreManager->AddScore(COIN_SCORE);
        }

        // 演出用の見た目をコインに設定
        m_coinModelRender.Init("Assets/modelData/coin.tkm");
    }
    else if (m_itemType == enItemType_Heart)
    {
        // Heartもオブジェクトを経由せず効果を直接適用する。
        if (m_player != nullptr)
        {
            m_player->AddHealth(1);
        }

        SoundSource* se = NewGO<SoundSource>(0);
        se->Init(HEART_SOUND_BANK_ID);
        se->Play(false);
        se->SetVolume(3.5f);

        // 演出用の見た目をハートに設定
        m_coinModelRender.Init("Assets/modelData/heart.tkm");
        m_coinModelRender.SetScale({ 30.0f, 30.0f, 30.0f });
    }

    // 共通の飛び出す演出用初期化
    m_coinPosition = m_position;
    m_coinTargetY = m_position.y + 200.0f;
    m_isCoinAnimating = true;

    // 見た目を「空っぽのブロック」に切り替える。
    // (m_modelRenderの再InitはGemometryDataの二重登録によるクラッシュの
    //  原因になるため行わない。表示はフラグで切り替えるだけにする)
    m_isEmptyModelVisible = true;
}