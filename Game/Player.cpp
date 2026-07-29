#include "stdafx.h"
#include "Player.h"
#include <string> 
#include <algorithm>
#include "Block.h"
#include "Enemy.h"
#include "Game.h"
#include "GameOver.h"

using namespace std;

namespace {
	// 移動関連
	const float WALK_SPEED = 450.0f;
	const float DASH_SPEED = 900.0f;
	const float LONG_JUMP_SPEED = 1500.0f;
	const float MIN_INPUT_LENGTH = 0.01f;
	const float DASH_CANCEL_THRESHOLD = 100.0f; // この速度以下なら着地時にダッシュ解除
	const float STOP_THRESHOLD = 10.0f;         // 停止判定

	// ジャンプ・重力関連
	const float GRAVITY = -40.0f;
	const float GROUND_Y_SPEED = -10.0f;        // 接地を維持するための下方向への速度
	const float JUMP_POWER_1ST = 900.0f;
	const float JUMP_POWER_2ND = 1200.0f;
	const float JUMP_POWER_3RD = 1400.0f;
	const float LONG_JUMP_POWER_Y = 600.0f;

	// タイマー・猶予期間
	const float JUMP_BUFFER_TIME = 0.15f;       // 先行入力受付時間
	const float COMBO_JUMP_GRACE_TIME = 0.2f;   // 3段ジャンプのコンボ受付時間
	const float FRAME_RATE_SEC = 1.0f / 60.0f;

	// リスポーン・判定関連
	const float FALL_LIMIT_Y = -500.0f;         // 落下リスポーンの高さ
	const float RESPAWN_LEVEL_UP_Y = 1500.0f;   // リスポーン地点が切り替わる高さ

	// キャラコン・回転
	const float CHARACTER_RADIUS = 25.0f;
	const float CHARACTER_HEIGHT = 50.0f;
	const float ROTATION_SLERP_SPEED = 0.15f;	// 回転の滑らかさ
	const float INITIAL_ROTATION_Y = 90.0f;     // 初期向き

	//プレイヤーの体力
	const int HEALTH = 3;

	//エネミー踏みつけ・ノックバック
	const float ENEMY_STOMP_JUMP_POWER = 1000.0f; // エネミーを踏んだ時の跳ね上がり力
	const float KNOCKBACK_DURATION = 0.25f;       // ノックバックで操作不能になる時間
	const float INVINCIBLE_DURATION = 1.0f;      // 被弾後の無敵時間（秒）
}

Player::Player()
{

	//アニメーションクリップをロードする。
	animationClips[enAnimationClip_Idle].Load("Assets/animData/idle.tka");
	animationClips[enAnimationClip_Idle].SetLoopFlag(true);
	animationClips[enAnimationClip_Walk].Load("Assets/animData/walk.tka");
	animationClips[enAnimationClip_Walk].SetLoopFlag(true);
	animationClips[enAnimationClip_Jump].Load("Assets/animData/jump.tka");
	animationClips[enAnimationClip_Jump].SetLoopFlag(false);
	animationClips[enAnimationClip_Run].Load("Assets/animData/run.tka");
	animationClips[enAnimationClip_Run].SetLoopFlag(true);
	//ユニティちゃんのモデルを読み込む。
	m_modelRender.Init("Assets/modelData/unityChan.tkm", animationClips, enAnimationClip_Num, enModelUpAxisY);

	//キャラコンを初期化する。
	m_characterController.Init(CHARACTER_RADIUS, CHARACTER_HEIGHT, m_position);

	m_rotation.SetRotationDegY(INITIAL_ROTATION_Y);

	// リスポーン地点の設定
	m_respawnPoints[0] = { 0.0f, 0.0f, 0.0f };    // 1つ目のポイント
	m_respawnPoints[1] = { 5465.0f, 1550.0f, -2410.0f }; // 2つ目のポイント
	m_currentRespawnIndex = 0;

	//体力について初期設定
	m_health = HEALTH;

	// デバッグフォントの初期化
	m_debugFontRender.SetPosition({ -800.0f, 450.0f, 0.0f });
	m_debugFontRender.SetColor(g_vec4Black);
	m_debugFontRender.SetScale(0.7f);
}

