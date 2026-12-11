
#include "DxLib.h"
#include "InGameScene.h"

#include "../File/StageData.h"
#include "../Actor/Player/Mario.h"
#include "../Actor/Enemy/Kuribo.h"

#include <fstream>
#include <sstream>
#include <string>
#include "../Input/InputManager.h"

static int s_cameraX = 0;
static std::vector<Item> s_items;
static int s_mushroomHandle = -1;
static int s_1upHandle = -1; 
static int s_flowerHandle[4] = { -1, -1, -1, -1 };
static int s_starHandle[4] = { -1, -1, -1, -1 };
static int s_coinHandles[4] = { -1, -1, -1, -1 };
static bool s_prevKeyK = false;
static bool s_prevKeySpace = false;
static StageData s_stage;
static Mario* s_pMario = nullptr;
static Kuribo s_kuribo;
static bool s_isGoal = false;
static int s_goalTimer = 0;
static bool s_isUnderground = false;
static int s_starInvincibleEndTime = 0;
// BGM
static int s_bgmHandle = -1;

// ゴール時の音の進行状態
static int s_goalSoundStep = 0;

// 死亡時の音の進行状態
// 0: 未開始
// 1: SE_TOUCH再生中
// 2: SE_GAMEOVER再生中
// 3: 再生終了
static int s_deathSoundStep = 0;

// 効果音
enum SoundID
{
    SE_COIN,
    SE_1UP,
    SE_FIREWORKS,
    SE_BLOCK,
    SE_BLOCKBREAK,
    SE_DEATH,
    SE_DEGENERATION,
    SE_FIREBALL,
    SE_GAMEOVER,
    SE_GOAL,
    SE_HITPIPE,
    SE_ITEMAPPEARANCE,
    SE_KICK,
    SE_MINIJUMP,
    SE_PIPEIN,
    SE_POLETOUCH,
    SE_POWERUP,
    SE_STAR,
    SE_STEPON,
    SE_SUPERJUMP,
    SE_TOUCH,
    SE_MAX
};

static int s_seHandles[SE_MAX] =
{
    -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1,
    -1
};

// 効果音の読み込み
static void LoadSE()
{
    const char* soundFiles[SE_MAX] =
    {
        "assets/assets/Sounds/SE_CoinPickUp.wav",
        "assets/assets/Sounds/SE_1Up.wav",
        "assets/assets/Sounds/SE_6ConsecutiveFireworks.wav",
        "assets/assets/Sounds/SE_Block.wav",
        "assets/assets/Sounds/SE_BlockBreak.wav",
        "assets/assets/Sounds/SE_Death.wav",
        "assets/assets/Sounds/SE_Degeneration.wav",
        "assets/assets/Sounds/SE_FireBall.wav",
        "assets/assets/Sounds/SE_GameOver.wav",
        "assets/assets/Sounds/SE_Goal.wav",
        "assets/assets/Sounds/SE_HitPipe.wav",
        "assets/assets/Sounds/SE_ItemAppearance.wav",
        "assets/assets/Sounds/SE_Kick.wav",
        "assets/assets/Sounds/SE_MiniJump.wav",
        "assets/assets/Sounds/SE_PipeIn.wav",
        "assets/assets/Sounds/SE_PoleTouch.wav",
        "assets/assets/Sounds/SE_PowerUp.wav",
        "assets/assets/Sounds/SE_Star.wav",
        "assets/assets/Sounds/SE_StepOn.wav",
        "assets/assets/Sounds/SE_SuperJump.wav",
        "assets/assets/Sounds/SE_Touch.wav"
    };

    for (int i = 0; i < SE_MAX; i++)
    {
        if (s_seHandles[i] == -1)
        {
            s_seHandles[i] = LoadSoundMem(soundFiles[i]);
        }
    }
}

// 効果音の再生
static void PlaySE(SoundID id)
{
    if (s_seHandles[id] != -1)
    {
        PlaySoundMem(s_seHandles[id], DX_PLAYTYPE_BACK);
    }
}

