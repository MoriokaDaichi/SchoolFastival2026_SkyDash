#pragma once
#include "SimpleCollisionCamera.h"
#include <vector>
#include <functional>

class Player;

// マップ紹介ツアーの１地点を表す構造体
struct CameraTourPoint
{
	Vector3 eye;      // カメラの位置
	Vector3 target;   // 注視点
	float holdTime;   // この地点で待機する時間(秒)
};

class GameCamera : public IGameObject
{
public:
	GameCamera();
	~GameCamera();
	bool Start() override;
	void Update() override;
	//メンバ変数

public:
	Player* m_player;	 //プレイヤー

	// マップ紹介用のカメラツアーを開始する
	// points     : 巡回する地点のリスト(最低1つ)
	// blendTime  : 各地点間の移動にかける時間(秒)
	// onFinished : 全地点を巡り終えたときに呼ばれるコールバック
	void StartMapTour(const std::vector<CameraTourPoint>& points, float blendTime, std::function<void()> onFinished);

	// マップ紹介ツアーを途中で打ち切り、その場からプレイヤー追従へ滑らかに戻す
	// (完了コールバックは呼ばない。呼び出し元で既に完了処理を行っている前提)
	void StopMapTour();

	// 現在マップ紹介ツアー中かどうか
	bool IsTouring() const { return m_cameraMode == enCameraMode::Tour; }

	// 現在「ツアー終了→プレイヤー追従」への復帰ブレンド中かどうか
	// (ツアーのスキップ時、このブレンドが終わるまでCountdown表示を待たせるために使う)
	bool IsReturningToPlayer() const { return m_cameraMode == enCameraMode::ReturnToPlayer; }

private:
	enum class enCameraMode
	{
		Follow,			// 通常のプレイヤー追従モード
		Tour,			// マップ紹介の自動移動モード
		ReturnToPlayer,	// ツアー終了後、プレイヤー追従位置へ滑らかに戻っている最中
	};

	void UpdateMapTour();
	void UpdateReturnToPlayer();	// ツアー終了後、プレイヤー追従へ滑らかにブレンドする処理

	// 通常追従時の理想の注視点(target)を計算する(スティック入力の反映は含まない)
	Vector3 CalcFollowTarget();

private:
	float m_targetY = 0.0f;
	bool m_isFirstUpdate = true;
	Vector3 m_toCameraPos = Vector3::One;  //注視点から視点に向かうベクトル
	SimpleCollisionCamera m_collisionCamera;	//当たり判定付きカメラ。

	// ─── マップ紹介ツアー用 ───
	enCameraMode m_cameraMode = enCameraMode::Follow;
	std::vector<CameraTourPoint> m_tourPoints;
	int m_tourIndex = 0;
	float m_tourBlendTime = 1.0f;
	float m_tourElapsed = 0.0f;		// 現在の区間(移動 or 待機)に入ってからの経過時間
	bool m_tourIsBlending = true;		// true:地点間を移動中 / false:地点で待機中
	Vector3 m_tourStartEye = Vector3(0.0f, 0.0f, 0.0f);
	Vector3 m_tourStartTarget = Vector3(0.0f, 0.0f, 0.0f);
	std::function<void()> m_tourOnFinished;

	// ─── ツアー終了→プレイヤー追従への復帰ブレンド用 ───
	float m_returnBlendElapsed = 0.0f;		// 復帰ブレンド開始からの経過時間
	float m_returnBlendTime = 1.5f;		// 復帰ブレンドにかける時間(秒)。ツアーの移動時間と揃えています
	Vector3 m_returnStartEye = Vector3(0.0f, 0.0f, 0.0f);		// 復帰ブレンド開始時のカメラ座標(ツアー最終地点)
	Vector3 m_returnStartTarget = Vector3(0.0f, 0.0f, 0.0f);	// 復帰ブレンド開始時の注視点(ツアー最終地点)
};