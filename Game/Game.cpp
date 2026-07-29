#include "stdafx.h"
#include "Game.h"
#include "BackGround.h"
#include "Player.h"
#include "GameCamera.h"
#include "ScoreManager.h"
#include "TimeManager.h"
#include "Coin.h"
#include "GameClear.h"
#include "Star.h"
#include "MovingFloor.h"
#include "Heart.h"
#include "BreakableBlock.h"
#include "ItemBlock.h"
#include "EnemyCat.h"
#include "EnemyLizard.h"
#include "Title.h"
#include "HpManager.h"

#include <fstream>
#include <algorithm>
#include <cmath>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

// JSONの [x, y, z] 配列を Vector3 に変換するヘルパー関数
static Vector3 AsVector3(const json& j) {
	return Vector3(j[0].get<float>(), j[1].get<float>(), j[2].get<float>());
}
// ──────────────────────────────────────────────────

Game::Game()
{
	// ------------------------------------------------------------
	// 基盤・管理マネージャー系のオブジェクト生成
	// ------------------------------------------------------------
	m_backGround = NewGO<BackGround>(0);

	m_player = NewGO<Player>(1, "player");
	m_player->m_game = this;

	m_gameCamera = NewGO<GameCamera>(2, "gamecamera");
	m_gameCamera->m_player = m_player;

	m_scoreManager = NewGO<ScoreManager>(0);

	m_timeManager = NewGO<TimeManager>(0);
	m_timeManager->SetGame(this);
	m_timeManager->Stop(); // ★ マップ紹介・カウントダウン中はタイマーを止めておく(StartGamePlay()で再開する)

	m_skyCube = NewGO<SkyCube>(0);
	m_skyCube->SetType(enSkyCubeType_DayToon);
	m_skyCube->SetScale(1500.0f);

	m_heart = NewGO<Heart>(0, "heart");
	m_heart->m_player = m_player;
	m_heart->m_position = { 600.0f, -170.0f, 0.0f };
	m_heart->SetOnCollected([this]() { m_heart = nullptr; });

	m_hpManager = NewGO<HpManager>(0, "hp_manager");
	m_hpManager->SetPlayer(m_player);

	// 「Ready.」「GO.」表示用スプライトの初期化
	m_readySprite.Init("Assets/sprite/Ready.dds", 1920.0f, 1080.0f);
	m_readySprite.SetPosition({ 0.0f, 0.0f, 0.0f });
	m_readySprite.SetScale({ 1.0f, 1.0f, 1.0f });

	m_goSprite.Init("Assets/sprite/GO.dds", 1920.0f, 1080.0f);
	m_goSprite.SetPosition({ 0.0f, 0.0f, 0.0f });
	m_goSprite.SetScale({ 1.0f, 1.0f, 1.0f });

	// ポーズ画面表示用スプライトの初期化
	m_pauseSprite.Init("Assets/sprite/PauseBack.dds", 1920.0f, 1080.0f);
	m_pauseSprite.SetPosition({ 0.0f, 0.0f, 0.0f });
	m_pauseSprite.SetScale({ 1.0f, 1.0f, 1.0f });
	m_pauseSprite.SetAlpha(120.0f);

	// ポーズ画面タイトルロゴの初期化(Pause.dds)
	m_pauseTitleSprite.Init("Assets/sprite/Pause.dds", 360.0f, 202.0f);
	m_pauseTitleSprite.SetPosition({ 0.0f, 320.0f, 0.0f });
	m_pauseTitleSprite.SetScale({ 1.0f, 1.0f, 1.0f });

	// ポーズ選択肢ボタンの初期化
	// (「もどる」「はじめから」を常に両方表示しておき、選択中の方だけ色とアニメーションで強調する方式)
	m_backToGameSprite.Init("Assets/sprite/BackGame.dds", 381.0f, 214.0f);
	m_backToGameSprite.SetPosition(m_backToGameBasePos);
	m_backToGameSprite.SetScale({ 1.0f, 1.0f, 1.0f });

	m_backToTitleSprite.Init("Assets/sprite/BacktoTitle.dds", 581.0f, 327.0f);
	m_backToTitleSprite.SetPosition(m_backToTitleBasePos);
	m_backToTitleSprite.SetScale({ 1.0f, 1.0f, 1.0f });

	// BGM初期化
	g_soundEngine->ResistWaveFileBank(4, "Assets/sound/GameBGM.wav");
	bgm = NewGO<SoundSource>(0);
	bgm->Init(4);
	bgm->Play(true);
	bgm->SetVolume(0.5f);

	// ------------------------------------------------------------
	// JSONからステージデータをロードする
	// ------------------------------------------------------------
	LoadStageData("Assets/Data/stage_data.json");
}