Player::~Player()
{

}

//更新処理。
void Player::Update()
{
	if (m_isGameCleared)
	{
		m_modelRender.Update();   // 描画は維持するが、物理・移動・敵判定は一切しない
		return;
	}
	//移動処理。
	Move();

	//回転処理。
	Rotation();

	//ステート管理。
	ManageState();

	//アニメーションの再生。
	PlayAnimation();

	// マップ紹介・カウントダウン中などの操作ロック中は、ここで処理を止める。
	// (リスポーン判定・体力減少・ゲームオーバー判定は行わない。
	//  ただし上のMove()は実行済みなので、重力や接地判定は通常通り機能する)
	if (m_isInputLocked)
	{
		m_modelRender.Update();
		return;
	}

	// リスポーン地点の切り替えチェック
	// yが1500以上になったら2つ目のリスポーン地点を有効にする
	if (m_position.y >= RESPAWN_LEVEL_UP_Y) {
		m_currentRespawnIndex = 1;
	}

	//落下判定
	// yが-500以下になったらリスポーン
	if (m_position.y <= FALL_LIMIT_Y)
	{
		//体力を減らす
		m_health--;

		//体力があったらリスポーン
		if (m_health > 0)
		{
			Respawn();
		}
	}

	// ゲームオーバー判定
	if (m_health <= 0)
	{
		m_health = 0; // 表示がマイナスにならないよう補正

		//まだゲームオーバー画面を作っていない場合のみ、1回だけ生成する
		if (!m_isGameOverTriggered)
		{
			m_isGameOverTriggered = true;

			GameOver* gameOver = NewGO<GameOver>(0, "gameover");
			gameOver->m_game = m_game;
		}

		//ゲームオーバーになったら、このフレームの残りの処理（移動やエネミー判定）は一切せずに即リターン
		m_modelRender.Update(); // 最低限のモデル更新だけして抜ける
		return;
	}

	// 座標デバッグ表示の更新
	wchar_t buf[256];
	swprintf_s(buf, L"Player Pos: %.2f, %.2f, %.2f",
		m_position.x, m_position.y, m_position.z);
	m_debugPosText = buf;
	m_debugFontRender.SetText(m_debugPosText.c_str());

	//絵描きさんの更新処理。
	m_modelRender.Update();
}

