#include "stdafx.h"
#include "MovingFloor.h"

#include "Player.h"

namespace
{
	Vector3	SCALE = Vector3(1.0f, 1.0, 1.0f);
	Vector3 COLLISION_HEIGHT = Vector3(0.0f, 0.0f, 0.0f);
	Vector3	COLLISION_SIZE = Vector3(500.0f, 100.0f, 500.0f);
}

MovingFloor::MovingFloor()
{

}

MovingFloor::~MovingFloor()
{

}

bool MovingFloor::Start()
{
	m_modelRender.Init("Assets/modelData/floor.tkm");
	m_modelRender.SetScale(SCALE);
	//m_modelRender.SetPosition(m_position);
	m_modelRender.Update();
	m_physicsStaticObject.CreateFromModel(m_modelRender.GetModel(), m_modelRender.GetModel().GetWorldMatrix());

	m_collisionObject = NewGO<CollisionObject>(0, "collisionObject");

	//コリジョンオブジェクトを。
	//動く床の上に設置する(キャラクターが上に乗ったら反応するようにしたいため)。
	m_collisionObject->CreateBox(
		m_position,
		Quaternion::Identity,
		COLLISION_SIZE
	);
	m_collisionObject->SetIsEnableAutoDelete(false);
	m_firstPosition = m_position;

	return true;
}

void MovingFloor::Update()
{
	if (m_player == nullptr)
	{
		m_player = FindGO<Player>("player");
		return;
	}


	Move();

	m_modelRender.Update();

	m_physicsStaticObject.SetPosition(m_position);
	m_collisionObject->SetPosition(m_position + COLLISION_HEIGHT);
}

void MovingFloor::Move()
{
    Vector3 moveSpeed = Vector3::Zero;
    float currentPos = 0.0f;
    float firstPos = 0.0f;

    // 現在の軸に応じた値を取得
    if (m_moveAxis == enMoveAxis_X) {
        currentPos = m_position.x;
        firstPos = m_firstPosition.x;
    }
    else if (m_moveAxis == enMoveAxis_Y) {
        currentPos = m_position.y;
        firstPos = m_firstPosition.y;
    }
    else if (m_moveAxis == enMoveAxis_Z) {
        currentPos = m_position.z;
        firstPos = m_firstPosition.z;
    }

    // 移動方向の決定（SPEEDの符号を反転させるロジックを共通化）
    float speedVal = (m_MovingFloorState == enMovingFloorState_MovingRight) ? -m_speed : m_speed;

    // 速度ベクトルに代入
    if (m_moveAxis == enMoveAxis_X) moveSpeed.x = speedVal;
    else if (m_moveAxis == enMoveAxis_Y) moveSpeed.y = speedVal;
    else if (m_moveAxis == enMoveAxis_Z) moveSpeed.z = speedVal;

    // 座標更新
    m_position += moveSpeed * g_gameTime->GetFrameDeltaTime();

    // 反転判定（汎用的な currentPos と firstPos を使用）
    if (m_MovingFloorState == enMovingFloorState_MovingRight) {
        if (firstPos - m_limit >= currentPos) {
            m_MovingFloorState = enMovingFloorState_MovingLeft;
        }
    }
    else {
        if (firstPos + m_limit <= currentPos) {
            m_MovingFloorState = enMovingFloorState_MovingRight;
        }
    }

    m_modelRender.SetPosition(m_position);

    // プレイヤーへの加算
    if (m_player != nullptr && m_collisionObject->IsHit(m_player->GetCharacterController())) {
        m_player->AddMoveSpeed(moveSpeed);
    }
}

void MovingFloor::Render(RenderContext& rc)
{
	m_modelRender.Draw(rc);
}