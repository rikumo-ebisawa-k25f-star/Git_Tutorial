#include "Kuribo.h"
#include <DxLib.h>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <cmath>

Kuribo::Kuribo()
    : chipSize(0.0f),
    seStepOnHandle(-1),
    seKickHandle(-1)
{
    for (int i = 0; i < 3; i++)
        kuriboHandles[i] = -1;

    for (int i = 0; i < 4; i++)
        nokonokoHandles[i] = -1;

    for (int i = 0; i < 2; i++)
        nokonokoShellHandles[i] = -1;
}

Kuribo::~Kuribo()
{
    Clear();
}

// 初期化
bool Kuribo::Init(
    const char* enemyFile,
    const char* blockFile,
    float chipSize)
{
    Clear();

    this->chipSize = chipSize;

    // 効果音
    seStepOnHandle =
        LoadSoundMem("assets/assets/Sounds/SE_StepOn.wav");

    seKickHandle =
        LoadSoundMem("assets/assets/Sounds/SE_Kick.wav");

    // クリボー画像
    LoadDivGraph(
        "assets/assets/Images/Enemy/kuribo.png",
        3, 3, 1, 32, 32,
        kuriboHandles
    );

    // ノコノコ画像
    int nokoW = 0;
    int nokoH = 64;

    int tempHandle =
        LoadGraph("assets/assets/Images/Enemy/nokonoko.png");

    if (tempHandle != -1)
    {
        GetGraphSize(tempHandle, &nokoW, &nokoH);
        DeleteGraph(tempHandle);

        LoadDivGraph(
            "assets/assets/Images/Enemy/nokonoko.png",
            2, 2, 1,
            nokoW / 2, nokoH,
            nokonokoHandles
        );
    }

    // ノコノコの甲羅画像
    // 左：転がる甲羅
    // 右：停止した甲羅
    LoadDivGraph(
        "assets/assets/Images/Enemy/nokonoko_revival.png",
        2, 2, 1, 32, 32,
        nokonokoShellHandles
    );

    // 敵CSV
    std::ifstream enemyCsv(enemyFile);

    if (!enemyCsv.is_open())
        return false;

    // ブロックCSV
    std::ifstream blockCsvStream(blockFile);

    if (!blockCsvStream.is_open())
        return false;

    std::string line;

    // ブロックマップ読み込み
    while (std::getline(blockCsvStream, line))
    {
        std::stringstream ss(line);
        std::string cell;
        std::vector<int> row;

        while (std::getline(ss, cell, ','))
        {
            try
            {
                row.push_back(std::stoi(cell));
            }
            catch (...)
            {
                row.push_back(0);
            }
        }

        blockMap.push_back(row);
    }

    // 敵の配置
    int y = 0;

    while (std::getline(enemyCsv, line))
    {
        std::stringstream ss(line);
        std::string cell;
        int x = 0;

        while (std::getline(ss, cell, ','))
        {
            int id = 0;

            try
            {
                id = std::stoi(cell);
            }
            catch (...)
            {
                id = 0;
            }

            // 88：クリボー
            // 55：ノコノコ
            if (id == 88 || id == 55)
            {
                int groundY = -1;

                // 敵の下にある地面を探す
                for (int by = y; by < (int)blockMap.size(); by++)
                {
                    if (x < (int)blockMap[by].size() &&
                        blockMap[by][x] != 0)
                    {
                        groundY = by;
                        break;
                    }
                }

                if (groundY == -1)
                {
                    groundY = y + 1;
                }

                EnemyData data;

                data.x = x * chipSize;

                // 敵の高さ
                data.height = (id == 55) ? nokoH : 32;
                data.normalHeight = data.height;

                // StageDataの描画位置に合わせる
                data.y = (groundY - 1) * chipSize - data.height;

                // 初期位置を保存
                data.startX = data.x;
                data.startY = data.y;

                data.vy = 0.0f;
                data.type = id;
                data.dir = -1;

                data.isActive = false;
                data.isDead = false;

                data.isSquashed = false;
                data.squashStartTime = 0;

                data.shellState = 0;
                data.shellStartTime = 0;

                // 落下アニメーション初期化
                data.isFalling = false;
                data.fallVy = 0.0f;
                data.fallAngle = 0.0f;

                enemyDataList.push_back(data);
            }

            x++;
        }

        y++;
    }

    return true;
}