void Player::Move()
{
	// 操作ロック中は、ジャンプの先行入力など「次フレームへ持ち越る入力」も
	// 念のためクリアしておく
	if (m_isInputLocked)
	{
		m_isJumpBuffered = false;
		m_jumpBufferTimer = 0.0f;
	}

	// 入力情報の取得
	Vector3 stickL;
	if (!m_isKnockback && !m_isInputLocked) {
		stickL.x = g_pad[0]->GetLStickXF();
		stickL.y = g_pad[0]->GetLStickYF();
	}
	else {
		stickL = Vector3::Zero; // ノックバック中・操作ロック中は入力をゼロにする
	}

	Vector3 forward = g_camera3D->GetForward();
	Vector3 right = g_camera3D->GetRight();
	forward.y = 0.0f;
	right.y = 0.0f;
	forward.Normalize();
	right.Normalize();

	// スティック入力方向の計算
	Vector3 inputDir = right * stickL.x + forward * stickL.y;
	float inputLength = inputDir.Length();

	if (inputLength > MIN_INPUT_LENGTH)
	{
		inputDir.Normalize();
		if (inputLength > 1.0f) inputLength = 1.0f;
	}

	//移動パラメータの設定
	float currentMaxSpeed = m_isDash ? DASH_SPEED : WALK_SPEED;

	// Bボタンでダッシュ切替（移動中のみ受付、操作ロック中は受け付けない）
	if (!m_isInputLocked && g_pad[0]->IsTrigger(enButtonB) && m_horizontalSpeed > STOP_THRESHOLD) {
		m_isDash = true;
	}

	// 先行入力の受付 (空中にいても A ボタンが押されたら記録する。操作ロック中は受け付けない)
	if (!m_isInputLocked && g_pad[0]->IsTrigger(enButtonA)) {
		m_isJumpBuffered = true;
		m_jumpBufferTimer = JUMP_BUFFER_TIME; //入力を保持
	}

	// 先行入力タイマーの更新
	if (m_jumpBufferTimer > 0.0f) {
		m_jumpBufferTimer -= FRAME_RATE_SEC;
		if (m_jumpBufferTimer <= 0.0f) {
			m_isJumpBuffered = false; // 時間切れで無効化
		}
	}

	// 地面判定とジャンプ・重力処理
	bool isOnGround = m_characterController.IsOnGround();

	if (isOnGround) {
		m_moveSpeed.y = GROUND_Y_SPEED;

		// 着地した瞬間のリセット処理
		if (!m_isPrevOnGround) {
			m_isLongJump = false;
			m_jumpTimer = COMBO_JUMP_GRACE_TIME; // 3段ジャンプの猶予

			// 着地時に速度が落ちていればダッシュ解除
			if (m_horizontalSpeed < DASH_CANCEL_THRESHOLD) {
				m_isDash = false;
			}
		}

		// ジャンプ猶予タイマー更新
		if (m_jumpTimer > 0.0f) {
			m_jumpTimer -= FRAME_RATE_SEC;
		}
		else {
			m_jumpCount = 0;
		}

		// Aボタンによるジャンプ分岐
		if (m_isJumpBuffered) {
			// --- 幅跳び (ダッシュ中かつBボタン押しっぱなし) ---
			if (m_isDash && g_pad[0]->IsPress(enButtonB)) {
				m_moveSpeed.y = LONG_JUMP_POWER_Y;
				m_isLongJump = true;
				m_jumpCount = 0;
			}
			else {
				// --- 通常3段ジャンプ ---
				m_isLongJump = false;
				m_jumpCount++;
				if (m_jumpCount == 1)      m_moveSpeed.y = JUMP_POWER_1ST;
				else if (m_jumpCount == 2) m_moveSpeed.y = JUMP_POWER_2ND;
				else { m_moveSpeed.y = JUMP_POWER_3RD; m_jumpCount = 0; }
			}
			m_jumpTimer = 0.0f;
		}
	}
	else {
		// 空中：重力の適用
		m_moveSpeed.y += GRAVITY; // 重力加算
	}

	// 水平速度の代入
	if (isOnGround) {
		// 接地中：スティック入力に従って速度を「直接代入」
		if (inputLength > MIN_INPUT_LENGTH) {
			m_moveDirection = inputDir;
			if (m_isLongJump)
			{
				m_horizontalSpeed = LONG_JUMP_SPEED;
			}
			else
			{
				m_horizontalSpeed = currentMaxSpeed * inputLength;
			}

		}
		else {
			m_horizontalSpeed = 0.0f;
			m_isDash = false; // 止まればダッシュ解除
		}
	}
	else {
		// 空中：接地中の速度（m_horizontalSpeed）をそのまま維持
		// 幅跳び中でなければ、空中でもある程度向きを変えられるようにする
		if (!m_isLongJump && inputLength > MIN_INPUT_LENGTH) {
			m_moveDirection = inputDir;

			float airControlSpeed = WALK_SPEED * inputLength;
			if (m_horizontalSpeed < airControlSpeed) {
				m_horizontalSpeed = airControlSpeed;
			}
		}
		// 幅跳び中は m_moveDirection も更新しない（一直線に飛ぶ）
	}

	m_isPrevOnGround = isOnGround;

	// 最終的な移動ベクトルの合成と適用
	Vector3 horizontalVelocity = m_moveDirection * m_horizontalSpeed;
	m_moveSpeed.x = horizontalVelocity.x;
	m_moveSpeed.z = horizontalVelocity.z;

	// 床などからの外部速度を合算
	m_moveSpeed += m_externalVelocity;

	// キャラクターコントローラー実行
	m_position = m_characterController.Execute(m_moveSpeed, g_gameTime->GetFrameDeltaTime());

	//ゲーム起動直後の判定をスキップ
	if (g_gameTime->GetFrameDeltaTime() < 0.0001f) {
		return;
	}

	// 無敵タイマーとノックバックタイマーの更新（ループの外で1回だけ行う）
	if (m_invincibleTimer > 0.0f) {
		m_invincibleTimer -= g_gameTime->GetFrameDeltaTime();
	}
	if (m_isKnockback) {
		m_knockbackTimer -= g_gameTime->GetFrameDeltaTime();
		if (m_knockbackTimer <= 0.0f) {
			m_isKnockback = false; // 操作不能解除
		}
	}

	if (m_health > 0)
	{
		// 登録されているすべての敵をループで走査
		for (auto it = m_enemies.begin(); it != m_enemies.end(); )
		{
			Enemy* enemy = *it;

			// すでに倒されて消去されている（nullptr）場合の安全対策
			if (enemy == nullptr) {
				it = m_enemies.erase(it);
				continue;
			}

			Vector3 enemyPos = enemy->GetPosition();

			// 1. 水平（XZ平面）の距離を計算
			Vector3 diffXZ = m_position - enemyPos;
			diffXZ.y = 0.0f;
			float distanceXZ = diffXZ.Length();

			// 2. 高さ（Y軸）の距離を計算
			float distanceY = m_position.y - enemyPos.y;

			float hitDistanceXZ = CHARACTER_RADIUS * 3.5f;
			float hitDistanceY = CHARACTER_HEIGHT;

			// 水平方向および縦方向で接触しているか
			if (distanceXZ < hitDistanceXZ && fabsf(distanceY) < hitDistanceY)
			{
				// 【条件A】上から踏みつけたか判定
				if (distanceY > CHARACTER_HEIGHT * 0.3f)
				{
					// ポンっと上に打ち上げる
					m_moveSpeed.y = ENEMY_STOMP_JUMP_POWER;
					m_isLongJump = false;
					m_jumpCount = 0; // ジャンプコンボをリセット

					enemy->OnStomped();

					if (std::find(m_enemies.begin(), m_enemies.end(), enemy) == m_enemies.end())
					{
						it = m_enemies.begin();
						continue;
					}
				}
				// 【条件B】横からの衝突（ダメージ＆両者ノックバック）
				else if (m_invincibleTimer <= 0.0f)
				{
					m_health--;
					m_invincibleTimer = INVINCIBLE_DURATION; // 無敵時間付与

					Vector3 playerKnockbackDir = diffXZ;
					if (playerKnockbackDir.LengthSq() < FLT_EPSILON) {
						playerKnockbackDir = Vector3::Front;
					}
					playerKnockbackDir.Normalize();

					float commonForce = 600.0f;       // 横方向の吹っ飛ぶ力
					float commonUpPower = 350.0f;     // 縦方向の跳ね上がり力

					// プレイヤーのノックバック
					ApplyKnockback(playerKnockbackDir, commonForce, commonUpPower);

					// 衝突したそのエネミーをノックバック
					Vector3 enemyKnockbackDir = playerKnockbackDir * -1.0f;
					enemy->ApplyKnockback(enemyKnockbackDir, commonForce, commonUpPower);
				}
			}

			// イテレータを進める
			++it;
		}
	}

	// 頭上の天井にぶつかったオブジェクトがあるか確認
	const btCollisionObject* ceilingObj = m_characterController.GetCeilingHitObject();

	if (ceilingObj != m_prevCeilingObject)
	{
		m_prevCeilingObject = ceilingObj;

		if (ceilingObj &&
			ceilingObj->getUserIndex() == enCollisionAttr_Block)
		{
			if (void* userPtr = ceilingObj->getUserPointer())
			{
				static_cast<Block*>(userPtr)->OnHitFromBelow();
			}
		}
	}

	// 接地判定によるY速度リセット
	if (m_characterController.IsOnGround())
	{
		m_moveSpeed.y = 0.0f;
	}

	// 使用した外部速度をクリア
	m_externalVelocity = Vector3::Zero;

	//モデルの座標更新
	m_modelRender.SetPosition(m_position);
}