void Game::LoadStageData(const char* filePath)
{
	std::ifstream file(filePath);
	if (!file.is_open()) {
		return;
	}

	json data;
	file >> data;

	// 1. スターの生成
	if (data.contains("star")) {
		m_star = NewGO<Star>(0, "star");
		m_star->m_position = AsVector3(data["star"]["position"]);
		m_star->m_scoreManager = m_scoreManager;
		m_star->m_player = m_player;
		m_star->m_game = this;
	}

	// 2. 動く床の生成
	for (const auto& f : data["moving_floors"]) {
		auto* floor = NewGO<MovingFloor>(0, f["name"].get<std::string>().c_str());
		floor->m_player = m_player;
		floor->SetPosition(AsVector3(f["position"]));

		enMoveAxis axis = (f["axis"].get<std::string>() == "X") ? enMoveAxis_X : enMoveAxis_Z;
		floor->SetMoveAxis(axis);
		floor->SetLimit(f["limit"].get<float>());
		floor->SetSpeed(f["speed"].get<float>());
		m_movingFloors.push_back(floor);
	}

	// 3. コインの生成
	for (const auto& c : data["coins"]) {
		Coin* coin = NewGO<Coin>(0, "coin");
		coin->Init(m_player, m_scoreManager, AsVector3(c));
		m_coins.push_back(coin);
	}

	// ブロックをm_blocksに登録し、消滅時の後始末コールバックを仕込む共通処理
	// (壊れるブロックはOnHitFromBelow内でDeleteGO(this)するため、
	//  消える前にm_blocksから自分のポインタを除いてもらう必要がある)
	auto RegisterBlock = [this](Block* block) {
		block->SetOnDestroyed([this](Block* deadBlock) {
			auto& v = m_blocks;
			v.erase(std::remove(v.begin(), v.end(), deadBlock), v.end());
			});
		m_blocks.push_back(block);
		};

	// 4. 個別ブロックの生成
	// (typeに応じて、壊れるブロック/アイテムが出るブロックをそれぞれ生成する)
	for (const auto& b : data["blocks"]) {
		std::string typeStr = b["type"].get<std::string>();
		Vector3 pos = AsVector3(b["position"]);

		Block* block = nullptr;
		if (typeStr == "Breakable") {
			BreakableBlock* breakable = NewGO<BreakableBlock>(0, "block");
			breakable->Init(pos, m_player, m_scoreManager);
			block = breakable;
		}
		else {
			enItemType itemType = enItemType_None;
			if (b["item_type"].get<std::string>() == "Heart") itemType = enItemType_Heart;
			if (b["item_type"].get<std::string>() == "Coin") itemType = enItemType_Coin;

			ItemBlock* itemBlock = NewGO<ItemBlock>(0, "block");
			itemBlock->Init(pos, m_player, m_scoreManager, itemType);
			block = itemBlock;
		}
		RegisterBlock(block);
	}

	// 5. 敷き詰めブロックの自動生成(常に壊れるブロックとして生成する)
	for (const auto& grid : data["block_grids"]) {
		Vector3 centerPos = AsVector3(grid["center_position"]);
		float blockSize = grid["block_size"].get<float>();
		int heightCount = grid["height_count"].get<int>();
		int minX = grid["range_x"][0].get<int>();
		int maxX = grid["range_x"][1].get<int>();
		int minZ = grid["range_z"][0].get<int>();
		int maxZ = grid["range_z"][1].get<int>();

		for (int h = 0; h < heightCount; ++h) {
			float y = centerPos.y + (h == 0 ? -blockSize * 0.5f : blockSize * 0.5f);
			for (int x = minX; x <= maxX; ++x) {
				for (int z = minZ; z <= maxZ; ++z) {
					BreakableBlock* breakable = NewGO<BreakableBlock>(0, "block");
					Vector3 pos(centerPos.x + (x * blockSize), y, centerPos.z + (z * blockSize));
					breakable->Init(pos, m_player, m_scoreManager);
					RegisterBlock(breakable);
				}
			}
		}
	}

	// 6. エネミーの生成
	auto SpawnEnemyCommon = [this](auto* enemy, const std::vector<Vector3>& route) {
		enemy->SetPatrolPoints(route);
		enemy->SetPosition(route[0]);
		enemy->m_scoreManager = m_scoreManager;

		// 敵が自滅(DeleteGO)する直前に呼ばれる。
		// m_enemies に残ったままだとClearStageData側で二重DeleteGOしてしまうため、
		// 消える前に必ずリストから外しておく(ダングリングポインタ対策)
		enemy->SetOnDestroyed([this](Enemy* deadEnemy) {
			auto& v = m_enemies;
			v.erase(std::remove(v.begin(), v.end(), deadEnemy), v.end());
			if (m_player) {
				m_player->UnregisterEnemy(deadEnemy);
			}
			});

		m_enemies.push_back(enemy);
		m_player->RegisterEnemy(enemy);
		};

	for (const auto& e : data["enemies"]) {
		std::vector<Vector3> route;
		for (const auto& pt : e["route"]) {
			route.push_back(AsVector3(pt));
		}

		std::string type = e["type"].get<std::string>();
		if (type == "cat") {
			SpawnEnemyCommon(NewGO<EnemyCat>(0, "enemyCat"), route);
		}
		else if (type == "lizard") {
			SpawnEnemyCommon(NewGO<EnemyLizard>(0, "enemyLizard"), route);
		}
	}

	// ─── 読み込み成功時のファイルの更新日時を記憶 ───
	m_lastWriteTime = std::filesystem::last_write_time(filePath);
}

