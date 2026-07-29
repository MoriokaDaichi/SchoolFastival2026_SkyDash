#pragma once

class Game;

class TimeManager :public IGameObject
{
public:
    TimeManager();
    ~TimeManager();

    void Update() override;
    void Render(RenderContext& rc) override;

public:
    // 残り時間を取得する関数
    float GetGameTime() const { return m_gameTime; }
    // 時間を止めるための関数
    void Stop() { m_isActive = false; }

    // 止めていた時間を再開する関数(カウントダウン終了時に呼び出す想定)
    void StartTimer() { m_isActive = true; }

    // 残り時間をスコアにする際の係数
    static constexpr float TIME_SCORE_COEFFICIENT = 20.0f;

    // 外から m_game をセットするためのセッター関数
    void SetGame(class Game* game) { m_game = game; }

    // UI(タイマー表示)の表示/非表示を切り替える(マップ紹介・カウントダウン中は非表示にする用)
    void SetVisible(bool visible) { m_isVisible = visible; }

private:
    SpriteRender m_bgSprite;          // 背景用
    SpriteRender m_colonSprite;       // コロン用
    SpriteRender m_backColonSprite;
    SpriteRender m_numberSprites[6][10]; // 6桁分 × 0～9の数字
    SpriteRender m_backNumberSprites[6][10];
    int m_displayDigits[6] = { 0 };     //現在どの数字を表示中かを記録する配列 [十の位, 一の位, 小数一, 小数二]

    float m_gameTime = 0.0f;    // 経過時間
    float m_oldGameTime = -1.0f; // 前回の時間（更新判定用）
    bool m_isActive = true;   //カウントを止める用
    bool m_isGameOverTriggered = false; // ゲームオーバーを1度だけ生成するためのフラグ
    Game* m_game;           // Gameオブジェクトへのポインタ
    float m_scale = 0.3f;
    bool m_isVisible = false; // UIを表示するかどうか(マップ紹介・カウントダウン中はfalse)
};