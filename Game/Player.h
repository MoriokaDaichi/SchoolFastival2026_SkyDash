#pragma once
#include <string>
#include <vector>

class Game;

//プレイヤークラス。
class Player : public IGameObject
{
public:
	Player();
	~Player();
	//更新処理。
	void Update() override;
	//描画処理。
	void Render(RenderContext& rc) override;
	//移動処理。
	void Move();
	//回転処理。
	void Rotation();
	//ステート管理。
	void ManageState();
	//アニメーションの再生。
	void PlayAnimation();
	// リスポーン処理
	void Respawn();
	/// <summary>
	/// 移動速度を加算。
	/// </summary>
	/// <param name="addMoveSpeed">加算する移動速度。</param>
	void AddMoveSpeed(const Vector3& speed) {
		m_externalVelocity += speed;
	}
	/// <summary>
	/// キャラクターコントローラーを取得。
	/// </summary>
	/// <returns>キャラクターコントローラー。</returns>
	CharacterController& GetCharacterController()
	{
		return m_characterController;
	}

	// GameクラスからEnemyの参照を渡してもらうための関数
	void RegisterEnemy(class Enemy* enemy) { m_enemies.push_back(enemy); }

	// 敵が消滅する際にGame側から呼んでもらい、ダングリングポインタを除去する
	void UnregisterEnemy(class Enemy* enemy);

	// 外部からノックバックを受ける関数
	// Player.h の修正
	void ApplyKnockback(const Vector3& direction, float force, float upPower);

	//登録されている敵リストをクリアする関数
	void ClearRegisteredEnemies() {
		m_enemies.clear();
	}

	int GetHealth() const { return m_health; }

	// 体力を回復させる(HP UI表示の上限であるMAX_HEALTHを超えないようにクランプする)
	void AddHealth(int amount);

	static const int MAX_HEALTH = 5; // HpManagerの表示上限(HP0.dds～HP5.dds)に合わせた最大値

	//メンバ変数。
	ModelRender m_modelRender;	//モデルレンダ―。
	Vector3 m_position;			//座標。
	enum EnAnimationClip {		//アニメーション。
		enAnimationClip_Idle,
		enAnimationClip_Walk,
		enAnimationClip_Jump,
		enAnimationClip_Run,
		enAnimationClip_Num,
	};

	enum EnJumpStep {
		enJumpStep_None,   // 地上
		enJumpStep_1st,    // 1段階目
		enJumpStep_2nd,    // 2段階目
		enJumpStep_3rd     // 3段階目
	};

	Game* m_game = nullptr;
	AnimationClip animationClips[enAnimationClip_Num];		//アニメーションクリップ。
	CharacterController m_characterController;  //キャラクターコントローラー。
	Vector3 m_moveSpeed;		//移動速度。
	Quaternion m_rotation;  //クォータニオン。
	int m_playerState = 0;	//プレイヤーのステート(状態)を表す変数。
	float m_horizontalSpeed = 0.0f;     // 現在の水平移動速度
	Vector3 m_moveDirection = g_vec3Zero; // 移動方向のベクトル
	Quaternion m_targetRotation = g_quatIdentity; // 目標とする回転
	bool m_isDash = false; // ダッシュ中
	int m_jumpCount = 0;        // 現在何段目のジャンプか (0~2)
	float m_jumpTimer = 0.0f;   // 着地後の猶予時間タイマー
	bool m_isPrevOnGround = true; // 前フレームで接地していたか
	bool m_isLongJump = false; // 幅跳び中フラグ
	bool m_isJumpBuffered = false; //ジャンプ先行入力フラグ
	float m_jumpBufferTimer = 0.0f;  //ジャンプ先行入力有効時間
	FontRender m_debugFontRender; // デバッグ用フォント描画クラス
	std::wstring m_debugPosText;       // 表示する座標テキスト
	Vector3 m_respawnPoints[2]; // リスポーン地点の配列
	int m_currentRespawnIndex = 0; // 現在のリスポーン地点の番号（0か1）
	Vector3 m_externalVelocity = Vector3::Zero; // 外部からの加算速度用
	int m_health;  //プレイヤーの体力
	std::vector<class Enemy*> m_enemies; // エネミーの参照

	// ノックバック・無敵関連の変数
	bool m_isKnockback = false;     // ノックバック中か
	float m_knockbackTimer = 0.0f;  // ノックバック持続タイマー
	float m_invincibleTimer = 0.0f; // 被弾後の無敵時間タイマー
	bool m_isGameOverTriggered = false;
	const btCollisionObject* m_prevCeilingObject = nullptr;
	bool m_isGameCleared = false;
	void SetGameCleared(bool cleared) { m_isGameCleared = cleared; }

	// マップ紹介・カウントダウン中など、操作を受け付けたくない時に使うフラグ
	bool m_isInputLocked = false;
	void SetInputLocked(bool locked) { m_isInputLocked = locked; }
};