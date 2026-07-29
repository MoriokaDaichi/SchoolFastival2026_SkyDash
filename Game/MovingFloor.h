#pragma once

class Player;

// 軸のタイプ定義
enum enMoveAxis {
	enMoveAxis_X,
	enMoveAxis_Y,
	enMoveAxis_Z,
};

class MovingFloor : public IGameObject
{
public:
	MovingFloor();
	~MovingFloor();
	bool Start() override;
	void Update() override;
	void Render(RenderContext& rc) override;
	/// <summary>
	/// 座標を設定。
	/// </summary>
	/// <param name="position">座標。</param>
	void SetPosition(const Vector3& position)
	{
		m_position = position;
	}

	// 軸を設定する関数を追加
	void SetMoveAxis(enMoveAxis axis) { m_moveAxis = axis; }

	// 移動範囲（LIMITED）を設定
	void SetLimit(float limit) { m_limit = limit; }
	// 移動速度（SPEED）を設定
	void SetSpeed(float speed) { m_speed = speed; }

public:
	Player* m_player = nullptr;
private:
	/// <summary>
	/// 移動処理。
	/// </summary>
	void Move();
	Vector3				m_position = Vector3::Zero;
	Vector3				m_firstPosition = Vector3::Zero;
	ModelRender			m_modelRender;
	
	PhysicsStaticObject		m_physicsStaticObject;			//静的物理オブジェクト。
	CollisionObject* m_collisionObject = nullptr;		//コリジョンオブジェクト。
	enum enMovingFloorState
	{
		enMovingFloorState_MovingRight,
		enMovingFloorState_MovingLeft
	};
	enMovingFloorState		m_MovingFloorState = enMovingFloorState_MovingRight;
	enMoveAxis m_moveAxis = enMoveAxis_X; // デフォルトはX
	float m_limit = 300.0f;
	float m_speed = 200.0f;
};