// 敵を初期状態に戻す
void Kuribo::ResetEnemies()
{
    for (EnemyData& data : enemyDataList)
    {
        // 初期位置に戻す
        data.x = data.startX;
        data.y = data.startY;

        // 移動状態をリセット
        data.vy = 0.0f;
        data.dir = -1;

        // 出現状態をリセット
        data.isActive = false;
        data.isDead = false;

        // 踏みつけ状態をリセット
        data.isSquashed = false;
        data.squashStartTime = 0;

        // 甲羅状態をリセット
        data.shellState = 0;
        data.shellStartTime = 0;
        data.height = data.normalHeight;

        // 落下状態をリセット
        data.isFalling = false;
        data.fallVy = 0.0f;
        data.fallAngle = 0.0f;
    }
}

// 更新処理
void Kuribo::Update(float cameraX)
{
    const float SCREEN_WIDTH = 1024.0f;
    const float MOVE_SPEED = 0.5f;
    const float GRAVITY = 0.5f;
    const float MAX_FALL_SPEED = 10.0f;
    const float ENEMY_WIDTH = 32.0f;

    // 敵の移動・壁・地面との当たり判定
    for (EnemyData& data : enemyDataList)
    {
        if (data.isDead)
            continue;

        // 甲羅に当たって落下中
        if (data.isFalling)
        {
            // 下方向に加速
            data.fallVy += 0.25f;

            if (data.fallVy > 6.0f)
                data.fallVy = 6.0f;

            // 落下
            data.y += data.fallVy;

            // 横方向に弾かれる
            data.x += data.dir * 1.5f;

            // 回転
            data.fallAngle += 0.18f * data.dir;

            // 画面下まで落ちたら消す
            if (data.y > 768.0f)
            {
                data.isDead = true;
            }

            continue;
        }

        // 踏みつけアニメーション
        if (data.isSquashed)
        {
            if (GetNowCount() - data.squashStartTime >= 400)
            {
                data.isDead = true;
            }

            continue;
        }

        // 停止中の甲羅は5秒後にノコノコへ戻る
        if (data.type == 55 &&
            data.shellState == 1 &&
            GetNowCount() - data.shellStartTime >= 5000)
        {
            data.y -= data.normalHeight - 24;
            data.height = data.normalHeight;
            data.shellState = 0;
        }

        // 画面内に入ったら起動
        if (!data.isActive)
        {
            const float DETECT_MARGIN = 64.0f;

            if (data.x <= cameraX + SCREEN_WIDTH - DETECT_MARGIN &&
                data.x + ENEMY_WIDTH >= cameraX + DETECT_MARGIN)
            {
                data.isActive = true;
            }
        }

        if (!data.isActive)
            continue;

        // 横移動
        float moveSpeed = MOVE_SPEED;

        // 転がる甲羅
        if (data.type == 55 && data.shellState == 2)
        {
            moveSpeed = 1.5f;
        }
        // 停止中の甲羅
        else if (data.type == 55 && data.shellState == 1)
        {
            moveSpeed = 0.0f;
        }

        data.x += moveSpeed * data.dir;

        // 壁との当たり判定
        int topMapY =
            (int)((data.y + 4.0f) / chipSize) + 1;

        int bottomMapY =
            (int)((data.y + data.height - 4.0f) / chipSize) + 1;

        if (data.dir == -1)
        {
            // 左へ移動中
            int leftMapX = (int)(data.x / chipSize);
            bool hitWall = false;

            for (int my = topMapY; my <= bottomMapY; my++)
            {
                if (my >= 0 &&
                    my < (int)blockMap.size() &&
                    leftMapX >= 0 &&
                    leftMapX < (int)blockMap[my].size() &&
                    blockMap[my][leftMapX] != 0)
                {
                    hitWall = true;
                    break;
                }
            }

            if (hitWall)
            {
                data.x = (leftMapX + 1) * chipSize;
                data.dir = 1;
            }
        }
        else if (data.dir == 1)
        {
            // 右へ移動中
            int rightMapX =
                (int)((data.x + ENEMY_WIDTH) / chipSize);

            bool hitWall = false;

            for (int my = topMapY; my <= bottomMapY; my++)
            {
                if (my >= 0 &&
                    my < (int)blockMap.size() &&
                    rightMapX >= 0 &&
                    rightMapX < (int)blockMap[my].size() &&
                    blockMap[my][rightMapX] != 0)
                {
                    hitWall = true;
                    break;
                }
            }

            if (hitWall)
            {
                data.x = rightMapX * chipSize - ENEMY_WIDTH;
                data.dir = -1;
            }
        }

        // 重力
        data.vy += GRAVITY;

        if (data.vy > MAX_FALL_SPEED)
        {
            data.vy = MAX_FALL_SPEED;
        }

        data.y += data.vy;

        // 足元の地面判定
        if (data.vy >= 0.0f)
        {
            float footY = data.y + data.height;

            int mapY = (int)(footY / chipSize) + 1;

            int leftMapX =
                (int)((data.x + 4.0f) / chipSize);

            int rightMapX =
                (int)((data.x + 28.0f) / chipSize);

            if (mapY >= 0 &&
                mapY < (int)blockMap.size())
            {
                bool isGroundLeft =
                    (leftMapX >= 0 &&
                        leftMapX < (int)blockMap[mapY].size() &&
                        blockMap[mapY][leftMapX] != 0);

                bool isGroundRight =
                    (rightMapX >= 0 &&
                        rightMapX < (int)blockMap[mapY].size() &&
                        blockMap[mapY][rightMapX] != 0);

                if (isGroundLeft || isGroundRight)
                {
                    data.y = (mapY - 1) * chipSize - data.height;
                    data.vy = 0.0f;
                }
            }
        }
    }

    // 転がる甲羅と敵の当たり判定
    for (EnemyData& shell : enemyDataList)
    {
        if (shell.isDead || !shell.isActive)
            continue;

        if (shell.type != 55 || shell.shellState != 2)
            continue;

        for (EnemyData& target : enemyDataList)
        {
            if (&shell == &target)
                continue;

            if (target.isDead ||
                !target.isActive ||
                target.isSquashed ||
                target.isFalling)
                continue;

            float shellLeft = shell.x + 2.0f;
            float shellRight = shell.x + 30.0f;
            float shellTop = shell.y + 4.0f;
            float shellBottom = shell.y + shell.height;

            float targetLeft = target.x + 4.0f;
            float targetRight = target.x + 28.0f;
            float targetTop = target.y + 4.0f;
            float targetBottom = target.y + target.height;

            if (shellLeft < targetRight &&
                shellRight > targetLeft &&
                shellTop < targetBottom &&
                shellBottom > targetTop)
            {
                if (target.type == 88)
                {
                    // クリボーを落下状態にする
                    target.isFalling = true;

                    // 少し上方向へ弾いてから落下させる
                    target.fallVy = -2.5f;
                    target.fallAngle = 0.0f;

                    // 甲羅の進行方向へ弾く
                    target.dir = shell.dir;
                }
                else
                {
                    target.isDead = true;
                }
            }
        }
    }

    // クリボー同士の当たり判定
    for (int i = 0; i < (int)enemyDataList.size(); i++)
    {
        for (int j = i + 1; j < (int)enemyDataList.size(); j++)
        {
            EnemyData& enemy1 = enemyDataList[i];
            EnemyData& enemy2 = enemyDataList[j];

            if (enemy1.isDead || enemy2.isDead)
                continue;

            if (enemy1.isSquashed || enemy2.isSquashed)
                continue;

            if (enemy1.isFalling || enemy2.isFalling)
                continue;

            if (!enemy1.isActive || !enemy2.isActive)
                continue;

            // クリボー同士だけ判定
            if (enemy1.type != 88 || enemy2.type != 88)
                continue;

            float e1Left = enemy1.x + 4.0f;
            float e1Right = enemy1.x + ENEMY_WIDTH - 4.0f;
            float e1Top = enemy1.y + 4.0f;
            float e1Bottom = enemy1.y + enemy1.height - 4.0f;

            float e2Left = enemy2.x + 4.0f;
            float e2Right = enemy2.x + ENEMY_WIDTH - 4.0f;
            float e2Top = enemy2.y + 4.0f;
            float e2Bottom = enemy2.y + enemy2.height - 4.0f;

            bool hitY =
                e1Top < e2Bottom && e1Bottom > e2Top;

            bool hitX =
                e1Left < e2Right && e1Right > e2Left;

            if (hitX && hitY)
            {
                if (enemy1.x < enemy2.x)
                {
                    float overlap = e1Right - e2Left;

                    enemy1.x -= overlap / 2.0f;
                    enemy2.x += overlap / 2.0f;

                    enemy1.dir = -1;
                    enemy2.dir = 1;
                }
                else
                {
                    float overlap = e2Right - e1Left;

                    enemy2.x -= overlap / 2.0f;
                    enemy1.x += overlap / 2.0f;

                    enemy2.dir = -1;
                    enemy1.dir = 1;
                }
            }
        }
    }
}