void Player::AddHealth(int amount)
{
	m_health += amount;
	if (m_health > MAX_HEALTH) m_health = MAX_HEALTH;
}

void Player::UnregisterEnemy(Enemy* enemy)
{
	// 消滅した敵への生ポインタを安全に取り除く(ダングリングポインタ対策)
	m_enemies.erase(std::remove(m_enemies.begin(), m_enemies.end(), enemy), m_enemies.end());
}

void Player::ApplyKnockback(const Vector3& direction, float force, float upPower)
{
	m_isKnockback = true;
	m_knockbackTimer = KNOCKBACK_DURATION;

	// 水平方向の吹き飛び速度
	m_moveDirection = direction;
	m_horizontalSpeed = force;

	// 縦方向の跳ね上がり
	m_moveSpeed.y = upPower;

	//キャラコンの実行
	m_position = m_characterController.Execute(m_moveSpeed, g_gameTime->GetFrameDeltaTime());
}

void Player::Rotation()
{

	// スティック入力がある時だけ目標の向きを更新
	if (m_horizontalSpeed > MIN_INPUT_LENGTH)
	{
		// 行きたい方向から目標となるクォータニオンを作成
		m_targetRotation.SetRotationYFromDirectionXZ(m_moveDirection);

		// 現在の回転から目標の回転へじわじわ近づける（線形補間）
		m_rotation.Slerp(ROTATION_SLERP_SPEED, m_rotation, m_targetRotation);
	}
	m_modelRender.SetRotation(m_rotation);

}

