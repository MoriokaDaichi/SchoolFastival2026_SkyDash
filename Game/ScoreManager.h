#pragma once

class ComboManager;

class ScoreManager : public IGameObject
{
public:
	ScoreManager();
	~ScoreManager();
	void Update() override;
	void Render(RenderContext& rc) override;

public:
	void AddScore(int amount);
	//コンボを考慮したスコア加算。コインを取得した時はAddScoreの代わりにこちらを呼ぶ。
	void AddComboCoin(int baseScore);

	// UI(スコア表示)の表示/非表示を切り替える(マップ紹介・カウントダウン中は非表示にする用)
	void SetVisible(bool visible) { m_isVisible = visible; }

	int m_score = 0;
	int m_oldScore = -1;
	static const int MAX_DIGITS = 5;
	int m_displayDigits[MAX_DIGITS] = { 0 };
	SpriteRender m_numberSprites[MAX_DIGITS][10];
	float m_scale = 0.2f;

	// 画面に表示中のスコア(実際のm_scoreへ毎フレーム少しずつ近づける。カウントアップ演出用)
	int m_displayScore = 0;
	// 表示スコアが実スコアに追いつく速さ(差分をこの値で割った分だけ毎フレーム加算する。小さいほど速い)
	static const int SCORE_COUNT_UP_DIVISOR = 8;

	// 加算されたスコアをスコア表示の下に一定時間だけポップアップ表示するための情報
	static const int MAX_ADDED_DIGITS = 4;               // 加算量の最大桁数(9999まで。必要なら調整)
	static const int ADDED_SCORE_DISPLAY_FRAMES = 60;    // 表示継続フレーム数(60fps換算で約1秒)
	int m_addedScore = 0;                                 // 直近に加算されたスコア量
	int m_addedScoreDigits[MAX_ADDED_DIGITS] = { 0 };
	int m_addedScoreDisplayFrames = 0;                    // 残り表示フレーム数(0以下で非表示)
	// 加算スコア表示は本体スコアと同じ大きさ(m_scale)・同じ桁位置で表示する
	float m_addedScoreRiseDistance = 40.0f;               // 表示中に上へ移動する総距離
	SpriteRender m_addedScoreSprites[MAX_ADDED_DIGITS][10];

private:
	//コンボの管理(状態・タイマー・ゲージ描画)はComboManagerに委譲する。
	ComboManager* m_comboManager = nullptr;

	bool m_isVisible = false; // UIを表示するかどうか(マップ紹介・カウントダウン中はfalse)

	//加算スコアのポップアップ表示を開始する
	void ShowAddedScore(int amount);
};