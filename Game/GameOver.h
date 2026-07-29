#pragma once

class Game;

class GameOver :public IGameObject
{
public:
	GameOver();
	~GameOver();
	//更新処理
	void Update();
	//描画処理
	void Render(RenderContext& rc) override;

	//メンバ変数
	SpriteRender m_spriteRender;
	int m_alpha = 0;              // 現在の透明度 (0〜255)
    bool m_isFadeIn = true;       // フェードイン中かどうかのフラグ
    const int m_fadeSpeed = 10;    // 1フレームごとに増やすアルファ値（大きいほど速くなる）
	Game* m_game = nullptr; // Gameへのポインタを保持する変数
};

