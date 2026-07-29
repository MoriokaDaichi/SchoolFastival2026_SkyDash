#pragma once
#include <vector>
#include <functional>
class ScoreManager;
class Enemy :public IGameObject
{
public:
	Enemy();
	virtual ~Enemy();
	virtual void Update();
	virtual void Render(RenderContext& rc);

	// 自分が消滅(DeleteGO)する直前に呼ばれるコールバックを登録する
	// Game側やPlayer側が持っている、このEnemyへの生ポインタを
	// リストから取り除いてもらうために使う(ダングリングポインタ防止)
	void SetOnDestroyed(const std::function<void(Enemy*)>& callback) {
		m_onDestroyed = callback;
	}

	// 外から出現位置を設定できるようにする関数
	void SetPosition(const Vector3& pos) {
		m_position = pos;
		// キャラクターコントローラーに新しい座標を即座に反映させる
		m_characterController.SetPosition(m_position);
		// モデルの座標も合わせておく
		m_modelRender.SetPosition(m_position);
	}

	// 巡回ルートを外部から設定するための関数
	void SetPatrolPoints(const std::vector<Vector3>& points) {
		m_patrolPoints = points;
		m_currentPointIndex = 0;
	}

	// ゲッターの追加
	const Vector3& GetPosition() const { return m_position; }

	// プレイヤーから呼ばれる関数
	virtual void OnStomped();
	void ApplyKnockback(const Vector3& direction, float force, float upPower);

	int GetHp() const { return m_hp; }

	// マップ紹介・ポーズ中など、移動を止めたい時に使うフラグ
	void SetInputLocked(bool locked) { m_isInputLocked = locked; }

	ScoreManager* m_scoreManager;   //スコアマネージャー
private:
	void Move();     // 移動処理用メソッド
	void Rotation(); // 回転処理用メソッド

protected:
	ModelRender m_modelRender;						// モデルレンダラー
	AnimationClip m_animationClip;					// アニメーションクリップ
	Vector3         m_position = Vector3::Zero;    // 座標
	Quaternion      m_rotation = g_quatIdentity;  // 回転
	CharacterController m_characterController;  //キャラクターコントローラー
	std::vector<Vector3> m_patrolPoints; // 巡回する座標のリスト
	int m_currentPointIndex = 0;         // 現在目指しているポイントの番号
	float m_horizontalSpeed = 0.0f;      // 現在の水平速度
	Vector3 m_moveDirection = Vector3::Zero; // 移動方向
	Vector3 m_moveSpeed = Vector3::Zero;     // 最終的な移動速度（Y軸含む）

	Quaternion m_targetRotation;         // 目標の回転
	bool m_isKnockback = false;
	float m_knockbackTimer = 0.0f;
	int m_hp = 1; // デフォルトの耐久度
	bool m_canKnockback = true;

	bool m_isInputLocked = false; // 移動処理を止めるためのフラグ

	std::function<void(Enemy*)> m_onDestroyed; // 消滅時に外部へ通知するコールバック
};