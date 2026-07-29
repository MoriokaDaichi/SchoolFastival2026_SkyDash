/*!
* @brief	キャラクタのコリジョンコントロール。
*/

#include "k2EngineLowPreCompile.h"
#include "CharacterController.h"

namespace nsK2EngineLow {
	namespace {
		void Vector3CopyFrom(Vector3& vDst, btVector3& vSrc)
		{
			vDst.x = vSrc.x();
			vDst.y = vSrc.y();
			vDst.z = vSrc.z();
		}
		//衝突したときに呼ばれる関数オブジェクト(地面用)
		struct SweepResultGround : public btCollisionWorld::ConvexResultCallback
		{
			bool isHit = false;									//衝突フラグ。
			Vector3 hitPos = Vector3(0.0f, -FLT_MAX, 0.0f);		//衝突点。
			Vector3 startPos;									//レイの始点。
			Vector3 hitNormal;									//衝突点の法線。
			btCollisionObject* me = nullptr;					//自分自身。自分自身との衝突を除外するためのメンバ。
			float dist = FLT_MAX;								//衝突点までの距離。一番近い衝突点を求めるため。FLT_MAXは単精度の浮動小数点が取りうる最大の値。

																//衝突したときに呼ばれるコールバック関数。
			virtual	btScalar	addSingleResult(btCollisionWorld::LocalConvexResult& convexResult, bool normalInWorldSpace)
			{
				if (convexResult.m_hitCollisionObject == me
					|| convexResult.m_hitCollisionObject->getUserIndex() == enCollisionAttr_Character
					|| convexResult.m_hitCollisionObject->getInternalType() == btCollisionObject::CO_GHOST_OBJECT
					) {
					//自分に衝突した。or キャラクタ属性のコリジョンと衝突した。
					return 0.0f;
				}
				//衝突点の法線を引っ張ってくる。
				Vector3 hitNormalTmp = *(Vector3*)&convexResult.m_hitNormalLocal;
				//上方向と法線のなす角度を求める。
				float angle = hitNormalTmp.y;
				angle = fabsf(acosf(angle));
				if (angle < Math::PI * 0.3f		//地面の傾斜が54度より小さいので地面とみなす。
					|| convexResult.m_hitCollisionObject->getUserIndex() == enCollisionAttr_Ground //もしくはコリジョン属性が地面と指定されている。
					) {
					//衝突している。
					isHit = true;
					Vector3 hitPosTmp = *(Vector3*)&convexResult.m_hitPointLocal;
					//衝突点の距離を求める。。
					Vector3 vDist;
					vDist.Subtract(hitPosTmp, startPos);
					float distTmp = vDist.Length();
					if (dist > distTmp) {
						//この衝突点の方が近いので、最近傍の衝突点を更新する。
						hitPos = hitPosTmp;
						hitNormal = *(Vector3*)&convexResult.m_hitNormalLocal;
						dist = distTmp;
					}
				}
				return 0.0f;
			}
		};
		//衝突したときに呼ばれる関数オブジェクト(壁用)
		struct SweepResultWall : public btCollisionWorld::ConvexResultCallback
		{
			bool isHit = false;						//衝突フラグ。
			Vector3 hitPos;							//衝突点。
			Vector3 startPos;						//レイの始点。
			float dist = FLT_MAX;					//衝突点までの距離。一番近い衝突点を求めるため。FLT_MAXは単精度の浮動小数点が取りうる最大の値。
			Vector3 hitNormal;						//衝突点の法線。
			btCollisionObject* me = nullptr;		//自分自身。自分自身との衝突を除外するためのメンバ。
													//衝突したときに呼ばれるコールバック関数。
			virtual	btScalar	addSingleResult(btCollisionWorld::LocalConvexResult& convexResult, bool normalInWorldSpace)
			{
				if (convexResult.m_hitCollisionObject == me
					|| convexResult.m_hitCollisionObject->getInternalType() == btCollisionObject::CO_GHOST_OBJECT
					) {
					//自分に衝突した。or 地面に衝突した。
					return 0.0f;
				}
				//衝突点の法線を引っ張ってくる。
				Vector3 hitNormalTmp;
				Vector3CopyFrom(hitNormalTmp, convexResult.m_hitNormalLocal);

				//上方向と衝突点の法線のなす角度を求める。
				float angle = fabsf(acosf(hitNormalTmp.y));
				if (angle >= Math::PI * 0.3f		//地面の傾斜が54度以上なので壁とみなす。
					|| convexResult.m_hitCollisionObject->getUserIndex() == enCollisionAttr_Character	//もしくはコリジョン属性がキャラクタなので壁とみなす。
					) {
					isHit = true;
					Vector3 hitPosTmp;
					Vector3CopyFrom(hitPosTmp, convexResult.m_hitPointLocal);

					//交点との距離を調べる。
					Vector3 vDist;
					vDist.Subtract(hitPosTmp, startPos);
					vDist.y = 0.0f;
					float distTmp = vDist.Length();
					if (distTmp < dist) {
						//この衝突点の方が近いので、最近傍の衝突点を更新する。
						hitPos = hitPosTmp;
						dist = distTmp;
						hitNormal = hitNormalTmp;
					}
				}
				return 0.0f;
			}
		};
	}