// BGMを停止
static void StopBGM()
{
    if (s_bgmHandle != -1 &&
        CheckSoundMem(s_bgmHandle) != 0)
    {
        StopSoundMem(s_bgmHandle);
    }
}

// BGMを再生
static void PlayBGM()
{
    if (s_bgmHandle != -1 &&
        CheckSoundMem(s_bgmHandle) == 0)
    {
        PlaySoundMem(s_bgmHandle, DX_PLAYTYPE_LOOP);
    }
}

// 死亡時の音を開始
static void StartDeathSound()
{
    StopBGM();

    s_deathSoundStep = 1;

    PlaySE(SE_TOUCH);
}

// 音の再生状態を更新
static void UpdateSoundSequence()
{
    // ゴール時の音
    if (s_goalSoundStep == 1)
    {
        if (s_seHandles[SE_POLETOUCH] == -1 ||
            CheckSoundMem(s_seHandles[SE_POLETOUCH]) == 0)
        {
            PlaySE(SE_GOAL);
            s_goalSoundStep = 2;
        }
    }

    // 死亡時の音
    if (s_deathSoundStep == 1)
    {
        if (s_seHandles[SE_TOUCH] == -1 ||
            CheckSoundMem(s_seHandles[SE_TOUCH]) == 0)
        {
            PlaySE(SE_GAMEOVER);
            s_deathSoundStep = 2;
        }
    }
    else if (s_deathSoundStep == 2)
    {
        if (s_seHandles[SE_GAMEOVER] == -1 ||
            CheckSoundMem(s_seHandles[SE_GAMEOVER]) == 0)
        {
            s_deathSoundStep = 3;
        }
    }
}


static const int ENTRANCE_PIPE_MIN_X = 59; // 4つ目の土管の左端（
static const int ENTRANCE_PIPE_MAX_X = 60;
static const int EXIT_PIPE_X = 169;        // 地上へ戻る出口土管の列

//マリオの死亡状態
static bool s_isMarioDead = false;

//マリオの無敵時間終了時刻
static int s_marioInvincibleEndTime = 0;

static void CheckCollision();

