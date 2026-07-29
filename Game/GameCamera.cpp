#include "stdafx.h"
#include "GameCamera.h"
#include "Player.h"

GameCamera::GameCamera()
{

}

GameCamera::~GameCamera()
{

}

bool GameCamera::Start()
{
	//注視点から視点のベクトルを設定
	m_toCameraPos.Set(-400.0f, 200.0f, 0.0f);

	// 当たり判定カメラの初期化
	m_collisionCamera.Init(
		*g_camera3D,
		5.0f // コリジョン半径
	);

	g_camera3D->SetFar(30000.0f);
	g_camera3D->SetNear(5.0f);
	return true;
}

Vector3 GameCamera::CalcFollowTarget()
{
	// プレイヤー追従時の注視点(target)を、各種NaNガードを行いながら計算する。
	// (スティック入力によるカメラ回転は含まない。これはUpdate()側でm_toCameraPosに対して行う)
	auto is_nan_vec = [](const Vector3& v) {
		return std::isnan(v.x) || std::isnan(v.y) || std::isnan(v.z);
		};

	Vector3 playerPos = m_player ? m_player->m_position : Vector3(0.0f, 0.0f, 0.0f);
	if (is_nan_vec(playerPos)) {
		playerPos = Vector3(0.0f, 0.0f, 0.0f); // プレイヤーがバグっていてもカメラは(0,0,0)を見る
	}

	// 補間用Y座標の初期化・NaNチェック
	float idealY = playerPos.y + 80.0f;
	if (m_isFirstUpdate || std::isnan(m_targetY)) {
		m_targetY = idealY;
		m_isFirstUpdate = false;
	}
	else {
		m_targetY += (idealY - m_targetY) * 0.1f;
	}

	Vector3 target = playerPos;
	target.y = m_targetY; // 補間したY座標を上書き

	// g_camera3D->GetForward() から NaN が流れてくるのを絶対に防ぐ
	Vector3 forward = g_camera3D->GetForward();
	if (is_nan_vec(forward) || forward.LengthSq() < FLT_EPSILON) {
		forward = Vector3::AxisZ; // NaNの時は強制的にZ方向（前方）にする
	}
	target += forward * 20.0f;

	return target;
}

void GameCamera::Update()
{
	// ─── マップ紹介ツアー中は専用の処理を行い、通常の追従処理はしない ───
	if (m_cameraMode == enCameraMode::Tour)
	{
		UpdateMapTour();
		return;
	}

	// ─── ツアー終了後、プレイヤー追従位置へ滑らかに戻っている最中 ───
	if (m_cameraMode == enCameraMode::ReturnToPlayer)
	{
		UpdateReturnToPlayer();
		return;
	}

	if (m_player == nullptr) return;   // ガード追加

	auto is_nan_vec = [](const Vector3& v) {
		return std::isnan(v.x) || std::isnan(v.y) || std::isnan(v.z);
		};

	// カメラの相対座標が NaN の場合は強制リセット
	if (is_nan_vec(m_toCameraPos) || m_toCameraPos.LengthSq() < FLT_EPSILON) {
		m_toCameraPos.Set(-350.0f, 175.0f, 0.0f);
	}

	Vector3 target = CalcFollowTarget();

	Vector3 toCameraPosOld = m_toCameraPos;

	// スティック入力による回転処理
	float x = g_pad[0]->GetRStickXF();
	float y = g_pad[0]->GetRStickYF();

	// 入力値自体が NaN になるのを防ぐガード
	if (std::isnan(x)) x = 0.0f;
	if (std::isnan(y)) y = 0.0f;

	Quaternion qRot;
	qRot.SetRotationDeg(Vector3::AxisY, 2.0f * x);
	qRot.Apply(m_toCameraPos);
	Vector3 axisX;
	axisX.Cross(Vector3::AxisY, m_toCameraPos);
	axisX.Normalize();
	qRot.SetRotationDeg(axisX, 2.0f * y);
	qRot.Apply(m_toCameraPos);

	// 回転制限のチェック
	Vector3 toPosDir = m_toCameraPos;
	toPosDir.Normalize();
	if (toPosDir.y < -0.2f || toPosDir.y > 0.8f) {
		m_toCameraPos = toCameraPosOld;
	}

	// 理想的なカメラ座標
	Vector3 pos = target + m_toCameraPos;

	// バネなし・当たり判定ありの更新を実行
	m_collisionCamera.Update(target, pos);
}

void GameCamera::StartMapTour(const std::vector<CameraTourPoint>& points, float blendTime, std::function<void()> onFinished)
{
	if (points.empty())
	{
		// 巡回地点が無ければ即終了
		if (onFinished) onFinished();
		return;
	}

	m_tourPoints = points;
	m_tourBlendTime = blendTime;
	m_tourOnFinished = onFinished;
	m_tourIndex = 0;
	m_tourElapsed = 0.0f;
	m_tourIsBlending = true;
	m_cameraMode = enCameraMode::Tour;

	// 開始区間は「1点目 → 1点目」にしておくことで、変な位置から
	// カメラがジャンプしてくるのを防ぐ(このフレームで一瞬で1点目に構える)
	m_tourStartEye = points[0].eye;
	m_tourStartTarget = points[0].target;
}