void Player::Respawn()
{
	// 現在選択されているリスポーン地点に座標をセット
	m_position = m_respawnPoints[m_currentRespawnIndex];

	// キャラクターコントローラーに新しい座標を反映させる
	m_characterController.SetPosition(m_position);

	// 落下中の速度をリセット
	m_moveSpeed = Vector3::Zero;
	m_horizontalSpeed = 0.0f;

	// モデルの座標更新
	m_modelRender.SetPosition(m_position);
	m_modelRender.Update();
}

//ステート管理。
void Player::ManageState()
{
	//地面に付いていなかったら。
	if (m_characterController.IsOnGround() == false)
	{
		//ステートを1(ジャンプ中)にする。
		m_playerState = 1;
		//ここでManageStateの処理を終わらせる。
		return;
	}

	//地面に付いていたら。
	// 実際のスピードで判定
	if (m_horizontalSpeed > STOP_THRESHOLD)
	{
		if (m_isDash)
		{
			m_playerState = 3;
		}
		else
		{
			//ステートを2(歩き)にする。
			m_playerState = 2;
		}
	}
	//xとzの移動速度が無かったら(スティックの入力が無かったら)。
	else
	{
		//ステートを0(待機)にする。
		m_playerState = 0;
	}
}

//アニメーションの再生。
void Player::PlayAnimation()
{
	//switch文。
	switch (m_playerState) {
		//プレイヤーステートが0(待機)だったら。
	case 0:
		//待機アニメーションを再生する。
		m_modelRender.PlayAnimation(enAnimationClip_Idle);
		break;
		//プレイヤーステートが1(ジャンプ中)だったら。
	case 1:
		//ジャンプアニメーションを再生する。
		m_modelRender.PlayAnimation(enAnimationClip_Jump);
		break;
		//プレイヤーステートが2(歩き)だったら。
	case 2:
		//歩きアニメーションを再生する。
		m_modelRender.PlayAnimation(enAnimationClip_Walk);
		break;
	case 3:
		//ダッシュ用アニメーション
		m_modelRender.PlayAnimation(enAnimationClip_Run);
		break;
	}
}

//描画処理。
void Player::Render(RenderContext& rc)
{
	//ユニティちゃんを描画する。
	m_modelRender.Draw(rc);

	// デバッグ座標を描画する
	//m_debugFontRender.Draw(rc);
}