static ItemType GetItemTypeFromBlock(int chipX, int chipY)
{
    if (chipX == 23 && chipY == 10)
    {
        return ItemType::Mushroom;
    }
    if (chipX == 66 && chipY == 9)
    {
        return ItemType::OneUp;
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

// 地下のコインCSVを読み込む
static void LoadUndergroundCoins()
{
    std::ifstream file(
        "assets/assets/Data/UndergroundCoin.csv"
    );

    if (!file.is_open())
    {
        return;
    }

    std::string line;
    int row = 0;

    while (std::getline(file, line))
    {
        std::stringstream ss(line);
        std::string cell;
        int column = 0;

        while (std::getline(ss, cell, ','))
        {
            // UTF-8 BOM対策
            if (row == 0 && column == 0 &&
                cell.size() >= 3 &&
                (unsigned char)cell[0] == 0xEF &&
                (unsigned char)cell[1] == 0xBB &&
                (unsigned char)cell[2] == 0xBF)
            {
                cell.erase(0, 3);
            }

            if (!cell.empty())
            {
                int value = std::stoi(cell);

                // 80の場所にコインを配置
                if (value == 80)
                {
                    float coinX =
                        (float)(column * StageData::CHIP_SIZE);

                    // コインを1マス上に配置
                    float coinY =
                        (float)(row * StageData::CHIP_SIZE)
                        - StageData::CHIP_SIZE;

                    Item coin(
                        ItemType::Coin,
                        coinX,
                        coinY,
                        s_coinHandles[0]
                    );

                    // 地下に配置したコインは固定する
                    coin.SetFixedCoin(true);

                    s_items.push_back(coin);
                }
            }

            column++;
        }

        row++;
    }

    file.close();
}

#define SCREEN_WIDTH 512

//-------------------------------------------------
// 初期化
//-------------------------------------------------

bool InitInGameScene()
{
    s_cameraX = 0;
    s_items.clear();
    s_isUnderground = false;
    s_stage.SetUnderground(false);
    s_starInvincibleEndTime = 0;
    // 追加：死亡状態を初期化
    s_isMarioDead = false;

    // 追加：無敵時間を初期化
    s_marioInvincibleEndTime = 0;

    // ゴール・死亡音の状態を初期化
    s_goalSoundStep = 0;
    s_deathSoundStep = 0;

    // SPACEキーの入力状態を初期化
    s_prevKeySpace = false;

    // BGMを読み込む
    if (s_bgmHandle == -1)
    {
        s_bgmHandle = LoadSoundMem(
            "assets/assets/Sounds/BGM_MarioGround.wav"
        );
    }

    // BGMをループ再生
    if (s_bgmHandle != -1 && CheckSoundMem(s_bgmHandle) == 0)
    {
        PlaySoundMem(s_bgmHandle, DX_PLAYTYPE_LOOP);
    }

    // 効果音を読み込む
    LoadSE();

    s_mushroomHandle = LoadGraph("assets/assets/Images/Item/mushroom.png");
    s_1upHandle = LoadGraph("assets/assets/Images/Item/1up_mushroom.png");
    LoadDivGraph("assets/assets/Images/Item/flower.png", 4, 4, 1, 32, 32, s_flowerHandle);
    LoadDivGraph("assets/assets/Images/Item/star.png", 4, 4, 1, 32, 32, s_starHandle); // 
    LoadDivGraph("assets/assets/Images/Item/coin.png", 4, 4, 1, 32, 32, s_coinHandles);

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
    // 入力状態を更新（毎フレーム1回）
    InputManager::Update();

    
    s_stage.UpdateMap();

    // ゴール・死亡時の音の順番を更新
    UpdateSoundSequence();

    // SPACEキーが新しく押されたか判定
    bool currentKeySpace = (CheckHitKey(KEY_INPUT_SPACE) != 0);
    bool spacePressed = currentKeySpace && !s_prevKeySpace;
    s_prevKeySpace = currentKeySpace;

    static int s_coinAnimTimer = 0;
    s_coinAnimTimer++;
    static int s_starAnimTimer = 0;
    s_starAnimTimer++;
    static int s_flowerAnimTimer = 0;
    s_flowerAnimTimer++;

    int coinFrame = (s_coinAnimTimer / 10) % 4;
    int flowerFrame = (s_flowerAnimTimer / 25) % 4;
    int starFrame = (s_starAnimTimer / 5) % 4;
    bool currentKeyK = (CheckHitKey(KEY_INPUT_K) != 0);

    if (currentKeyK && !s_prevKeyK)
    {
        s_items.emplace_back(ItemType::Mushroom, (float)s_cameraX + 200.0f, 200.0f, s_mushroomHandle);
    }

    s_prevKeyK = currentKeyK;

    for (auto& item : s_items)
    {
        item.Update(1.0f / 60.0f, s_stage);

        if (item.GetType() == ItemType::Coin)
        {
            item.SetGraphHandle(s_coinHandles[coinFrame]);
        }

        if (item.GetType() == ItemType::Flower)
        {
            item.SetGraphHandle(s_flowerHandle[flowerFrame]);
        }
        if (item.GetType() == ItemType::star)
        {
            item.SetGraphHandle(s_starHandle[starFrame]);
        }
    }

    if (s_pMario)
    {
        // 1. ゴール演出中
        if (s_isGoal)
        {
            s_goalTimer++;

            // 地面に着地しているか判定
            int centerX = (int)(s_pMario->GetX() / StageData::CHIP_SIZE);
            int footY = (int)((s_pMario->GetY() + 2) / StageData::CHIP_SIZE);
            bool onGround = s_stage.IsSolidBlock(centerX, footY);

            // 【ステップ1】まだ地面に着いていない → ポールを滑り降りる
            if (!onGround)
            {
                s_pMario->SetVX(0.0f);
                s_pMario->SetVY(3.0f);
                s_pMario->SetPos(s_pMario->GetX(), s_pMario->GetY() + 3.0f);
                s_goalTimer = 1;
            }
            // 【ステップ2】地面に着地した！
            else
            {
                s_pMario->SetPos(s_pMario->GetX(), (float)(footY * StageData::CHIP_SIZE));
                s_pMario->SetVY(0.0f);
                s_pMario->SetGround(true);

                // 着地してから0.5秒（30フレーム）後から、お城に向かって自動で右へ歩く
                if (s_goalTimer >= 30 && s_goalTimer < 110)
                {
                    float walkSpeed = 2.0f;
                    s_pMario->SetVX(walkSpeed);
                    s_pMario->SetPos(s_pMario->GetX() + walkSpeed, s_pMario->GetY());
                }
                // 【ステップ3】お城の入り口に到着
                else if (s_goalTimer >= 110)
                {
                    s_pMario->SetVX(0.0f);

                    // ゴール演出が終わったらSPACEキー入力を待つ
                    if (s_goalTimer >= 280)
                    {
                        if (spacePressed)
                        {
                            // クリア音を停止
                            if (s_seHandles[SE_GOAL] != -1 &&
                                CheckSoundMem(s_seHandles[SE_GOAL]) != 0)
                            {
                                StopSoundMem(s_seHandles[SE_GOAL]);
                            }

                            // ポールタッチ音も停止
                            if (s_seHandles[SE_POLETOUCH] != -1 &&
                                CheckSoundMem(s_seHandles[SE_POLETOUCH]) != 0)
                            {
                                StopSoundMem(s_seHandles[SE_POLETOUCH]);
                            }

                            // リスポーン
                            InitInGameScene();
                            s_isGoal = false;
                            s_goalTimer = 0;
                        }
                    }
                }
            }
        }
        // 2. 通常プレイ中（生存中）
        else if (!s_isMarioDead)
        {
            s_pMario->Update();

            CheckCollision();

            // ゴールポール（ID: 21, 22）との接触判定
            int centerChipX = (int)(s_pMario->GetX() / StageData::CHIP_SIZE);
            int bodyMidChipY = (int)((s_pMario->GetY() - s_pMario->GetHeight() / 2.0f) / StageData::CHIP_SIZE);

            int bgId = s_stage.GetBgChip(centerChipX, bodyMidChipY);
            int blockId = s_stage.GetBlockChip(centerChipX, bodyMidChipY);

            if (bgId == 21 || bgId == 22 || blockId == 21 || blockId == 22)
            {
                s_isGoal = true;
                s_goalTimer = 0;
                s_pMario->SetVX(0.0f);
                s_pMario->SetVY(0.0f);

                // BGMを停止
                StopBGM();

                // ポールタッチ音を再生
                PlaySE(SE_POLETOUCH);

                // 次の音を待つ
                s_goalSoundStep = 1;
            }
        }
        // 3. 死亡演出中
        else
        {
            float deathVy = s_pMario->GetVY();

            deathVy += 0.3f;

            s_pMario->SetVY(deathVy);

            s_pMario->SetPos(
                s_pMario->GetX(),
                s_pMario->GetY() + deathVy);
        }

        if (!s_isUnderground)
        {
            s_kuribo.Update((float)s_cameraX);
        }

        // ==========================================
        // 地下へのワープ・帰還判定
        // ==========================================
        if (s_pMario && !s_isMarioDead && !s_isGoal)
        {
            int centerChipX = (int)(s_pMario->GetX() / StageData::CHIP_SIZE);

            if (!s_isUnderground)
            {
                // 土管の上で「Sキー」または「下キー」を押したら地下へワープ
                if (CheckHitKey(KEY_INPUT_S) != 0 || CheckHitKey(KEY_INPUT_DOWN) != 0)
                {
                    int footY = (int)((s_pMario->GetY() + 2) / StageData::CHIP_SIZE);
                    int underBlockId = s_stage.GetBlockChip(centerChipX, footY);

                    if ((underBlockId == 7 || underBlockId == 9) &&
                        centerChipX >= ENTRANCE_PIPE_MIN_X && centerChipX <= ENTRANCE_PIPE_MAX_X)
                    {
                        // 土管に入る音
                        PlaySE(SE_PIPEIN);

                        s_isUnderground = true;
                        s_stage.SetUnderground(true);

                        // 地下CSVを読み込む
                        s_stage.LoadBgCSV("assets/assets/Data/UndergroundBg.csv");
                        s_stage.LoadBlockCSV("assets/assets/Data/UndergroundBlock.csv");

                        // 地下のスタート地点へ移動
                        s_pMario->SetPos(64.0f, 64.0f);
                        s_pMario->SetVX(0.0f);
                        s_pMario->SetVY(0.0f);
                        s_items.clear();

                        // 地下のコインCSVを読み込む
                        LoadUndergroundCoins();
                    }
                }
            }
            else
            {
                // 地下の出口土管に触れて「Dキー」または「右キー」を押したら地上へ戻る
                if (CheckHitKey(KEY_INPUT_D) != 0 || CheckHitKey(KEY_INPUT_RIGHT) != 0)
                {
                    if (s_pMario->GetX() + 16.0f >= (float)(13 * StageData::CHIP_SIZE))
                    {
                        // 土管から出る音
                        PlaySE(SE_PIPEIN);

                        s_isUnderground = false;
                        s_stage.SetUnderground(false);

                        // 地上のCSVに戻す
                        s_stage.LoadBgCSV("assets/assets/Data/BackGroundData (1).csv");
                        s_stage.LoadBlockCSV("assets/assets/Data/BlockData.csv");

                        // 地上の出口土管の上へ移動
                        float exitX = (float)(EXIT_PIPE_X * StageData::CHIP_SIZE + 16);
                        float exitY = (float)(10 * StageData::CHIP_SIZE);
                        s_pMario->SetPos(exitX, exitY);
                        s_pMario->SetVX(0.0f);
                        s_pMario->SetVY(0.0f);
                        s_items.clear();
                    }
                }
            }
        }

        // 奈落に落ちた場合または死亡後に落下した場合
        if (s_pMario->GetY() > 600)
        {
            // 奈落に落ちて、まだ死亡状態でなければ
            if (!s_isMarioDead)
            {
                s_isMarioDead = true;

                // 死亡時の音を開始
                StartDeathSound();
            }

            // ゲームオーバー音が終わるまでリスポーンしない
            if (s_deathSoundStep < 3)
            {
                // 音が終わるまで待つ
            }
            else
            {
                // ★ここ（リスポーン確定時）にブロックとアイテムのリセットを入れる！
                s_isUnderground = false;
                s_stage.SetUnderground(false);
                s_stage.LoadBgCSV("assets/assets/Data/BackGroundData (1).csv");
                s_stage.LoadBlockCSV("assets/assets/Data/BlockData.csv");
                s_items.clear();

                // ゲームオーバー音が終わったらリスポーン
                float respawnX = 100.0f;
                float respawnY = 100.0f;

                int chipX = (int)(respawnX / StageData::CHIP_SIZE);
                int leftX = (int)((respawnX - 12.0f) / StageData::CHIP_SIZE);
                int rightX = (int)((respawnX + 12.0f) / StageData::CHIP_SIZE);

                for (int y = (int)(respawnY / StageData::CHIP_SIZE); y < 100; y++)
                {
                    if (s_stage.IsSolidBlock(leftX, y) ||
                        s_stage.IsSolidBlock(chipX, y) ||
                        s_stage.IsSolidBlock(rightX, y))
                    {
                        respawnY = (float)(y * StageData::CHIP_SIZE);
                        break;
                    }
                }

                // マリオの位置をリセット
                s_pMario->SetPos(respawnX, respawnY);

                // チビマリオに戻す
                s_pMario->SetMarioState(Mario::SMALL_MARIO);

                // 移動速度をリセット
                s_pMario->SetVX(0.0f);
                s_pMario->SetVY(0.0f);

                // 接地状態にする
                s_pMario->SetGround(true);

                // 敵を初期位置に戻す
                s_kuribo.ResetEnemies();

                // 死亡状態を解除
                s_isMarioDead = false;

                // 無敵時間をリセット
                s_marioInvincibleEndTime = 0;

                // 死亡音の状態をリセット
                s_deathSoundStep = 0;

                // BGMを再開
                PlayBGM();

                // カメラを初期位置に戻す
                s_cameraX = 0;
            }
        }

        // カメラ追従
        s_cameraX = (int)s_pMario->GetX() - SCREEN_WIDTH / 2;

        if (s_cameraX < 0)
        {
            s_cameraX = 0;
        }

        int maxCameraX = StageData::MAP_WIDTH * StageData::CHIP_SIZE - SCREEN_WIDTH;

        if (s_cameraX > maxCameraX)
        {
            s_cameraX = maxCameraX;
        }
    }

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
        // ゴールしてお城に入った後（s_goalTimer >= 160）はマリオを描画しない
        if (!(s_isGoal && s_goalTimer >= 160))
        {
            int now = GetNowCount();
            if (now >= s_marioInvincibleEndTime || (now / 100) % 2 == 0)
            {
                s_pMario->Draw(s_cameraX);
            }
        }
    }
    if (s_pMario)
    {
        if (!(s_isGoal && s_goalTimer >= 160))
        {
            int now = GetNowCount();

            // スター無敵中はチカチカ色を変える
            if (now < s_starInvincibleEndTime)
            {
                int phase = (now / 50) % 3;
                if (phase == 0) SetDrawBright(255, 100, 100);      // 赤系
                else if (phase == 1) SetDrawBright(100, 255, 100); // 緑系
                else SetDrawBright(255, 255, 100);                 // 黄系

                s_pMario->Draw(s_cameraX);
                SetDrawBright(255, 255, 255); // 必ず元の色に戻す！
            }
            else if (now >= s_marioInvincibleEndTime || (now / 100) % 2 == 0)
            {
                s_pMario->Draw(s_cameraX);
            }
        }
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
                int targetChipX = (leftBlockID == 37) ? leftHeadX : rightHeadX;
                s_stage.StartBounce(targetChipX, headY + 1);

                ItemType spawnType = GetItemTypeFromBlock(targetChipX, headY + 1);

                // コイン入りブロックならコイン音
                if (spawnType == ItemType::Coin)
                {
                    PlaySE(SE_COIN);
                }
                else
                {
                    // アイテム入りブロックならブロック音とアイテム出現音
                    PlaySE(SE_BLOCK);
                    PlaySE(SE_ITEMAPPEARANCE);
                }

                // ブロックの1マス上の位置（ピクセル座標）を計算
                float spawnX = (float)(targetChipX * StageData::CHIP_SIZE);
                float spawnY = (float)((headY - 1) * StageData::CHIP_SIZE);

                // 種類ごとに画像ハンドルを選んで生成
                int handle = s_mushroomHandle;
                switch (spawnType)
                {
                case ItemType::Mushroom:
                    handle = s_mushroomHandle;
                    break;

                case ItemType::Flower:
                    handle = s_flowerHandle[0];
                    break;

                case ItemType::OneUp:
                    handle = s_1upHandle;
                    break;

                case ItemType::star:
                    handle = s_starHandle[0];
                    break;
                    break;

                case ItemType::Coin:
                default:
                    handle = s_coinHandles[0];
                    break;
                }

                s_items.emplace_back(spawnType, spawnX, spawnY, handle);
                s_stage.ChangeBlock(targetChipX, headY + 1, 38);
            }
            // ==========================================
            // レンガブロック（ID: 33）の処理
            // ==========================================
            if (leftBlockID == 33 || rightBlockID == 33)
            {
                int targetChipX = (leftBlockID == 33) ? leftHeadX : rightHeadX;
                ItemType brickItem = GetItemTypeFromBlock(targetChipX, headY + 1);

                // ★スター入りのレンガブロックだった場合
                if (brickItem == ItemType::star)
                {
                    s_stage.StartBounce(targetChipX, headY + 1);
                    s_stage.ChangeBlock(targetChipX, headY + 1, 38);

                    PlaySE(SE_BLOCK);
                    PlaySE(SE_ITEMAPPEARANCE);

                    float spawnX = (float)(targetChipX * StageData::CHIP_SIZE);
                    float spawnY = (float)((headY - 1) * StageData::CHIP_SIZE);
                    s_items.emplace_back(ItemType::star, spawnX, spawnY, s_starHandle[0]);
                }
                // スーパーマリオならレンガを破壊
                else if (s_pMario->IsSuperMario())
                {
                    if (leftBlockID == 33)
                    {
                        s_stage.BreakBlock(leftHeadX, headY);
                        PlaySE(SE_BLOCKBREAK);
                    }

                    if (rightBlockID == 33)
                    {
                        s_stage.BreakBlock(rightHeadX, headY);
                        PlaySE(SE_BLOCKBREAK);
                    }
                }
                else
                {
                    // チビマリオなら壊れずにポンッと揺れるだけ！
                    if (leftBlockID == 33)
                    {
                        s_stage.StartBounce(leftHeadX, headY + 1);
                        PlaySE(SE_BLOCK);
                    }

                    if (rightBlockID == 33)
                    {
                        s_stage.StartBounce(rightHeadX, headY + 1);
                        PlaySE(SE_BLOCK);
                    }
                }
            }
        } // ← ここで if (hitHead) を閉じる！

        // -----------------------------------
        // 隠しブロック判定（上昇中に下から叩いたときだけ反応）
        // -----------------------------------
        int hiddenLeftID = s_stage.GetBlockChip(leftHeadX, headY);
        int hiddenRightID = s_stage.GetBlockChip(rightHeadX, headY);

        if (hiddenLeftID == 39 || hiddenRightID == 39)
        {
            int targetChipX = (hiddenLeftID == 39) ? leftHeadX : rightHeadX;

            s_pMario->SetVY(0.0f);
            s_pMario->SetPos(
                s_pMario->GetX(),
                (float)((headY + 1) * StageData::CHIP_SIZE + s_pMario->GetHeight())
            );

            s_stage.ChangeBlock(targetChipX, headY + 1, 38);
            s_stage.StartBounce(targetChipX, headY + 1);

            PlaySE(SE_BLOCK);
            PlaySE(SE_ITEMAPPEARANCE);

            float spawnX = (float)(targetChipX * StageData::CHIP_SIZE);
            float spawnY = (float)((headY - 1) * StageData::CHIP_SIZE);

            s_items.emplace_back(ItemType::OneUp, spawnX, spawnY, s_1upHandle);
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

    // マリオの状態に合わせて当たり判定の高さを変更
    int playerHeight = s_pMario->GetHeight();

    float playerTop =
        s_pMario->GetY() - playerHeight;
    bool isStarInvincible = (GetNowCount() < s_starInvincibleEndTime);
    int collision = s_kuribo.CheckPlayerCollision(
        s_pMario->GetX() - 16.0f,
        playerTop,
        32,
        playerHeight,
        playerVy,
        isStarInvincible
    );

    // 踏みつけ成功
    if (collision == 1)
    {
        s_pMario->SetVY(playerVy);
    }
    // 横から敵に接触
    else if (collision == 2)
    {
        //スター無敵中ならダメージを受けずに敵を倒す！
            if (GetNowCount() < s_starInvincibleEndTime)
            {
                PlaySE(SE_KICK);
                // ※ここにクリボーを倒す処理を入れる
            }
        // ダメージ後の無敵時間中はダメージを受けない
        // 無敵時間中はダメージを受けない
            else if (GetNowCount() >= s_marioInvincibleEndTime)
        {
            // ファイアマリオならスーパーマリオに戻る
            if (s_pMario->marioState == Mario::FIRE_MARIO)
            {
                s_pMario->SetMarioState(Mario::SUPER_MARIO);

                // パワーダウン音
                PlaySE(SE_DEGENERATION);

                // 1.5秒間無敵にする
                s_marioInvincibleEndTime = GetNowCount() + 1500;

                // ダメージ時に少し跳ねる
                s_pMario->SetVY(-6.0f);
                s_pMario->SetVX(0.0f);
                s_pMario->SetGround(false);
            }
            // スーパーマリオならチビマリオに戻る
            else if (s_pMario->marioState == Mario::SUPER_MARIO)
            {
                s_pMario->SetMarioState(Mario::SMALL_MARIO);

                // パワーダウン音
                PlaySE(SE_DEGENERATION);

                // 1.5秒間無敵にする
                s_marioInvincibleEndTime = GetNowCount() + 1500;

                // ダメージ時に少し跳ねる
                s_pMario->SetVY(-6.0f);
                s_pMario->SetVX(0.0f);
                s_pMario->SetGround(false);
            }
            // チビマリオなら死亡
            else
            {
                // 死亡状態にする
                s_isMarioDead = true;

                // 死亡時の音を開始
                StartDeathSound();

                // 上方向に跳ねる
                s_pMario->SetVY(-8.0f);

                // 横方向の移動を止める
                s_pMario->SetVX(0.0f);
            }
        }
    }

    float marioLeft = s_pMario->GetX() - 16.0f;
    float marioRight = s_pMario->GetX() + 16.0f;
    float marioTop = s_pMario->GetY() - s_pMario->GetHeight();
    float marioBottom = s_pMario->GetY();

    for (auto& item : s_items)
    {
        if (!item.IsAlive()) continue;

        float itemLeft = item.GetX();
        float itemRight = item.GetX() + StageData::CHIP_SIZE;
        float itemTop = item.GetY();
        float itemBottom = item.GetY() + StageData::CHIP_SIZE;

        if (marioRight > itemLeft &&
            marioLeft < itemRight &&
            marioBottom > itemTop &&
            marioTop < itemBottom)
        {
            ItemType itemType = item.GetType();

            item.OnCollideWithPlayer();

            // コイン取得
            if (itemType == ItemType::Coin)
            {
                PlaySE(SE_COIN);
                continue;
            }

            switch (itemType)
            {
            case ItemType::Mushroom:
                // スーパーマリオ化などの処理
                if (!s_pMario->IsSuperMario())
                {
                    s_pMario->SetMarioState(Mario::SUPER_MARIO);

                    // パワーアップ音
                    PlaySE(SE_POWERUP);
                }
                break;
            case ItemType::OneUp:
                // 1UP音を鳴らす（残機変数がある場合はここで +1 する）
                PlaySE(SE_1UP);
                break;
            case ItemType::Flower:
                // ファイアマリオ化などの処理
                s_pMario->SetMarioState(Mario::FIRE_MARIO);

                // パワーアップ音
                PlaySE(SE_POWERUP);
                break;

            case ItemType::star:
                // 10秒間（10000ミリ秒）スター無敵にする
                s_starInvincibleEndTime = GetNowCount() + 10000;

                // スター取得音
                PlaySE(SE_STAR);
                break;

            default:
                break;
            }
        }
    }
}

//
// 終了
//

void FinalizeInGameScene()
{
    for (int i = 0; i < 4; ++i)
    {
        if (s_starHandle[i] != -1)
        {
            DeleteGraph(s_starHandle[i]);
            s_starHandle[i] = -1;
        }
    }
    if (s_1upHandle != -1)
    {
        DeleteGraph(s_1upHandle);
        s_1upHandle = -1;
    }
    // BGMを停止して解放
    if (s_bgmHandle != -1)
    {
        StopSoundMem(s_bgmHandle);
        DeleteSoundMem(s_bgmHandle);
        s_bgmHandle = -1;
    }

    // 効果音を解放
    for (int i = 0; i < SE_MAX; i++)
    {
        if (s_seHandles[i] != -1)
        {
            StopSoundMem(s_seHandles[i]);
            DeleteSoundMem(s_seHandles[i]);
            s_seHandles[i] = -1;
        }
    }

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
        DeleteGraph(s_mushroomHandle);
        s_mushroomHandle = -1;
    }

    s_items.clear();

    s_stage.UnloadMapImages();

    // 死亡状態をリセット
    s_isMarioDead = false;

    // 無敵時間をリセット
    s_marioInvincibleEndTime = 0;

    // 音の状態をリセット
    s_goalSoundStep = 0;
    s_deathSoundStep = 0;
}