void GameCamera::UpdateMapTour()
{
	if (m_tourIndex >= (int)m_tourPoints.size())
	{
		// 全地点を巡り終えても、ここで即座に追従モードへ戻すと視点が一瞬で
		// ジャンプしてしまうため、いったん「復帰ブレンド」状態を経由して
		// ツアー最終地点からプレイヤー追従位置へ滑らかに移動させる。
		m_isFirstUpdate = true; // Y座標の補間をリセットし、復帰時のガタつきを防ぐ

		const CameraTourPoint& lastPoint = m_tourPoints.back();
		m_returnStartEye = lastPoint.eye;
		m_returnStartTarget = lastPoint.target;
		m_returnBlendElapsed = 0.0f;
		m_cameraMode = enCameraMode::ReturnToPlayer;

		if (m_tourOnFinished)
		{
			auto callback = m_tourOnFinished;
			m_tourOnFinished = nullptr;
			callback();
		}
		return;
	}

	const CameraTourPoint& point = m_tourPoints[m_tourIndex];
	float deltaTime = g_gameTime->GetFrameDeltaTime();
	m_tourElapsed += deltaTime;

	if (m_tourIsBlending)
	{
		// 区間内の移動の進行度(0.0〜1.0)
		float t = (m_tourBlendTime <= 0.0f) ? 1.0f : (m_tourElapsed / m_tourBlendTime);
		if (t > 1.0f) t = 1.0f;

		// スムーズステップでイーズイン・イーズアウトさせる(滑らかな動き)
		float easedT = t * t * (3.0f - 2.0f * t);

		Vector3 eye = m_tourStartEye + (point.eye - m_tourStartEye) * easedT;
		Vector3 target = m_tourStartTarget + (point.target - m_tourStartTarget) * easedT;

		m_collisionCamera.Update(target, eye);

		if (t >= 1.0f)
		{
			m_tourIsBlending = false;
			m_tourElapsed = 0.0f;
		}
	}
	else
	{
		// この地点で静止して見せている間
		m_collisionCamera.Update(point.target, point.eye);

		if (m_tourElapsed >= point.holdTime)
		{
			m_tourStartEye = point.eye;
			m_tourStartTarget = point.target;

			m_tourIndex++;
			m_tourElapsed = 0.0f;
			m_tourIsBlending = true;
		}
	}
}

void GameCamera::StopMapTour()
{
	if (m_cameraMode != enCameraMode::Tour) return;	// ツアー中でなければ何もしない

	// 途中終了時は完了コールバックを呼ばない
	// (呼び出し元がこの直後に自分で完了処理=OnMapIntroFinished()相当を行う想定のため、
	//  ここで呼んでしまうと二重に呼ばれてしまう)
	m_tourOnFinished = nullptr;

	// ─── 「今まさに巡回中だったカメラ位置」を、UpdateMapTour()と同じ補間式で再計算する ───
	// (m_collisionCamera側から現在位置を取得するgetterが無いため、
	//  直前フレームまで使っていたパラメータから同じ計算をやり直して求める)
	Vector3 currentEye = m_tourStartEye;
	Vector3 currentTarget = m_tourStartTarget;

	if (m_tourIndex < (int)m_tourPoints.size())
	{
		const CameraTourPoint& point = m_tourPoints[m_tourIndex];

		if (m_tourIsBlending)
		{
			float t = (m_tourBlendTime <= 0.0f) ? 1.0f : (m_tourElapsed / m_tourBlendTime);
			if (t > 1.0f) t = 1.0f;
			float easedT = t * t * (3.0f - 2.0f * t);

			currentEye = m_tourStartEye + (point.eye - m_tourStartEye) * easedT;
			currentTarget = m_tourStartTarget + (point.target - m_tourStartTarget) * easedT;
		}
		else
		{
			// この地点で待機中だった場合はその地点の座標をそのまま使う
			currentEye = point.eye;
			currentTarget = point.target;
		}
	}

	// ツアー終了時(UpdateMapTourの正常終了パス)と同様に、復帰ブレンド状態へ移行する
	m_isFirstUpdate = true; // Y座標補間のリセット(復帰時のガタつき防止)

	m_returnStartEye = currentEye;
	m_returnStartTarget = currentTarget;
	m_returnBlendElapsed = 0.0f;
	m_cameraMode = enCameraMode::ReturnToPlayer;
}

void GameCamera::UpdateReturnToPlayer()
{
	if (m_player == nullptr)
	{
		// プレイヤーが居ない場合は追従計算ができないので、通常モードへ切り替えるだけにする
		m_cameraMode = enCameraMode::Follow;
		return;
	}

	float deltaTime = g_gameTime->GetFrameDeltaTime();
	m_returnBlendElapsed += deltaTime;

	// 追従時の理想の注視点・カメラ座標を計算する
	// (ブレンド中はスティック入力を反映せず、素直な追従位置のみを目標にする)
	Vector3 idealTarget = CalcFollowTarget();
	Vector3 idealPos = idealTarget + m_toCameraPos;

	float t = (m_returnBlendTime <= 0.0f) ? 1.0f : (m_returnBlendElapsed / m_returnBlendTime);
	if (t > 1.0f) t = 1.0f;

	// スムーズステップでイーズイン・イーズアウトさせる(マップツアーと同じ演出)
	float easedT = t * t * (3.0f - 2.0f * t);

	Vector3 blendedEye = m_returnStartEye + (idealPos - m_returnStartEye) * easedT;
	Vector3 blendedTarget = m_returnStartTarget + (idealTarget - m_returnStartTarget) * easedT;

	m_collisionCamera.Update(blendedTarget, blendedEye);

	if (t >= 1.0f)
	{
		// ブレンド完了。通常のプレイヤー追従モードへ切り替える
		m_cameraMode = enCameraMode::Follow;
	}
}