void Game::ClearStageData()
{
	//敵本体を消す前に、プレイヤーが覚えている敵リストをリセット
	if (m_player)
	{
		m_player->ClearRegisteredEnemies();
	}

	// 動く床の破棄
	for (auto* floor : m_movingFloors) { if (floor) DeleteGO(floor); }
	m_movingFloors.clear();

	// コインの破棄
	for (auto* coin : FindGOs<Coin>("coin")) {
		DeleteGO(coin);
	}
	m_coins.clear();

	// ブロックの破棄
	for (auto* block : m_blocks) { if (block) DeleteGO(block); }
	m_blocks.clear();

	// エネミーの破棄
	for (auto* enemy : m_enemies) { if (enemy) DeleteGO(enemy); }
	m_enemies.clear();

	// スターの破棄
	if (m_star) { DeleteGO(m_star); m_star = nullptr; }
}

Game::~Game()
{
	ClearStageData();   // m_movingFloors, m_coins, m_blocks, m_enemies, m_star をまとめて処理

	if (m_backGround) { DeleteGO(m_backGround);   m_backGround = nullptr; }
	if (m_gameCamera) { DeleteGO(m_gameCamera);   m_gameCamera = nullptr; }
	if (m_skyCube) { DeleteGO(m_skyCube);      m_skyCube = nullptr; }

	if (m_heart) { DeleteGO(m_heart); m_heart = nullptr; }

	if (m_player) { DeleteGO(m_player);       m_player = nullptr; }
	if (m_scoreManager) { DeleteGO(m_scoreManager); m_scoreManager = nullptr; }
	if (m_timeManager) { DeleteGO(m_timeManager);  m_timeManager = nullptr; }
	if (m_hpManager) { DeleteGO(m_hpManager); m_hpManager = nullptr; }

	DeleteGO(bgm);
}