// 描画処理
void Kuribo::Draw(float cameraX)
{
    for (const EnemyData& data : enemyDataList)
    {
        if (data.isDead)
            continue;

        int screenX = (int)(data.x - cameraX);
        int screenY = (int)data.y;

        if (screenX < -32 || screenX > 1024)
            continue;

        // 甲羅に当たって落下中のクリボー
        if (data.isFalling)
        {
            int animIndex = (GetNowCount() / 300) % 2;
            int handle = kuriboHandles[animIndex];nokonokoHandles[animIndex];

            if (handle != -1)
            {
                DrawRotaGraph(
                    screenX + 16,
                    screenY + 16,
                    1.0,
                    data.fallAngle,
                    handle,
                    TRUE
                );
            }

            continue;
        }

        // ノコノコの甲羅
        if (data.type == 55 && data.shellState != 0)
        {
            int handle = -1;

            if (data.shellState == 1)
            {
                handle = nokonokoShellHandles[1];
            }
            else if (data.shellState == 2)
            {
                handle = nokonokoShellHandles[0];
            }

            if (handle != -1)
            {
                double angle = 0.0;

                // 停止中の甲羅は3秒経過後から2秒間ぐらぐら揺れる
                if (data.shellState == 1)
                {
                    int elapsed =
                        GetNowCount() - data.shellStartTime;

                    if (elapsed >= 3000 && elapsed < 5000)
                    {
                        angle =
                            sin((elapsed - 3000) * 0.035) * 0.18;
                    }
                }

                DrawRotaGraph(
                    screenX + 16,
                    screenY + 8,
                    1.0,
                    angle,
                    handle,
                    TRUE
                );
            }

            continue;
        }

        // アニメーション
        int animIndex =
            data.isActive ? ((GetNowCount() / 300) % 2) : 0;

        int handle =
            (data.type == 88)
            ? kuriboHandles[animIndex]
            : nokonokoHandles[animIndex];

        // 踏みつけられたクリボー
        if (data.isSquashed)
        {
            int squashY = screenY + data.height - 12;

            DrawExtendGraph(
                screenX,
                squashY,
                screenX + 32,
                screenY + data.height,
                handle,
                TRUE
            );
        }
        else if (data.dir == -1)
        {
            DrawGraph(
                screenX,
                screenY,
                handle,
                TRUE
            );
        }
        else
        {
            DrawTurnGraph(
                screenX,
                screenY,
                handle,
                TRUE
            );
        }
    }
}

