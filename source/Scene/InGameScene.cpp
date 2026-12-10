//#include "DxLib.h"
//#include "InGameScene.h"
//#include "../File/StageData.h"
//#include "../Actor/Player/Mario.h"
//#include "../Actor/Enemy/Kuribo.h"
//
//static int s_cameraX = 0;
//static StageData s_stage;          // ★ステージデータのインスタンスを追加
//static Mario* s_pMario = nullptr;  // マリオのインスタンスポインタ
//static Kuribo s_kuribo;
//static void CheckCollision();
//
//// ※WinMainの仮想画面サイズ(512)と合わせる場合は 512 に変更してください
//#define SCREEN_WIDTH 512
//
//// 初期化処理
//bool InitInGameScene() {
//    s_cameraX = 0;
//
//    // ★s_stage のメンバ関数としてCSVと画像を読み込む
//    if (!s_stage.LoadBgCSV("assets/assets/Data/BackGroundData (1).csv")) {
//        return false;
//    }
//    if (!s_stage.LoadBlockCSV("assets/assets/Data/BlockData.csv")) {
//        return false;
//    }
//    if (!s_stage.LoadMapImages()) {
//        return false;
//    }
//
//    // マリオのインスタンス生成 (初期座標: X=100, Y=100)
//    s_pMario = new Mario(100.0f, 100.0f);
//
//    // クリボー・ノコノコの初期化
//    if (!s_kuribo.Init(
//        "assets/assets/Data/enemy_map.csv",
//        "assets/assets/Data/BlockData.csv",
//        StageData::CHIP_SIZE
//    ))
//    {
//        return false;
//    }
//
//    return true;
//}
//
//// 更新処理
//void UpdateInGameScene() {
//    // ★ハテナブロックのアニメーション更新（元のコードで呼び忘れていた部分）
//    s_stage.UpdateMap();
//
//    // 左右キーでカメラ移動
//    if (CheckHitKey(KEY_INPUT_RIGHT)) s_cameraX += 4;
//    if (CheckHitKey(KEY_INPUT_LEFT))  s_cameraX -= 4;
//
//    // カメラ移動範囲の制限（★定数は StageData:: から取得）
//    if (s_cameraX < 0) s_cameraX = 0;
//    int maxCameraX = StageData::MAP_WIDTH * StageData::CHIP_SIZE - SCREEN_WIDTH;
//    if (s_cameraX > maxCameraX) s_cameraX = maxCameraX;
//
//    // マリオの更新
//    if (s_pMario)
//    {
//        s_pMario->Update();
//
//        CheckCollision();
//    }
//    // 敵の更新
//    s_kuribo.Update((float)s_cameraX);
//}
//
//// 描画処理
//void DrawInGameScene() {
//    // 1. マップの描画（★s_stage から呼ぶ）
//    s_stage.DrawMap(s_cameraX, SCREEN_WIDTH);
//
//    // 2. マリオの描画
//    if (s_pMario) {
//        s_pMario->Draw();
//    }
//    // クリボー・ノコノコの描画
//    s_kuribo.Draw((float)s_cameraX);
//}
//
//static void CheckCollision()
//{
//    if (!s_pMario)
//    {
//        return;
//    }
//
//    // 落下中だけ地面判定
//    if (s_pMario->GetVY() < 0.0f)
//    {
//        return;
//    }
//
//    int leftX =
//        (int)(s_pMario->GetFootLeftX())
//        / StageData::CHIP_SIZE;
//
//    int centerX =
//        (int)(s_pMario->GetFootCenterX())
//        / StageData::CHIP_SIZE;
//
//    int rightX =
//        (int)(s_pMario->GetFootRightX())
//        / StageData::CHIP_SIZE;
//
//    int footY =
//        (int)(s_pMario->GetFootY())
//        / StageData::CHIP_SIZE;
//    /////////////////////////////////////
//   /* printfDx("%d",
//        s_stage.GetBlockChip(
//            centerX,
//            footY));*/
//    ///////////////////////////////
//    bool hitGround =
//        s_stage.IsSolidBlock(leftX, footY) ||
//        s_stage.IsSolidBlock(centerX, footY) ||
//        s_stage.IsSolidBlock(rightX, footY);
//
//    if (hitGround)
//    {
//        float blockTop =
//            footY * StageData::CHIP_SIZE;
//
//        s_pMario->SetPos(
//            s_pMario->GetX(),
//            blockTop);
//
//        s_pMario->SetVY(0.0f);
//        s_pMario->SetGround(true);
//        //////////////////////////
//        /*printfDx(
//            "hit=%d footY=%d blockTop=%.1f My=%.1f",
//            hitGround,
//            footY,
//            blockTop,
//            s_pMario->GetY()
//        );*/
//        //////////////////////////////////
//
//
//
//    }
//    else
//    {
//        s_pMario->SetGround(false);
//    }
//}
//
//// 終了処理
//void FinalizeInGameScene() {
//    // マリオの破棄
//    if (s_pMario) {
//        delete s_pMario;
//        s_pMario = nullptr;
//    }
//
//    // マップ画像の解放（★s_stage から呼ぶ）
//    s_stage.UnloadMapImages();
//}


