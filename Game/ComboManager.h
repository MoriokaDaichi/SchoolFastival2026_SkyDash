#pragma once

/// <summary>
/// コイン取得のコンボ(連続取得によるスコア倍率アップ)を管理するクラス。
/// ・一定時間以内に連続でコインを取り続け、同じ段階内で規定枚数(COINS_PER_LEVEL)集めるとコンボが進み、倍率が1～4倍まで上がる。
/// ・時間内に次のコインが取れないとコンボがリセットされる。
/// ・コンボ用のゲージ(CoinCombo.dds + white.dds)の更新・描画も担当する。
/// </summary>
class ComboManager
{
public:
	ComboManager();
	~ComboManager();

	//初期化。UI用スプライトの読み込みを行う。
	void Init();
	//毎フレーム呼ぶ。制限時間の更新とゲージ演出の補間を行う。
	void Update();
	//コンボゲージの描画。
	void Render(RenderContext& rc);

	//コインを取得した時に呼ぶ。規定枚数(COINS_PER_LEVEL)集まるごとにコンボを1段階進め、制限時間をリセットする。
	void OnCoinCollected();
	//現在のコンボ倍率を取得(1～4倍)。
	int GetMultiplier() const { return m_comboLevel + 1; }

	//ポーズ中はUpdate()の処理(制限時間のカウントダウン・ゲージ演出の補間)を完全に止める。
	//ポーズ画面を開閉するタイミングで呼び出し側から切り替えてもらう想定。
	void SetPaused(bool isPaused) { m_isPaused = isPaused; }
	bool IsPaused() const { return m_isPaused; }

	//コンボゲージの区切り数(1倍→4倍になるまでの段階数)。
	static const int MAX_COMBO_LEVEL = 3;
	//1段階上がるのに必要なコインの枚数。
	static const int COINS_PER_LEVEL = 10;

private:
	//コンボ状態を初期化(コンボが途切れた時に呼ぶ)。
	void ResetCombo();
	//現在の倍率(数字)の描画。
	void RenderMultiplier(RenderContext& rc);

	//次のコインを取るまでの制限時間(秒)。この間にコインを取れないとコンボが途切れる。
	static constexpr float COMBO_TIME_LIMIT = 5.0f;
	//ゲージが1区切り分たまるのにかける時間(見た目の補間速度)。
	static constexpr float GAUGE_FILL_SPEED = 6.0f;

	int m_comboLevel = 0;				//現在のコンボ段階(0～MAX_COMBO_LEVEL)。倍率は m_comboLevel + 1。
	int m_coinCountInLevel = 0;		//現在の段階内で取得したコインの枚数(0～COINS_PER_LEVEL)。
	float m_comboTimer = 0.0f;			//次のコイン取得までの残り時間。
	float m_comboGaugeCurrent = 0.0f;	//ゲージの見た目上のたまり具合(0.0～MAX_COMBO_LEVEL)。
	bool m_comboActive = false;		//コンボ中かどうか。
	bool m_isPaused = false;			//ポーズ中かどうか(trueの間、Update()は何もしない)。

	//コンボUI用のスプライト。
	SpriteRender m_comboFrameSprite;					//CoinCombo.dds(コインアイコン＋ゲージの枠)
	SpriteRender m_comboGaugeSprite[MAX_COMBO_LEVEL];	//white.ddsを使ったゲージの塗りつぶし(区間ごと)

	//倍率表示用のスプライト。数字の位置に装飾用コイン(Coin.dds)を重ねて表示する。
	SpriteRender m_multiplierCoinSprite;		//Coin.dds(装飾用コインアイコン。数字と同じ位置に表示)
	SpriteRender m_multiplierDigitSprites[10];	//game0.dds～game9.dds(倍率の数字。現在の倍率に応じて描き分ける)
};