bool Game::Start()
{
	StartMapIntro();
	return true;
}

void Game::Update()
{
	// ─── マップ紹介中：カメラが自動で巡回し終わるのを待つだけ ───
	// (巡回が終わるとGameCameraがOnMapIntroFinished()を呼び、Countdownへ移行する)
	if (m_gameState == EnGameState::MapIntro)
	{
		// セレクトボタンが押されたらマップ紹介を打ち切る(カメラはその場からプレイヤーへ復帰ブレンドを始める)
		if (!m_mapIntroSkipping && g_pad[0]->IsTrigger(enButtonSelect))
		{
			if (m_gameCamera) m_gameCamera->StopMapTour();
			m_mapIntroSkipping = true;
		}

		// スキップ操作後は、カメラがプレイヤーへの復帰ブレンドを終えるまでReady表示を待つ
		// (復帰中にReadyを出すと、カメラが動いている途中でカウントダウンが始まってしまうため)
		if (m_mapIntroSkipping)
		{
			if (m_gameCamera && m_gameCamera->IsReturningToPlayer())
			{
				return; // まだ復帰ブレンド中
			}

			m_mapIntroSkipping = false;
			OnMapIntroFinished();
		}
		return;
	}

	// ─── カウントダウン中 ───
	if (m_gameState == EnGameState::Countdown)
	{
		UpdateCountdown();
		return;
	}

	// ─── ポーズ中 ───
	if (m_gameState == EnGameState::Paused)
	{
		UpdatePause();
		return;
	}

	// ↓↓↓ ここから下は m_gameState == EnGameState::Playing のときだけ実行される ↓↓↓

	// セレクトボタンが押されたらポーズ開始(ゲームクリア処理中は受け付けない)
	if (!m_isGameCleared && g_pad[0]->IsTrigger(enButtonSelect))
	{
		EnterPause();
		return;
	}

	const char* jsonPath = "Assets/Data/stage_data.json";

	// ─── 指定フレーム数待ってから安全にロードする ───
	if (m_reloadWaitFrames > 0)
	{
		m_reloadWaitFrames--; // 毎フレーム1ずつ減らす
		if (m_reloadWaitFrames == 0)
		{
			try {
				LoadStageData(jsonPath);
			}
			catch (...) {
				// 万が一ファイルがロック中などで失敗したら、次のフレームで再挑戦
				m_reloadWaitFrames = 1;
			}
		}
		return; // ウエイト中は古いものが消えるのを待つため、これ以降の処理をスキップ
	}

	// ─── ファイルの更新検知(60フレームに1回だけ実行) ───
	m_fileCheckCounter--;
	if (m_fileCheckCounter <= 0)
	{
		m_fileCheckCounter = 60; // 次のチェックまで60フレーム(約1秒)待つ

		if (std::filesystem::exists(jsonPath))
		{
			auto currentWriteTime = std::filesystem::last_write_time(jsonPath);
			if (currentWriteTime != m_lastWriteTime)
			{
				ClearStageData();
				m_reloadWaitFrames = 10; // 10フレームの猶予を与える
				return;
			}
		}
	}

	// m_gameClear がまだ無い場合だけ処理する(二重生成防止の安全策)
	if (m_isGameCleared && m_gameClear == nullptr)
	{
		if (m_player) m_player->SetGameCleared(true);
		ClearStageData();

		m_gameClear = NewGO<GameClear>(0);
		m_gameClear->m_timeManager = m_timeManager;
		m_gameClear->m_scoreManager = m_scoreManager;
		m_gameClear->Init();
		m_gameClear->m_game = this;

		SetIsClear(false);
	}

	if (m_isFadeInFinished)
	{
		DeleteGO(this);
		return;
	}
}

