#pragma once
#include <functional>

class Player;
class ScoreManager;

// Blockの基底クラス。
// 「壊れるブロック」「アイテムが出るブロック」はそれぞれ
// BreakableBlock / ItemBlock として派生させる(Block.hでは共通部分のみを持つ)。
class Block : public IGameObject
{
public:
    Block();
    virtual ~Block();

    bool Start() override;
    void Update() override;
    void Render(RenderContext& rc) override;

    // プレイヤーが下から叩いたときに呼ばれる関数。
    // 具体的な挙動(壊れる/アイテムが出る)は派生クラス側で実装する。
    virtual void OnHitFromBelow() = 0;

    // 自分が消滅(DeleteGO)する直前に呼ばれるコールバックを登録する。
    // Game側が持っている、このBlockへの生ポインタをリストから
    // 取り除いてもらうために使う(ダングリングポインタ防止)
    void SetOnDestroyed(const std::function<void(Block*)>& callback) {
        m_onDestroyed = callback;
    }

protected:
    // 派生クラスから呼び出す共通初期化処理(モデル生成 + 物理生成)
    void InitCommon(const char* modelPath, const Vector3& pos);

protected:
    Vector3 m_position = Vector3::Zero;
    ModelRender m_modelRender;
    PhysicsStaticObject m_physicsObject;

    Player* m_player = nullptr;
    ScoreManager* m_scoreManager = nullptr;

    std::function<void(Block*)> m_onDestroyed; // 消滅時に外部(Game)へ通知するコールバック
};