	//衝突したときに呼ばれる関数オブジェクト(天井用)
	struct SweepResultCeiling :public btCollisionWorld::ConvexResultCallback
	{
		bool isHit = false;									//衝突フラグ。
		Vector3 hitPos = Vector3(0.0f, FLT_MAX, 0.0f);      // 衝突点（一番低い天井を探すため初期値はFLT_MAX）
		Vector3 startPos;									//レイの始点。
		float dist = FLT_MAX;                               // 最短距離
		Vector3 hitNormal;									//衝突点の法線。
		btCollisionObject* me = nullptr;					//自分自身。自分自身との衝突を除外するためのメンバ。
		const btCollisionObject* hitObject = nullptr;		//衝突した相手のオブジェクトを保存する
															//衝突したときに呼ばれるコールバック関数。
		virtual	btScalar	addSingleResult(btCollisionWorld::LocalConvexResult& convexResult, bool normalInWorldSpace)
		{
			if (convexResult.m_hitCollisionObject == me
				|| convexResult.m_hitCollisionObject->getUserIndex() == enCollisionAttr_Character
				|| convexResult.m_hitCollisionObject->getInternalType() == btCollisionObject::CO_GHOST_OBJECT
				) {
				//自分に衝突した。or キャラクタ属性のコリジョンと衝突した。
				return 0.0f;
			}

			// 衝突点の法線を取得
			Vector3 hitNormalTmp = *(Vector3*)&convexResult.m_hitNormalLocal;

			if (hitNormalTmp.y < -0.587f) // cos(54度) ≒ 0.587。下向きなのでマイナス
			{ 
				isHit = true;
				Vector3 hitPosTmp = *(Vector3*)&convexResult.m_hitPointLocal;

				// 衝突点との距離を求める
				Vector3 vDist;
				vDist.Subtract(hitPosTmp, startPos);
				float distTmp = vDist.Length();

				if (dist > distTmp) {
					// 一番近い天井を更新
					hitPos = hitPosTmp;
					hitNormal = hitNormalTmp;
					dist = distTmp;

					hitObject = convexResult.m_hitCollisionObject;
				}
			}
			return 0.0f;
		}
		
	};

	void CharacterController::CapsuleSweepTest(const Vector3& startPos, const Vector3& endPos, btCollisionWorld::ConvexResultCallback& callback)
	{
		// わずかな移動量しかない場合はテストをスキップ
		Vector3 diff;
		diff.Subtract(endPos, startPos);
		if (diff.LengthSq() < FLT_EPSILON * FLT_EPSILON) {
			return;
		}

		btTransform start, end;
		start.setIdentity();
		end.setIdentity();

		start.setOrigin(btVector3(startPos.x, startPos.y, startPos.z));
		end.setOrigin(btVector3(endPos.x, endPos.y, endPos.z));

		PhysicsWorld::GetInstance()->ConvexSweepTest(
			(const btConvexShape*)m_collider.GetBody(),
			start,
			end,
			callback
		);
	}

