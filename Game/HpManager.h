#pragma once

class Player;

class HpManager : public IGameObject
{
public:
    HpManager();
    ~HpManager();

    void Update() override;
    void Render(RenderContext& rc) override;

    // プレイヤーへのポインタをセットするセッター
    void SetPlayer(Player* player) { m_player = player; }

    // UI(HP表示)の表示/非表示を切り替える(マップ紹介・カウントダウン中は非表示にする用)
    void SetVisible(bool visible) { m_isVisible = visible; }

private:
    Player* m_player = nullptr;
    bool m_isVisible = false; // UIを表示するかどうか(マップ紹介・カウントダウン中はfalse)

    nsK2Engine::SpriteRender m_hpUiSprite;        // "HP" というベーステキスト画像用
    nsK2Engine::SpriteRender m_hpNumberSprites[6]; // HP0.dds ～ HP5.dds 用の配列
    float m_baseX = -800.0f;
    float m_baseY = 430.0f;
    float m_scale = 0.2f;

};