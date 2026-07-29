#pragma once
class BackGround : public IGameObject
{
public:
	BackGround();
	~BackGround();

	bool Start() override;
	void Render(RenderContext& rc);

private:
	ModelRender m_modelRender;
	PhysicsStaticObject m_physicsStaticObject;
};