	void CharacterController::Init(float radius, float height, const Vector3& position)
	{
		m_position = position;
		//コリジョン作成。
		m_radius = radius;
		m_height = height;
		m_collider.Init(radius, height);

		//剛体を初期化。
		RigidBodyInitData rbInfo;
		rbInfo.collider = &m_collider;
		rbInfo.mass = 0.0f;
		m_rigidBody.Init(rbInfo);
		btTransform& trans = m_rigidBody.GetBody()->getWorldTransform();
		//剛体の位置を更新。
		trans.setOrigin(btVector3(position.x, position.y + m_height * 0.5f + m_radius, position.z));
		//@todo 未対応。trans.setRotation(btQuaternion(rotation.x, rotation.y, rotation.z));
		m_rigidBody.GetBody()->setUserIndex(enCollisionAttr_Character);
		m_rigidBody.GetBody()->setCollisionFlags(btCollisionObject::CF_CHARACTER_OBJECT);

		m_isInited = true;
	}
	const Vector3& CharacterController::Execute(Vector3& moveSpeed, float deltaTime)
	{
		if (moveSpeed.y > 0.0f) {
			//吹っ飛び中にする。
			m_isJump = true;
			m_isOnGround = false;
		}

		// 次の移動先となる座標を計算する。
		Vector3 nextPosition = m_position;
		// 速度からこのフレームでの移動量を求める。オイラー積分。
		Vector3 addPos = moveSpeed;
		addPos.Scale(deltaTime);
		nextPosition.Add(addPos);

		Vector3 originalXZDir = addPos;
		originalXZDir.y = 0.0f;
		originalXZDir.Normalize();

		// キャラクタの中心点までのYオフセットを計算しておく
		float centerOffsetY = m_height * 0.5f + m_radius;

		// =================================================================
		// XZ平面での衝突検出と衝突解決（壁判定）
		// =================================================================
		{
			int loopCount = 0;
			while (true) {
				// 現在の座標から次の移動先へ向かうベクトルを求める。
				Vector3 currentAddPos;
				currentAddPos.Subtract(nextPosition, m_position);
				Vector3 addPosXZ = currentAddPos;
				addPosXZ.y = 0.0f;
				if (addPosXZ.LengthSq() < FLT_EPSILON * FLT_EPSILON) {
					// XZ平面で動きがないので調べる必要なし。
					break;
				}

				// カプセルコライダーの中心座標 + 高さ*0.1の座標をrayStartに求める。
				Vector3 rayStart = m_position;
				rayStart.y += centerOffsetY + m_height * 0.1f;

				// 終点は次の移動先。XZ平面での衝突を調べるので、yはrayStart.yを設定する。
				Vector3 rayEnd = nextPosition;
				rayEnd.y = rayStart.y;

				SweepResultWall callback;
				callback.me = m_rigidBody.GetBody();
				callback.startPos = rayStart;

				// 共通関数で衝突検出
				CapsuleSweepTest(rayStart, rayEnd, callback);

				if (callback.isHit) {
					// 当たった（壁）
					Vector3 vT0, vT1;
					// XZ平面上での移動後の座標をvT0に、交点の座標をvT1に設定する。
					vT0.Set(nextPosition.x, 0.0f, nextPosition.z);
					vT1.Set(callback.hitPos.x, 0.0f, callback.hitPos.z);
					// めり込みが発生している移動ベクトルを求める。
					Vector3 vMerikomi;
					vMerikomi.Subtract(vT0, vT1);
					// XZ平面での衝突した壁の法線を求める。
					Vector3 hitNormalXZ = callback.hitNormal;
					hitNormalXZ.y = 0.0f;
					hitNormalXZ.Normalize();
					// めり込みベクトルを壁の法線に射影する。
					float fT0 = hitNormalXZ.Dot(vMerikomi);
					// 押し戻し返すベクトルを求める。
					// 押し返すベクトルは壁の法線に射影されためり込みベクトル+半径。
					Vector3 vOffset;
					vOffset = hitNormalXZ;
					vOffset.Scale(-fT0 + m_radius);
					nextPosition.Add(vOffset);

					Vector3 currentDir;
					currentDir.Subtract(nextPosition, m_position);
					currentDir.y = 0.0f;
					currentDir.Normalize();
					if (currentDir.Dot(originalXZDir) < 0.0f) {
						// 角に入った時のキャラクタの振動を防止するために、
						// 移動先が逆向きになったら移動をキャンセルする。
						nextPosition.x = m_position.x;
						nextPosition.z = m_position.z;
						break;
					}
				}
				else {
					// どことも当たらないので終わり。
					break;
				}
				loopCount++;
				if (loopCount == 5) {
					break;
				}
			}
		}

		// XZの移動は確定。
		m_position.x = nextPosition.x;
		m_position.z = nextPosition.z;

		// =================================================================
		// 天井の判定
		// =================================================================
		// 上昇中のみ天井をチェックする
		if (moveSpeed.y > 0.0f) {
			// 始点はカプセルコライダーの中心座標
			Vector3 rayStart = m_position;
			rayStart.y += centerOffsetY;

			// 終点はこのフレームの上昇量を加味した位置
			Vector3 currentAddPos;
			currentAddPos.Subtract(nextPosition, m_position); // 本来進むはずのY移動量

			Vector3 rayEnd = rayStart;
			rayEnd.y += currentAddPos.y; // 上に移動した位置

			SweepResultCeiling ceilingCallback;
			ceilingCallback.me = m_rigidBody.GetBody();
			ceilingCallback.startPos = rayStart;

			// 上方向への衝突検知
			CapsuleSweepTest(rayStart, rayEnd, ceilingCallback);

			if (ceilingCallback.isHit) {
				// 天井に当たった
				moveSpeed.y = 0.0f; // 上昇速度をゼロにする

				// キャラクターの頭が天井にめり込まないように位置を補正
				float capsuleTotalHeight = m_height + (m_radius * 2.0f);

				m_ceilingHitObject = ceilingCallback.hitObject;

				nextPosition.y = ceilingCallback.hitPos.y - capsuleTotalHeight;
			}
		}

		// =================================================================
		// 下方向（床・地面）の判定
		// =================================================================
		{
			Vector3 currentAddPos;
			currentAddPos.Subtract(nextPosition, m_position);

			m_position = nextPosition;	// 移動の仮確定。

			// 始点はカプセルコライダーの中心。
			Vector3 rayStart = m_position;
			rayStart.y += centerOffsetY;

			// 終点は地面上にいない場合は1m下を見る。
			// 地面上にいなくてジャンプで上昇中の場合は上昇量の0.01倍下を見る。
			// 地面上にいなくて降下中の場合はそのまま落下先を調べる。
			Vector3 rayEnd = rayStart;

			if (m_isOnGround == false) {
				if (currentAddPos.y > 0.0f) {
					// ジャンプ中とかで上昇中。
					// 上昇中でもXZに移動した結果めり込んでいる可能性があるので下を調べる。
					rayEnd.y -= currentAddPos.y * 0.01f;
				}
				else {
					// 落下している場合はそのまま下を調べる。
					rayEnd.y += currentAddPos.y;
				}
			}
			else {
				// 地面上にいる場合は100下を見る。
				rayEnd.y -= 100.0f;
			}

			SweepResultGround callback;
			callback.me = m_rigidBody.GetBody();
			callback.startPos = rayStart;

			// 衝突検出。
			CapsuleSweepTest(rayStart, rayEnd, callback);

			if (callback.isHit) {
				// 当たった。
				moveSpeed.y = 0.0f;
				m_isJump = false;
				m_isOnGround = true;
				nextPosition.y = callback.hitPos.y;
			}
			else {
				// 地面上にいない。
				m_isOnGround = false;
			}
		}

		// 移動確定。
		m_position = nextPosition;
		btRigidBody* btBody = m_rigidBody.GetBody();
		// 剛体を動かす。
		btBody->setActivationState(DISABLE_DEACTIVATION);
		btTransform& trans = btBody->getWorldTransform();
		// 剛体の位置を更新。
		trans.setOrigin(btVector3(m_position.x, m_position.y + centerOffsetY, m_position.z));
		return m_position;
	}
	/*!
	* @brief	死亡したことを通知。
	*/
	void CharacterController::RemoveRigidBoby()
	{
		PhysicsWorld::GetInstance()->RemoveRigidBody(m_rigidBody);
	}
}
