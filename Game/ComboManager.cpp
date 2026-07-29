#include "stdafx.h"
#include "ComboManager.h"
#include <algorithm>

namespace
{
	const float COMBO_UI_SCALE = 0.5f;

	//コンボUIの表示位置・サイズ。実際のCoinCombo.ddsの画像サイズに合わせて調整してください。
	const float COMBO_FRAME_WIDTH = 1000.0f * COMBO_UI_SCALE;
	const float COMBO_FRAME_HEIGHT = 563.0f * COMBO_UI_SCALE;
	//表示位置は基準点として固定。ここを起点に上のスケールでサイズだけが変化する。
	//左上表示から右下表示に変更。元は{-720, 360}(左上)だったのでx,yの符号を反転している。
	//実際の見え方(画面端からの余白)は解像度やピボット設定によって変わるので、必要なら数値を微調整してください。
	const Vector3 COMBO_FRAME_POS = { 720.0f, -360.0f, 0.0f };

	//ゲージ1区間分のサイズ。CoinCombo.dds内の六角形1つ分の大きさに合わせてください。
	const float GAUGE_SEGMENT_WIDTH = 200.0f * COMBO_UI_SCALE;
	const float GAUGE_SEGMENT_HEIGHT = 60.0f * COMBO_UI_SCALE;
	//1区間目(左端)の座標。CoinCombo.dds内のコインアイコンのすぐ右あたりを想定。
	const float GAUGE_START_X = COMBO_FRAME_POS.x - 295.0f * COMBO_UI_SCALE;
	const float GAUGE_Y = COMBO_FRAME_POS.y;

	//コンボ段階ごとのゲージカラー(1区間目:黄、2区間目:橙、3区間目:赤)。
	//お好みで調整してください。
	const Vector4 g_comboColors[ComboManager::MAX_COMBO_LEVEL] =
	{
		{ 1.0f, 1.0f, 0.2f, 1.0f },
		{ 1.0f, 0.6f, 0.0f, 1.0f },
		{ 1.0f, 0.15f, 0.1f, 1.0f },
	};

	const float MULTIPLIER_DIGIT_BASE_WIDTH = 205.0f;
	const float MULTIPLIER_DIGIT_BASE_HEIGHT = 245.0f;
	//数字の表示スケール。元画像が大きいのでここで縮小する。
	const float MULTIPLIER_DIGIT_SCALE = 0.3f * COMBO_UI_SCALE;

	//装飾用コイン(Coin.dds)の表示サイズ。数字と同じ位置に重ねて表示するための飾り。
	//実際のCoin.ddsの画像サイズに合わせて調整してください。
	const float MULTIPLIER_COIN_WIDTH = 200.0f * COMBO_UI_SCALE;
	const float MULTIPLIER_COIN_HEIGHT = 112.6f * COMBO_UI_SCALE;

	//数字の表示位置の余白(1ゲージ目(左端)のさらに左側に配置する)。
	const float MULTIPLIER_GROUP_MARGIN = 40.0f * COMBO_UI_SCALE;			//数字とゲージの間の余白
	const float MULTIPLIER_DIGIT_VISUAL_WIDTH = MULTIPLIER_DIGIT_BASE_WIDTH * MULTIPLIER_DIGIT_SCALE;	//数字の見た目上の横幅

	//数字の表示位置。ゲージ左端(GAUGE_START_X)から余白分だけ左にずらす。
	//(×マークは表示廃止したため、そのための位置計算は削除。)
	const Vector3 MULTIPLIER_DIGIT_POS =
	{
		GAUGE_START_X - MULTIPLIER_GROUP_MARGIN - MULTIPLIER_DIGIT_VISUAL_WIDTH,
		GAUGE_Y,
		0.0f
	};
}

ComboManager::ComboManager()
{
}

ComboManager::~ComboManager()
{

}

void ComboManager::Init()
{
	//コンボUIの初期化
	m_comboFrameSprite.Init("Assets/sprite/CoinCombo.dds", COMBO_FRAME_WIDTH, COMBO_FRAME_HEIGHT);
	m_comboFrameSprite.SetPosition(COMBO_FRAME_POS);

	for (int i = 0; i < MAX_COMBO_LEVEL; ++i)
	{
		m_comboGaugeSprite[i].Init("Assets/sprite/white.dds", GAUGE_SEGMENT_WIDTH, GAUGE_SEGMENT_HEIGHT);
		//左端を基準に横方向だけ伸縮させたいので、ピボットを左端中央に設定。
		m_comboGaugeSprite[i].SetPivot(Vector2(0.0f, 0.5f));

		Vector3 pos = { GAUGE_START_X + GAUGE_SEGMENT_WIDTH * i, GAUGE_Y, 0.0f };
		m_comboGaugeSprite[i].SetPosition(pos);
		//最初は非表示(未取得状態)にしておく。
		m_comboGaugeSprite[i].SetAlpha(0);
	}

	//倍率表示(数字部分のみ。「×」マークは表示しないため初期化しない)。
	//装飾用コイン(Coin.dds)は数字と同じ位置(MULTIPLIER_DIGIT_POS)に表示する。
	m_multiplierCoinSprite.Init("Assets/sprite/Coin.dds", MULTIPLIER_COIN_WIDTH, MULTIPLIER_COIN_HEIGHT);
	m_multiplierCoinSprite.SetPosition(MULTIPLIER_DIGIT_POS);

	for (int num = 0; num < 5; ++num)
	{
		char filePath[64];
		sprintf_s(filePath, "Assets/sprite/game%d.dds", num);
		m_multiplierDigitSprites[num].Init(filePath, MULTIPLIER_DIGIT_BASE_WIDTH, MULTIPLIER_DIGIT_BASE_HEIGHT);
		m_multiplierDigitSprites[num].SetPosition(MULTIPLIER_DIGIT_POS);
	}
}

