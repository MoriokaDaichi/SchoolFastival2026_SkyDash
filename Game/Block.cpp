#include "stdafx.h"
#include "Block.h"
#include "Player.h"
#include "ScoreManager.h"

Block::Block() {}
Block::~Block()
{
    // 削除時に剛体を解放する
    m_physicsObject.Release();
}

bool Block::Start()
{
    return true;
}

void Block::Update()
{
    // ブロック自体の更新
    m_modelRender.Update();
}

void Block::Render(RenderContext& rc)
{
    // ブロックの描画
    m_modelRender.Draw(rc);
}

void Block::InitCommon(const char* modelPath, const Vector3& pos)
{
    m_position = pos;

    // モデルの初期化
    m_modelRender.Init(modelPath);
    m_modelRender.SetPosition(m_position);

    // 物理の初期化
    Matrix mScale, mRot, mTrans;
    mScale.MakeScaling(Vector3::One);
    mRot.MakeRotationFromQuaternion(Quaternion::Identity);
    mTrans.MakeTranslation(m_position);

    Matrix worldMatrix = mScale * mRot * mTrans;
    m_physicsObject.CreateFromModel(m_modelRender.GetModel(), worldMatrix);

    btCollisionObject* btObj = m_physicsObject.GetbtCollisionObject();
    if (btObj != nullptr) {
        btObj->setUserIndex(enCollisionAttr_Block);
        btObj->setUserPointer(this);
    }
}