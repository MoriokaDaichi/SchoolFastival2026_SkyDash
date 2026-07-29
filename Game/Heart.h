#pragma once

class Player;

class Heart :public IGameObject
{
public:
	Heart();
	~Heart();
	void Update() override;
	void Render(RenderContext& rc) override;

	void Init(Player* player, const Vector3& pos);
	void SetOnCollected(std::function<void()> callback) { m_onCollected = callback; }

public:
	//回転処理。
	void Rotation();
	//取得処理
	void Collect();

	//メンバ変数
	ModelRender m_modelRender;	//モデルレンダ―
	Vector3 m_position;		//座標
	Quaternion m_rotation;	//クォータニオン
	Player* m_player = nullptr;
	bool m_isCollected = false;
private:
	std::function<void()> m_onCollected;
};