void ComboManager::OnCoinCollected()
{
	//既に最大段階の場合は、これ以上枚数をカウントする必要はない。
	if (m_comboLevel < MAX_COMBO_LEVEL)
	{
		m_coinCountInLevel++;

		//規定枚数(COINS_PER_LEVEL)集まったらコンボを1段階進める。
		if (m_coinCountInLevel >= COINS_PER_LEVEL)
		{
			m_coinCountInLevel = 0;
			m_comboLevel++;
		}
	}

	//制限時間をリセットしてコンボを継続させる。
	m_comboTimer = COMBO_TIME_LIMIT;
	m_comboActive = true;
}

void ComboManager::ResetCombo()
{
	m_comboLevel = 0;
	m_coinCountInLevel = 0;
	m_comboTimer = 0.0f;
	m_comboActive = false;
	//m_comboGaugeCurrentはUpdate内で0に向かって滑らかに戻す(見た目用)。
}

void ComboManager::Update()
{
	//ポーズ中は制限時間のカウントダウンもゲージ演出の補間も一切行わず、
	//ポーズに入った瞬間の状態のまま完全に止める。
	if (m_isPaused) return;

	const float deltaTime = g_gameTime->GetFrameDeltaTime();

	if (m_comboActive)
	{
		m_comboTimer -= deltaTime;
		if (m_comboTimer <= 0.0f)
		{
			//制限時間内に次のコインを取れなかったのでコンボが途切れる。
			ResetCombo();
		}
	}

	//ゲージの見た目を目標値へ滑らかに近づける(たまっていく／消えていく演出)。
	//現在の段階(m_comboLevel)に加え、段階内で何枚集まったか(m_coinCountInLevel / COINS_PER_LEVEL)も
	//小数として反映することで、1枚取るごとに少しずつゲージが伸びるようにする。
	float targetGauge = static_cast<float>(m_comboLevel)
		+ static_cast<float>(m_coinCountInLevel) / static_cast<float>(COINS_PER_LEVEL);

	if (m_comboGaugeCurrent < targetGauge)
	{
		//Windows.hのminマクロと衝突しないよう、std::minを括弧で囲んで呼び出す。
		m_comboGaugeCurrent = (std::min)(targetGauge, m_comboGaugeCurrent + GAUGE_FILL_SPEED * deltaTime);
	}
	else if (m_comboGaugeCurrent > targetGauge)
	{
		//Windows.hのmaxマクロと衝突しないよう、std::maxを括弧で囲んで呼び出す。
		m_comboGaugeCurrent = (std::max)(targetGauge, m_comboGaugeCurrent - GAUGE_FILL_SPEED * deltaTime);
	}
}

void ComboManager::Render(RenderContext& rc)
{
	//先にwhite.ddsのゲージを描画し、その上にCoinCombo.dds(コインアイコン＋枠線)を重ねる。
	//こうすることで、枠の六角形の中に色付きゲージが収まっているように見える。
	for (int i = 0; i < MAX_COMBO_LEVEL; ++i)
	{
		//この区間がどれくらい埋まっているか(0.0～1.0)。
		float fill = m_comboGaugeCurrent - static_cast<float>(i);
		fill = std::clamp(fill, 0.0f, 1.0f);

		SpriteRender& gauge = m_comboGaugeSprite[i];

		if (fill <= 0.0f)
		{
			gauge.SetAlpha(0);
		}
		else
		{
			gauge.SetAlpha(255);
			//左端(ピボット)を基準に横方向だけ伸ばして「左からたまっていく」表現にする。
			Vector3 scale = { fill, 1.0f, 1.0f };
			gauge.SetScale(scale);
			//区間ごとに違う色にすることで、一本たまるごとに色が変わって見える。
			gauge.SetMulColor(g_comboColors[i]);
		}

		gauge.SetRotation(Quaternion::Identity);
		gauge.Update();
		gauge.Draw(rc);
	}

	//枠(コインアイコン＋ゲージの区切り線)は常に描画する。
	m_comboFrameSprite.SetRotation(Quaternion::Identity);
	m_comboFrameSprite.Update();
	m_comboFrameSprite.Draw(rc);

	//現在の倍率(数字)を描画。
	RenderMultiplier(rc);
}

void ComboManager::RenderMultiplier(RenderContext& rc)
{
	//×マークは表示しないため描画しない。
	//装飾用コイン(Coin.dds)を数字と同じ位置に描画し、その上に数字を重ねて表示する。
	m_multiplierCoinSprite.SetScale(Vector3::One);
	m_multiplierCoinSprite.SetRotation(Quaternion::Identity);
	m_multiplierCoinSprite.Update();
	m_multiplierCoinSprite.Draw(rc);

	//現在の倍率(1～MAX_COMBO_LEVEL+1)に対応する数字のみ描画する。
	int multiplier = GetMultiplier();
	SpriteRender& digitSprite = m_multiplierDigitSprites[multiplier];

	Vector3 digitScale = { MULTIPLIER_DIGIT_SCALE, MULTIPLIER_DIGIT_SCALE, 1.0f };
	digitSprite.SetScale(digitScale);
	digitSprite.SetRotation(Quaternion::Identity);

	//数字の色をゲージと同じ色にする(現在の段階に対応する色。最大段階時は最後の色を維持)。
	int colorIndex = std::clamp(m_comboLevel, 0, MAX_COMBO_LEVEL - 1);
	digitSprite.SetMulColor(g_comboColors[colorIndex]);

	digitSprite.Update();
	digitSprite.Draw(rc);
}