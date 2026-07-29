#include "stdafx.h"
#include "BackGround.h"

BackGround::BackGround()
{

}

BackGround::~BackGround()
{

}

bool BackGround::Start()
{
    m_modelRender.Init("Assets/modelData/mapData/map.tkm");

    //座標を設定
    m_modelRender.SetPosition({ 0.0f, 0.0f, 0.0f });

    m_modelRender.SetScale({ 1.0f, 1.0f, 1.0f });

    m_modelRender.Update();

    m_physicsStaticObject.CreateFromModel(m_modelRender.GetModel(), m_modelRender.GetModel().GetWorldMatrix());

    return true;
}

void BackGround::Render(RenderContext& rc)
{
	m_modelRender.Draw(rc);
}