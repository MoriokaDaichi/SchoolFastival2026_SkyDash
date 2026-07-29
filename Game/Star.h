#pragma once

class Player;
class ScoreManager;
class Game;

class Star : public IGameObject
{
public:
	Star();
	~Star();
	void Update() override;
	void Render(RenderContext& rc) override;

public:
	//回転処理。
	void Rotation();

	//メンバ変数
	ModelRender m_modelRender;	//モデルレンダ―
	Vector3 m_position;		//座標
	Quaternion m_rotation;	//クォータニオン。
	Player* m_player;		//プレイヤー。
	ScoreManager* m_scoreManager;  //スコア管理
	Game* m_game;
	bool m_isCollected = false;
};