// 解放処理
void Kuribo::Clear()
{
    enemyDataList.clear();
    blockMap.clear();

    for (int i = 0; i < 3; i++)
    {
        if (kuriboHandles[i] != -1)
        {
            DeleteGraph(kuriboHandles[i]);
            kuriboHandles[i] = -1;
        }
    }

    for (int i = 0; i < 4; i++)
    {
        if (nokonokoHandles[i] != -1)
        {
            DeleteGraph(nokonokoHandles[i]);
            nokonokoHandles[i] = -1;
        }
    }

    for (int i = 0; i < 2; i++)
    {
        if (nokonokoShellHandles[i] != -1)
        {
            DeleteGraph(nokonokoShellHandles[i]);
            nokonokoShellHandles[i] = -1;
        }
    }

    // 効果音を解放
    if (seStepOnHandle != -1)
    {
        StopSoundMem(seStepOnHandle);
        DeleteSoundMem(seStepOnHandle);
        seStepOnHandle = -1;
    }

    if (seKickHandle != -1)
    {
        StopSoundMem(seKickHandle);
        DeleteSoundMem(seKickHandle);
        seKickHandle = -1;
    }
}

/// プレイヤーとの当たり判定
// 戻り値：0=接触なし、1=踏んだ・甲羅を蹴った、2=ダメージ
int Kuribo::CheckPlayerCollision(
    float playerX,
    float playerY,
    int playerW,
    int playerH,
    float& playerVy,
    bool isStarInvincible)
{
    // -----------------------------------
    // 停止中の甲羅との接触を最優先で判定
    // -----------------------------------
    for (EnemyData& data : enemyDataList)
    {
        if (data.isDead ||
            !data.isActive ||
            data.isFalling ||
            data.type != 55 ||
            data.shellState != 1)
        {
            continue;
        }

        float eLeft = data.x + 4.0f;
        float eRight = data.x + 28.0f;
        float eTop = data.y + 4.0f;
        float eBottom = data.y + data.height;

        float pLeft = playerX + 4.0f;
        float pRight = playerX + playerW - 4.0f;
        float pTop = playerY + 4.0f;
        float pBottom = playerY + playerH;

        if (pLeft < eRight &&
            pRight > eLeft &&
            pTop < eBottom &&
            pBottom > eTop)
        {
            bool stomp =
                playerVy > 0.0f &&
                (pBottom - playerVy) <=
                (data.y + data.height * 0.5f);

            // 真上から踏んだ場合は転がす
            if (stomp)
            {
                float playerCenter =
                    playerX + playerW * 0.5f;

                float shellCenter =
                    data.x + 16.0f;

                data.dir =
                    (playerCenter >= shellCenter) ? 1 : -1;

                data.shellState = 2;
                data.shellStartTime = GetNowCount();

                playerVy = -8.0f;

                if (seKickHandle != -1)
                {
                    PlaySoundMem(
                        seKickHandle,
                        DX_PLAYTYPE_BACK
                    );
                }

                return 1;
            }

            // 横から触れた場合はダメージなし
            // 甲羅を蹴って転がす
            data.shellState = 2;

            data.dir =
                (playerX + playerW * 0.5f <
                    data.x + 16.0f) ? 1 : -1;

            data.shellStartTime = GetNowCount();

            if (seKickHandle != -1)
            {
                PlaySoundMem(
                    seKickHandle,
                    DX_PLAYTYPE_BACK
                );
            }

            return 1;
        }
    }

    // -----------------------------------
    // 通常の敵との当たり判定
    // -----------------------------------
    for (EnemyData& data : enemyDataList)
    {
        if (data.isDead ||
            !data.isActive ||
            data.isSquashed ||
            data.isFalling)
        {
            continue;
        }

        float eLeft = data.x + 4.0f;
        float eRight = data.x + 28.0f;
        float eTop = data.y + 4.0f;
        float eBottom = data.y + data.height;

        float pLeft = playerX + 4.0f;
        float pRight = playerX + playerW - 4.0f;
        float pTop = playerY + 4.0f;
        float pBottom = playerY + playerH;

        if (pLeft < eRight &&
            pRight > eLeft &&
            pTop < eBottom &&
            pBottom > eTop)
        {
            if (isStarInvincible)
            {
                data.isFalling = true;
                data.fallVy = -2.5f;
                data.fallAngle = 0.0f;
                data.dir = (playerX + playerW * 0.5f < data.x + 16.0f) ? 1 : -1;

                if (seKickHandle != -1)
                {
                    PlaySoundMem(seKickHandle, DX_PLAYTYPE_BACK);
                }

                return 0; // マリオは跳ね返らずにそのまま走り抜ける！
            }
            bool stomp =
                playerVy > 0.0f &&
                (pBottom - playerVy) <=
                (data.y + data.height * 0.5f);

            // クリボー
            if (data.type == 88)
            {
                if (stomp)
                {
                    data.isSquashed = true;
                    data.squashStartTime = GetNowCount();

                    playerVy = -8.0f;

                    if (seStepOnHandle != -1)
                    {
                        PlaySoundMem(
                            seStepOnHandle,
                            DX_PLAYTYPE_BACK
                        );
                    }

                    return 1;
                }

                return 2;
            }

            // ノコノコ
            if (data.type == 55)
            {
                // 通常のノコノコを踏む
                if (data.shellState == 0 && stomp)
                {
                    data.shellState = 1;
                    data.shellStartTime = GetNowCount();

                    data.y += data.normalHeight - 24;
                    data.height = 24;

                    playerVy = -8.0f;

                    if (seStepOnHandle != -1)
                    {
                        PlaySoundMem(
                            seStepOnHandle,
                            DX_PLAYTYPE_BACK
                        );
                    }

                    return 1;
                }

                // 転がる甲羅に上または斜め上から接触すると停止
                if (data.shellState == 2 &&
                    playerVy > 0.0f &&
                    (pBottom - playerVy) <= eTop + 12.0f)
                {
                    data.shellState = 1;
                    data.shellStartTime = GetNowCount();

                    playerVy = -8.0f;

                    if (seStepOnHandle != -1)
                    {
                        PlaySoundMem(
                            seStepOnHandle,
                            DX_PLAYTYPE_BACK
                        );
                    }

                    return 1;
                }

                // 転がる甲羅に横から触れた
                if (data.shellState == 2)
                {
                    return 2;
                }
            }
        }
    }

    return 0;
}