#include "DxLib.h"
#include "InGameScene.h"

#include "../File/StageData.h"
#include "../Actor/Player/Mario.h"
#include "../Actor/Enemy/Kuribo.h"

static int s_cameraX = 0;
static std::vector<Item> s_items;
static int s_mushroomHandle = -1;
static int s_flowerHandle[4] = { -1, -1, -1, -1 };
static int s_starHandle = -1;
static int s_coinHandles[4] = { -1, -1, -1, -1 };
static bool s_prevKeyK = false;
static StageData s_stage;
static Mario* s_pMario = nullptr;
static Kuribo s_kuribo;

static void CheckCollision();
static ItemType GetItemTypeFromBlock(int chipX, int chipY)
{
    if (chipX == 23 && chipY == 10)
    {
        return ItemType::Mushroom;
    }
    if (chipX == 80 && chipY == 10)
    {
        return ItemType::Flower;
    }
    if (chipX == 103 && chipY == 10)
    {
        return ItemType::star;
    }

    return ItemType::Coin;
}
#define SCREEN_WIDTH 512

//-------------------------------------------------
// 初期化
//-------------------------------------------------

bool InitInGameScene()
{
    s_cameraX = 0;
    s_items.clear();
    s_mushroomHandle = LoadGraph("assets/assets/Images/Item/mushroom.png");
    s_flowerHandle[0] = LoadDivGraph("assets/assets/Images/Item/flower.png", 4, 4, 1, 32, 32, s_flowerHandle);  // ← フラワーの画像格納場所
    s_starHandle = LoadGraph("assets/assets/Images/Item/star.png");     // ← スターの画像格納場所
    s_coinHandles[0] =LoadDivGraph("assets/assets/Images/Item/coin.png", 4, 4, 1, 32, 32, s_coinHandles);
    if (!s_stage.LoadBgCSV(
        "assets/assets/Data/BackGroundData (1).csv"))
    {
        return false;
    }

    if (!s_stage.LoadBlockCSV(
        "assets/assets/Data/BlockData.csv"))
    {
        return false;
    }

    if (!s_stage.LoadMapImages())
    {
        return false;
    }

    s_pMario = new Mario(
        100.0f,
        100.0f);

    if (!s_kuribo.Init(
        "assets/assets/Data/enemy_map.csv",
        "assets/assets/Data/BlockData.csv",
        StageData::CHIP_SIZE))
    {
        return false;
    }

    return true;
}

//
// 更新
//

