#pragma once
#include <cmath>

enum class EnTitleState
{
	WaitInput,   // Aボタン入力待ち（ゲームスタート表示が明滅＆パルス）
	PressEffect, // Aボタンが押された瞬間の演出
	FadeOut,     // タイトルが消えていく
	Loading,     // ローディング画面表示（ここでGame生成）
};

class Game;
//タイトル。
class Title : public IGameObject
{
public:
	Title();
	~Title();
	void Update();
	void Render(RenderContext& rc);

	SpriteRender m_spriteTitle;      // title.dds 用
	SpriteRender m_spriteGameStart;  // AGameStart.dds 用（「Aゲームスタート」の表示）
	SpriteRender m_spriteLoading;    // load.dds 用
	Game* m_Game = nullptr;

	EnTitleState m_state = EnTitleState::WaitInput; // 現在の状態

	float m_alphaTitle = 255.0f;      // タイトルの不透明度 (255 = 完全表示)
	float m_alphaGameStart = 255.0f;  // ゲームスタート表示の不透明度
	float m_alphaLoad = 0.0f;         // ローディングの不透明度 (0 = 透明)
	float m_fadeSpeed = 5.0f;         // フェード速度（適宜調整）

	// ---- ゲームスタート表示の明滅＆パルス用パラメータ ----
	float m_blinkTimer = 0.0f;     // 明滅／パルスアニメ用の時間経過
	float m_blinkSpeed = 0.08f;    // 明滅・パルスの速さ
	float m_blinkAlphaMin = 80.0f;  // 明滅の下限アルファ
	float m_blinkAlphaMax = 255.0f; // 明滅の上限アルファ
	float m_blinkScaleMin = 1.0f;   // パルスの下限スケール
	float m_blinkScaleMax = 1.08f;  // パルスの上限スケール

	// ---- Aボタン入力演出用パラメータ ----
	int   m_pressEffectFrame = 0;         // 演出開始からの経過フレーム
	const int m_pressEffectDuration = 18; // 演出の長さ（フレーム数。60fps想定で0.3秒）
	const float m_pressEffectScalePeak = 1.4f; // パンチ時の最大スケール
};