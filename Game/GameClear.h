#pragma once

class TimeManager;
class ScoreManager;
class Game;

class GameClear : public IGameObject
{
public:
	GameClear();
	~GameClear();

	// 更新処理
	void Update();
	// 描画処理
	void Render(RenderContext& rc) override;

	void Init();

	// ランキングの保存・読み込み関数
	void SaveAndLoadRanking();

	// メンバ変数
	SoundSource* bgm;
	TimeManager* m_timeManager = nullptr;
	ScoreManager* m_scoreManager = nullptr;

	SpriteRender m_spriteGameClear;  // GameClear用
	SpriteRender m_spriteBackground; // 背景用
	SpriteRender m_spriteRanking;     // ランキング画面用
	SpriteRender m_spriteScore[5];	//スコア表示用の配列[6桁分]
	SpriteRender m_spriteRankingScore[4][5];	//ランキング上位4人分のスコア表示用 (4人分×6桁)
	SpriteRender m_spriteHeart[4];			//各行のハート用スプライト
	bool m_hasHeart[4] = { false };  //表示フラグ

	int m_alpha = 0;                 // 現在の透明度 (0〜255)
	bool m_isFadeIn = true;          // フェードイン中かどうかのフラグ
	const int m_fadeSpeed = 10;      // 1フレームごとに増やすアルファ値

	Game* m_game = nullptr;          // Gameへのポインタを保持する変数
	int m_currentScore;				 // ScoreManagerが消える前にスコアを保存する変数
	bool m_showRanking = false;      // ランキング画面を表示中かどうかのフラグ
	int m_topScores[4] = { 0 };      // 上位4件のスコア数値を保持する配列
};