void Game::StartMapIntro()
{
	m_gameState = EnGameState::MapIntro;

	// マップ紹介・カウントダウン中はプレイヤーの操作を受け付けないようにする
	if (m_player) m_player->SetInputLocked(true);

	std::vector<CameraTourPoint> tourPoints;

	// 1か所目：ステージ全体を見渡す引きのアングル
	tourPoints.push_back({
		Vector3(9000.0f, 4500.0f, -5500.0f),	// カメラの位置
		Vector3(0.0f, 0.0f, 0.0f),			// 注視点
		2.0f								// この地点での待機時間(秒)
		});

	// 2か所目：スター(ゴール)周辺を見せる
	if (m_star)
	{
		Vector3 starPos = m_star->m_position;
		tourPoints.push_back({
			starPos + Vector3(300.0f, 250.0f, -300.0f),
			starPos,
			2.0f
			});
	}

	// 3か所目：プレイヤーのスタート位置周辺
	if (m_player)
	{
		Vector3 startPos = m_player->m_position;
		tourPoints.push_back({
			startPos + Vector3(-350.0f, 250.0f, -350.0f),
			startPos,
			2.0f
			});
	}

	// 巡回地点が一つも作れなかった場合のフォールバック
	if (tourPoints.empty())
	{
		tourPoints.push_back({ Vector3(0.0f, 1200.0f, -1500.0f), Vector3(0.0f, 0.0f, 0.0f), 2.0f });
	}

	// 各地点間の移動にかける時間(秒)を指定してツアー開始
	m_gameCamera->StartMapTour(tourPoints, 1.5f, [this]() {
		OnMapIntroFinished();
		});
}

void Game::OnMapIntroFinished()
{
	// マップ紹介が終わったので、「Ready.」→「GO.」の表示へ移行する
	m_gameState = EnGameState::Countdown;
	m_countdownPhase = EnCountdownPhase::Ready;
	m_countdownTimer = READY_DISPLAY_SECONDS;
}

void Game::UpdateCountdown()
{
	float deltaTime = g_gameTime->GetFrameDeltaTime();
	m_countdownTimer -= deltaTime;

	if (m_countdownTimer <= 0.0f)
	{
		if (m_countdownPhase == EnCountdownPhase::Ready)
		{
			// 「Ready.」の表示が終わったので「GO.」へ切り替える
			m_countdownPhase = EnCountdownPhase::Go;
			m_countdownTimer = GO_DISPLAY_SECONDS;
		}
		else
		{
			// 「GO.」の表示が終わったので、実際にゲームを開始する
			StartGamePlay();
		}
	}
}

void Game::StartGamePlay()
{
	m_gameState = EnGameState::Playing;

	// プレイヤーの操作ロックを解除する
	if (m_player) m_player->SetInputLocked(false);

	// ★ ここで初めてタイマーをスタートさせる
	if (m_timeManager)
	{
		m_timeManager->StartTimer();
	}

	// ★「GO.」表示が終わったこのタイミングで、各種UI(スコア・タイマー・HP)を表示する
	if (m_timeManager)  m_timeManager->SetVisible(true);
	if (m_scoreManager) m_scoreManager->SetVisible(true);
	if (m_hpManager)    m_hpManager->SetVisible(true);
}

void Game::EnterPause()
{
	m_gameState = EnGameState::Paused;

	// ポーズを開くたびに選択項目を「もどる」にリセットしておく
	m_pauseSelect = EnPauseSelect::BackToGame;
	m_pauseStickNeutral = true;
	m_pauseResuming = false;
	m_pauseAnimTimer = 0.0f;	// ボタンのアニメーションも最初から

	// プレイヤーの操作を止める
	if (m_player) m_player->SetInputLocked(true);

	// タイマーを止める
	if (m_timeManager) m_timeManager->Stop();

	// エネミーの動きを止める
	for (auto* enemy : m_enemies)
	{
		if (enemy) enemy->SetInputLocked(true);
	}
}

void Game::ExitPause()
{
	m_gameState = EnGameState::Playing;

	// プレイヤーの操作を再開する
	if (m_player) m_player->SetInputLocked(false);

	// タイマーを再開する
	if (m_timeManager) m_timeManager->StartTimer();

	// エネミーの動きを再開する
	for (auto* enemy : m_enemies)
	{
		if (enemy) enemy->SetInputLocked(false);
	}
}

