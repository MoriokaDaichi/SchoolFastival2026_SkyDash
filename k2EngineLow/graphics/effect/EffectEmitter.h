#pragma once
#include "Effect.h"

namespace nsK2EngineLow {
	/// <summary>
	/// エフェクトを発生、再生するクラス。
	/// </summary>
	class EffectEmitter : public IGameObject
	{
	public:
		/// <summary>
		/// コンストラクタ。
		/// </summary>
		EffectEmitter();
		/// <summary>
		/// デストラクタ。
		/// </summary>
		~EffectEmitter();
		/// <summary>
		/// 更新処理。
		/// </summary>
		void Update();
		/// <summary>
		/// エフェクトを読み込む。
		/// </summary>
		/// <param name="number">EffectEngine::GetInstance()->ResistEffectで指定した番号。</param>
		void Init(const int number);
		/// <summary>
		/// エフェクトを再生する。
		/// </summary>
		void Play(float lifeTime = -1.0f)
		{
			m_lifeTime = lifeTime;
			m_effect.Play();
		}
		/// <summary>
		/// エフェクトを停止する。
		/// </summary>
		void Stop()
		{
			m_effect.Stop();
		}
		/// <summary>
		/// 座標を設定。
		/// </summary>
		/// <param name="position">座標。/param>
		void SetPosition(const Vector3& position)
		{
			m_effect.SetPosition(position);
		}
		/// <summary>
		/// 再生時間を設定する（Play関数の後からでも変更可能にする場合）。
		/// </summary>
		/// <param name="lifeTime">再生する秒数</param>
		void SetLifeTime(float lifeTime)
		{
			m_lifeTime = lifeTime;
		}
		/// <summary>
		/// 座標を取得。
		/// </summary>
		/// <returns>座標。</returns>
		const Vector3& GetPosition() const
		{
			return m_effect.GetPosition();
		}
		/// <summary>
		/// スケール(拡大率を設定)。
		/// </summary>
		/// <param name="scale">スケール(拡大率)。</param>
		void SetScale(const Vector3& scale)
		{
			m_effect.SetScale(scale);
		}
		/// <summary>
		/// スケール(拡大率)を取得。
		/// </summary>
		/// <returns>スケール(拡大率)。</returns>
		const Vector3& GetScale() const
		{
			return m_effect.GetScale();
		}
		/// <summary>
		/// 回転を設定。
		/// </summary>
		/// <param name="rotation">回転。</param>
		void SetRotation(const Quaternion& rotation)
		{
			m_effect.SetRotation(rotation);
		}
		/// <summary>
		/// 回転を取得。
		/// </summary>
		/// <returns>回転。</returns>
		const Quaternion& GetRotation() const
		{
			m_effect.GetRotation();
		}
		/// <summary>
		/// 再生中かどうかを取得。
		/// </summary>
		/// <returns>再生中ならtrue。</returns>
		const bool IsPlay() const
		{
			return m_effect.IsPlay();
		}
	private:
		Effect m_effect;					//エフェクト。
		float m_lifeTime = -1.0f; // 残り再生時間（秒）。マイナス値の場合は時間制限なし。
	};
}
