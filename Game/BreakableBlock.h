#pragma once
#include "Block.h"

// 壊れるブロック。
// 下から叩かれると、エフェクトを発生させて自分自身を削除する。
class BreakableBlock : public Block
{
public:
    BreakableBlock();
    ~BreakableBlock() override;

    bool Start() override;

    // 初期化関数
    void Init(const Vector3& pos, Player* player, ScoreManager* scoreManager);

    // プレイヤーが下から叩いたときに呼ばれる関数
    void OnHitFromBelow() override;

private:
    bool m_isDeleted = false;  // 二重削除防止フラグ
};