void UpdateInGameScene()
{
    s_stage.UpdateMap();
    static int s_coinAnimTimer = 0;
    s_coinAnimTimer++;
    static int s_flowerAnimTimer = 0;
    s_coinAnimTimer++;
    int coinFrame = (s_flowerAnimTimer / 5) % 4;
    int flowerFrame = (s_coinAnimTimer / 25) % 4; // 5フレームごとに 0→1→2→3 をループ

    
    // Kキーの現在の状態を取得（押されていたら true）
    bool currentKeyK = (CheckHitKey(KEY_INPUT_K) != 0);

    // 「今押された && 前のフレームは押されていなかった」＝ 押した瞬間だけ実行！
    if (currentKeyK && !s_prevKeyK)
    {
        // テスト用の出現位置（カメラ位置 + 200 に出すとスクロール後も画面内に見えます）
        s_items.emplace_back(ItemType::Mushroom, (float)s_cameraX + 200.0f, 200.0f, s_mushroomHandle);
    }

    // 次のフレームのために今回のキー状態を保存
    s_prevKeyK = currentKeyK;

    // 出現中の全アイテムを更新
    for (auto& item : s_items)
    {
        item.Update(1.0f / 60.0f, s_stage);
       

        // コインなら今のコマの画像ハンドルに差し替える
        if (item.GetType() == ItemType::Coin)
        {
            item.SetGraphHandle(s_coinHandles[coinFrame]);
        }
       
        if (item.GetType() == ItemType::Flower)
        {
            item.SetGraphHandle(s_flowerHandle[flowerFrame]);
        }
    }

    if (s_pMario)
    {
        s_pMario->Update();

        CheckCollision();

        // カメラ追従
        s_cameraX =
            (int)s_pMario->GetX() -
            SCREEN_WIDTH / 2;

        if (s_cameraX < 0)
        {
            s_cameraX = 0;
        }

        int maxCameraX =
            StageData::MAP_WIDTH *
            StageData::CHIP_SIZE -
            SCREEN_WIDTH;

        if (s_cameraX > maxCameraX)
        {
            s_cameraX = maxCameraX;
        }
    }

    s_kuribo.Update((float)s_cameraX);
    s_items.erase(
        std::remove_if(s_items.begin(), s_items.end(), [](const Item& item) { return !item.IsAlive(); }),
        s_items.end()
    );

}

//
// 描画
//

void DrawInGameScene()
{
    s_stage.DrawMap(
        s_cameraX,
        SCREEN_WIDTH);

    if (s_pMario)
    {
        s_pMario->Draw(s_cameraX);
    }

    s_kuribo.Draw(
        (float)s_cameraX);

    for (const auto& item : s_items)
    {
        item.Draw(s_cameraX);
    }
}

//
// 衝突判定
//

