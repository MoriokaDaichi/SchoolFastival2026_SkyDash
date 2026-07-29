#pragma once

class ScoreManager;
class Player;

class Coin : public IGameObject
{
public:
	Coin();
	~Coin();
	void Update() override;
	void Render(RenderContext& rc) override;

	void Init(Player* player, ScoreManager* scoreManager, const Vector3& pos);

public:
	//回転処理。
	void Rotation();
	//取得処理
	void Collect();

	//メンバ変数
	ModelRender m_modelRender;	//モデルレンダ―
	Vector3 m_position;		//座標
	Quaternion m_rotation;	//クォータニオン。
	Player* m_player;		//プレイヤー。
	ScoreManager* m_scoreManager;  //スコア管理
	bool m_isCollected = false;
};