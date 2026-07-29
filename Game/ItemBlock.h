#pragma once
#include "Block.h"

enum enItemType {
    enItemType_None,   // 中身なし
    enItemType_Coin,   // コイン
    enItemType_Heart   // ハート
};

// アイテムが出るブロック。
// 下から叩かれると、中身(コイン/ハート)の効果を即時適用しつつ、
// 演出用のモデルを飛び出させて表示する。
class ItemBlock : public Block
{
public:
    ItemBlock();
    ~ItemBlock() override;

    bool Start() override;
    void Update() override;
    void Render(RenderContext& rc) override;

    // 初期化関数
    void Init(const Vector3& pos, Player* player, ScoreManager* scoreManager, enItemType itemType);

    // プレイヤーが下から叩いたときに呼ばれる関数
    void OnHitFromBelow() override;

private:
    bool m_isHit = false;  // すでに叩かれたかフラグ
    enItemType m_itemType = enItemType_Coin;

    ModelRender     m_emptyModelRender;
    bool            m_isEmptyModelVisible = false; // 叩かれた後の空ブロックを表示するか

    // コイン/ハート演出用の変数
    ModelRender     m_coinModelRender;      // アイテムの描画用
    Vector3         m_coinPosition;         // アイテムの現在座標
    float           m_coinTargetY = 0.0f;   // アイテムが消える目標のY座標
    bool            m_isCoinAnimating = false; // 演出中かどうかのフラグ
    Quaternion      m_coinRotation;             // 演出の回転
};