static void CheckCollision()
{
    if (!s_pMario)
    {
        return;
    }

    //-----------------------------------
    // 左右の壁判定
    //-----------------------------------

    int leftWallX =
        (int)((s_pMario->GetX() - 16) /
            StageData::CHIP_SIZE);

    int rightWallX =
        (int)((s_pMario->GetX() + 16) /
            StageData::CHIP_SIZE);

    int bodyTopY =
        (int)(
            (s_pMario->GetY()
                - s_pMario->GetHeight()
                + 4)
            / StageData::CHIP_SIZE);

    int bodyBottomY =
        (int)(
            (s_pMario->GetY() - 4)
            / StageData::CHIP_SIZE);

    // 左壁
    if (s_pMario->GetVX() < 0)
    {
        bool hitLeftWall =
            s_stage.IsSolidBlock(leftWallX, bodyTopY) ||
            s_stage.IsSolidBlock(leftWallX, bodyBottomY);

        if (hitLeftWall)
        {
            float wallRight =
                (leftWallX + 1) *
                StageData::CHIP_SIZE;

            s_pMario->SetPos(
                wallRight + 16,
                s_pMario->GetY());

            s_pMario->SetVX(0.0f);
        }
    }

    // 右壁
    if (s_pMario->GetVX() > 0)
    {
        bool hitRightWall =
            s_stage.IsSolidBlock(rightWallX, bodyTopY) ||
            s_stage.IsSolidBlock(rightWallX, bodyBottomY);

        if (hitRightWall)
        {
            float wallLeft =
                rightWallX *
                StageData::CHIP_SIZE;

            s_pMario->SetPos(
                wallLeft - 16,
                s_pMario->GetY());

            s_pMario->SetVX(0.0f);
        }
    }

    //-----------------------------------
    // 天井判定
    //-----------------------------------

    if (s_pMario->GetVY() < 0)
    {
        int headY =
            (int)((s_pMario->GetY()
                - s_pMario->GetHeight())
                / StageData::CHIP_SIZE);

        int leftHeadX =
            (int)((s_pMario->GetX() - 12)
                / StageData::CHIP_SIZE);

        int rightHeadX =
            (int)((s_pMario->GetX() + 12)
                / StageData::CHIP_SIZE);

        bool hitHead =
            s_stage.IsSolidBlock(leftHeadX, headY) ||
            s_stage.IsSolidBlock(rightHeadX, headY);

        if (hitHead)
        {
            s_pMario->SetVY(0.0f);

            int leftBlockID =
                s_stage.GetBlockChip(
                    leftHeadX,
                    headY);

            int rightBlockID =
                s_stage.GetBlockChip(
                    rightHeadX,
                    headY);

            // ハテナブロック
            if (leftBlockID == 37 ||
                rightBlockID == 37)
            {
                // TODO
                // コインやキノコ生成
                // 叩いたブロックのX座標（マス目）を取得
                    int targetChipX = (leftBlockID == 37) ? leftHeadX : rightHeadX;
                    s_stage.StartBounce(targetChipX, headY + 1);
                // さっき見つけた関数で、このマス目の中身を判定！
                ItemType spawnType = GetItemTypeFromBlock(targetChipX, headY+1);

                // ブロックの1マス上の位置（ピクセル座標）を計算
                float spawnX = (float)(targetChipX * StageData::CHIP_SIZE);
                float spawnY = (float)((headY - 1) * StageData::CHIP_SIZE);

                // 種類ごとに画像ハンドルを選んで生成
                int handle = s_mushroomHandle; // 仮（または種類ごとに分岐）
                switch (spawnType)
                {
                case ItemType::Mushroom:
                    handle = s_mushroomHandle;
                    break;
                case ItemType::Flower:
                    handle = s_flowerHandle[0];   // 用意した画像ハンドル
                    break;
                case ItemType::star:       
                    handle = s_starHandle;     // 用意した画像ハンドル
                    break;
                case ItemType::Coin:
                default:
                    handle = s_coinHandles[0];     // 用意した画像ハンドル
                    break;
                }

                s_items.emplace_back(spawnType, spawnX, spawnY, handle);
            }

            // スーパーマリオならレンガを破壊
            if (s_pMario->IsSuperMario())
            {
                if (leftBlockID == 33)
                {
                    s_stage.BreakBlock(
                        leftHeadX,
                        headY);
                }

                if (rightBlockID == 33)
                {
                    s_stage.BreakBlock(
                        rightHeadX,
                        headY);
                }
            }
            else
            {
                // チビマリオなら壊れずにポンッと揺れるだけ！
                if (leftBlockID == 33)  s_stage.StartBounce(leftHeadX, headY + 1);
                if (rightBlockID == 33) s_stage.StartBounce(rightHeadX, headY + 1);
            }
        }
    }

    //-----------------------------------
    // 床判定
    //-----------------------------------

    if (s_pMario->GetVY() >= 0)
    {
        int leftX =
            (int)((s_pMario->GetX() - 12) /
                StageData::CHIP_SIZE);

        int centerX =
            (int)(s_pMario->GetX() /
                StageData::CHIP_SIZE);

        int rightX =
            (int)((s_pMario->GetX() + 12) /
                StageData::CHIP_SIZE);

        int footY =
            (int)((s_pMario->GetY() + 2) /
                StageData::CHIP_SIZE);

        bool hitGround =
            s_stage.IsSolidBlock(leftX, footY) ||
            s_stage.IsSolidBlock(centerX, footY) ||
            s_stage.IsSolidBlock(rightX, footY);

        if (hitGround)
        {
            float blockTop =
                footY *
                StageData::CHIP_SIZE;

            s_pMario->SetPos(
                s_pMario->GetX(),
                blockTop);

            s_pMario->SetVY(0.0f);

            s_pMario->SetGround(true);
        }
        else
        {
            s_pMario->SetGround(false);
        }
    }

    //-----------------------------------
    // 敵との当たり判定
    //-----------------------------------

    float playerVy = s_pMario->GetVY();

    int collision = s_kuribo.CheckPlayerCollision(
        s_pMario->GetX() - 16.0f,
        s_pMario->GetY() - 32.0f,
        32,
        32,
        playerVy
    );

    // 踏みつけ成功
    if (collision == 1)
    {
        s_pMario->SetVY(playerVy);
    }
}

//
// 終了
//

void FinalizeInGameScene()
{
    for (int i = 0; i < 4; ++i)
    {
        if (s_coinHandles[i] != -1)
        {
            DeleteGraph(s_coinHandles[i]);
            s_coinHandles[i] = -1;
        }
    }
    for (int i = 0; i < 4; ++i)
    {
        if (s_flowerHandle[i] != -1)
        {
            DeleteGraph(s_flowerHandle[i]);
            s_flowerHandle[i] = -1;
        }
    }
    if (s_pMario)
    {
        delete s_pMario;
        s_pMario = nullptr;
    }

    if (s_mushroomHandle != -1)
    {
        DeleteGraph(s_mushroomHandle);
        s_mushroomHandle = -1;
    }
    s_items.clear();

    s_stage.UnloadMapImages();
}