void Game::UpdatePause()
{
	// 選択中ボタンのアニメーション用タイマーを進めておく(ポーズ中は常に進行)
	m_pauseAnimTimer += g_gameTime->GetFrameDeltaTime();

	if (m_pauseResuming)
	{
		if (!g_pad[0]->IsPress(enButtonA))
		{
			m_pauseResuming = false;
			ExitPause();
		}
		return;
	}
	const float STICK_THRESHOLD = 0.5f;
	float stickY = g_pad[0]->GetLStickYF();

	if (m_pauseStickNeutral)
	{
		if (stickY > STICK_THRESHOLD || stickY < -STICK_THRESHOLD)
		{
			// 選択肢は2つだけなので、上下どちらに倒しても選択をトグルする
			m_pauseSelect = (m_pauseSelect == EnPauseSelect::BackToGame)
				? EnPauseSelect::BackToTitle
				: EnPauseSelect::BackToGame;

			m_pauseStickNeutral = false; // スティックを戻すまでは連続切り替えしない
		}
	}
	else if (stickY < STICK_THRESHOLD && stickY > -STICK_THRESHOLD)
	{
		// スティックが中央付近に戻ったら、次の入力を受け付けられるようにする
		m_pauseStickNeutral = true;
	}

	// ─── Aボタンで決定 ───
	if (g_pad[0]->IsTrigger(enButtonA))
	{
		if (m_pauseSelect == EnPauseSelect::BackToGame)
		{
			// 「もどる」選択：この場ではまだポーズを解除しない。
			// Aボタンが離されたのを確認してからExitPause()する(ジャンプ漏れ対策)
			m_pauseResuming = true;
		}
		else
		{
			// 「はじめから」選択時：ゲームループを維持するため、
			// 先にTitleを生成してからGame自身を破棄する
			NewGO<Title>(0, "title");
			DeleteGO(this);
		}
	}
}

void Game::UpdatePauseButtonVisual(SpriteRender& sprite, const Vector3& basePos, bool isSelected)
{
	if (isSelected)
	{
		// 選択中：sin波で拡大縮小させて「ふわふわ」動かし、色は本来の色(白=乗算なし)で明るく見せる
		const float scalePulse = 1.0f + sinf(m_pauseAnimTimer * 6.0f) * 0.06f;
		sprite.SetScale({ scalePulse, scalePulse, 1.0f });
		sprite.SetPosition(basePos);
		sprite.SetMulColor({ 1.0f, 1.0f, 1.0f, 1.0f });
	}
	else
	{
		// 非選択中：拡縮アニメーションはさせず、色を暗いグレーにして目立たなくする
		sprite.SetScale({ 1.0f, 1.0f, 1.0f });
		sprite.SetPosition(basePos);
		sprite.SetMulColor({ 0.45f, 0.45f, 0.45f, 1.0f });
	}

	sprite.Update();
}

void Game::Render(RenderContext& rc)
{
	if (m_gameState == EnGameState::Countdown)
	{
		// 現在のフェーズに応じて「Ready.」または「GO.」を画面中央に静止表示する
		SpriteRender& sprite = (m_countdownPhase == EnCountdownPhase::Ready) ? m_readySprite : m_goSprite;
		sprite.Update();
		sprite.Draw(rc);
	}
	else if (m_gameState == EnGameState::Paused)
	{
		// 背景
		m_pauseSprite.Update();
		m_pauseSprite.Draw(rc);

		// タイトルロゴ(常に静止表示)
		m_pauseTitleSprite.Update();
		m_pauseTitleSprite.Draw(rc);

		// 「もどる」「はじめから」を常に両方表示し、選択中の方だけ色とアニメーションで強調する
		UpdatePauseButtonVisual(m_backToGameSprite, m_backToGameBasePos, m_pauseSelect == EnPauseSelect::BackToGame);
		m_backToGameSprite.Draw(rc);

		UpdatePauseButtonVisual(m_backToTitleSprite, m_backToTitleBasePos, m_pauseSelect == EnPauseSelect::BackToTitle);
		m_backToTitleSprite.Draw(rc);
	}
}