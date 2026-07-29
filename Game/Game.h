#pragma once

#include "Level3DRender/LevelRender.h"
#include <filesystem>
#include <vector>

class Player;
class BackGround;
class GameCamera;
class ScoreManager;
class TimeManager;
class Coin;
class Star;
class GameClear;
class MovingFloor;
class Heart;
class Block;
class Enemy;
class HpManager;

class Game : public IGameObject
{
public:
	Game();
	~Game();
	bool Start() override;
	void Update() override;
	void Render(RenderContext& rc) override;

public:
	void SetIsClear(bool isCleared) {
		m_isGameCleared = isCleared;
	}

	void NotifyFadeInFinished() { m_isFadeInFinished = true; }

	void LoadStageData(const char* filePath);
	void ClearStageData();			//古いオブジェクトの破棄用

private:
	// ─── ゲーム冒頭の進行状態 ───
	enum class EnGameState
	{
		MapIntro,	// マップ紹介中(カメラが自動で巡回)
		Countdown,	// 「Ready.」→「GO.」の表示中
		Playing,	// 通常プレイ中
		Paused,		// ポーズ中
	};

	// ─── 「Ready.」→「GO.」の表示フェーズ ───
	enum class EnCountdownPhase
	{
		Ready,	// 「Ready.」表示中
		Go,		// 「GO.」表示中
	};

	void StartMapIntro();		// マップ紹介ツアーを開始する
	void OnMapIntroFinished();	// マップ紹介が終わった時に呼ばれる
	void UpdateCountdown();		// 「Ready.」→「GO.」の進行処理
	void StartGamePlay();		// 「GO.」表示終了時に呼ばれ、実際にゲームを開始する
	void EnterPause();			// ポーズ画面に入る処理(プレイヤー・タイマー・エネミーを停止)
	void ExitPause();			// ポーズを解除して再開する処理
	void UpdatePause();			// ポーズ中の更新処理(選択・決定入力の監視)

	// ─── ポーズ中の選択項目 ───
	enum class EnPauseSelect
	{
		BackToGame,		// もどる(インゲームに戻る)
		BackToTitle,	// はじめから(タイトルに戻る)
	};

private:
	// 単一のオブジェクト用メンバ変数
	BackGround* m_backGround = nullptr;
	Player* m_player = nullptr;
	GameCamera* m_gameCamera = nullptr;
	ScoreManager* m_scoreManager = nullptr;
	TimeManager* m_timeManager = nullptr;
	SkyCube* m_skyCube = nullptr;
	Heart* m_heart = nullptr;
	Star* m_star = nullptr;
	GameClear* m_gameClear = nullptr;
	HpManager* m_hpManager = nullptr;

	// 複数生成するオブジェクトを管理するリスト
	std::vector<Enemy*> m_enemies;		//エネミー
	std::vector<MovingFloor*> m_movingFloors;
	std::vector<Coin*>        m_coins;
	std::vector<Block*>       m_blocks;

private:
	ModelRender m_modelRender;
	Vector3 m_pos;
	bool m_isGameCleared = false;
	bool m_isFadeInFinished = false; // フェードインが完了したかどうかのフラグ
	std::filesystem::file_time_type m_lastWriteTime;
	int m_reloadWaitFrames = 0;		//リロードのウェイト用カウンタ
	int m_fileCheckCounter = 0;   // 次のファイルチェックまでのカウンタ
	SoundSource* bgm;

	// ─── マップ紹介・Ready/GO表示用 ───
	EnGameState m_gameState = EnGameState::MapIntro;
	bool m_mapIntroSkipping = false;	// セレクトでマップ紹介をスキップ中(カメラがプレイヤーへ戻り切るのを待っている状態)か

	SpriteRender m_readySprite;		// 「Ready.」表示用(Ready.dds)
	SpriteRender m_goSprite;			// 「GO.」表示用(GO.dds)
	EnCountdownPhase m_countdownPhase = EnCountdownPhase::Ready;	// 現在の表示フェーズ
	float m_countdownTimer = 0.0f;
	static constexpr float READY_DISPLAY_SECONDS = 1.4f;	// 「Ready.」の表示時間(秒)
	static constexpr float GO_DISPLAY_SECONDS = 0.5f;		// 「GO.」の表示時間(秒)。表示後すぐにゲームを開始したいので短めに設定

	// ─── ポーズ画面用 ───
	void UpdatePauseButtonVisual(SpriteRender& sprite, const Vector3& basePos, bool isSelected);	// ポーズ選択ボタン1つ分の色・拡縮アニメーションを計算してUpdateする

	SpriteRender m_pauseSprite;			// ポーズ画面の背景(PauseBack.dds)
	SpriteRender m_pauseTitleSprite;		// ポーズ画面のタイトルロゴ(Pause.dds)
	SpriteRender m_backToGameSprite;		// 「もどる」ボタン(BackGame.dds)
	SpriteRender m_backToTitleSprite;		// 「はじめから」ボタン(BacktoTitle.dds)

	Vector3 m_backToGameBasePos = { 0.0f, 20.0f, 0.0f };	// 「もどる」ボタンの基準座標
	Vector3 m_backToTitleBasePos = { 0.0f, -180.0f, 0.0f };	// 「はじめから」ボタンの基準座標

	float m_pauseAnimTimer = 0.0f;			// 選択中ボタンのふわふわアニメーション用の経過時間

	EnPauseSelect m_pauseSelect = EnPauseSelect::BackToGame;	// 現在選択中の項目
	bool m_pauseStickNeutral = true;		// 左スティックが中央に戻っているか(連続切り替え防止用)
	bool m_pauseResuming = false;			// 「もどる」決定後、Aボタンが離されるのを待っている状態か
};