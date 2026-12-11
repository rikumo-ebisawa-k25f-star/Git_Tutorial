
#include "Kuribo.h"
#include <DxLib.h>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <cmath>

Kuribo::Kuribo() : chipSize(0.0f)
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

// ‰Šú‰»
bool Kuribo::Init(
    const char* enemyFile,
    const char* blockFile,
    float chipSize)
{
    Clear();

    this->chipSize = chipSize;

    // ƒNƒŠƒ{[‰æ‘œ
    LoadDivGraph(
        "assets/assets/Images/Enemy/kuribo.png",
        3, 3, 1, 32, 32,
        kuriboHandles
    );

    // ƒmƒRƒmƒR‰æ‘œ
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

    // ƒmƒRƒmƒR‚Ìb—…‰æ‘œ
    // ¶F“]‚ª‚éb—…
    // ‰EF’â~‚µ‚½b—…
    LoadDivGraph(
        "assets/assets/Images/Enemy/nokonoko_revival.png",
        2, 2, 1, 32, 32,
        nokonokoShellHandles
    );

    // “GCSV
    std::ifstream enemyCsv(enemyFile);

    if (!enemyCsv.is_open())
        return false;

    // ƒuƒƒbƒNCSV
    std::ifstream blockCsvStream(blockFile);

    if (!blockCsvStream.is_open())
        return false;

    std::string line;

    // ƒuƒƒbƒNƒ}ƒbƒv“Ç‚İ‚İ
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

    // “G‚Ì”z’u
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

            // 88FƒNƒŠƒ{[
            // 55FƒmƒRƒmƒR
            if (id == 88 || id == 55)
            {
                int groundY = -1;

                // “G‚Ì‰º‚É‚ ‚é’n–Ê‚ğ’T‚·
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

                // “G‚Ì‚‚³
                data.height = (id == 55) ? nokoH : 32;
                data.normalHeight = data.height;

                // StageData‚Ì•`‰æˆÊ’u‚É‡‚í‚¹‚é
                data.y = (groundY - 1) * chipSize - data.height;

                data.vy = 0.0f;
                data.type = id;
                data.dir = -1;

                data.isActive = false;
                data.isDead = false;

                data.isSquashed = false;
                data.squashStartTime = 0;

                data.shellState = 0;
                data.shellStartTime = 0;

                // —‰ºƒAƒjƒ[ƒVƒ‡ƒ“‰Šú‰»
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

// XVˆ—
void Kuribo::Update(float cameraX)
{
    const float SCREEN_WIDTH = 1024.0f;
    const float MOVE_SPEED = 0.5f;
    const float GRAVITY = 0.5f;
    const float MAX_FALL_SPEED = 10.0f;
    const float ENEMY_WIDTH = 32.0f;

    // “G‚ÌˆÚ“®E•ÇE’n–Ê‚Æ‚Ì“–‚½‚è”»’è
    for (EnemyData& data : enemyDataList)
    {
        if (data.isDead)
            continue;

        // b—…‚É“–‚½‚Á‚Ä—‰º’†
        if (data.isFalling)
        {
            // ‰º•ûŒü‚É‰Á‘¬
            data.fallVy += 0.25f;

            if (data.fallVy > 6.0f)
                data.fallVy = 6.0f;

            // —‰º
            data.y += data.fallVy;

            // ‰¡•ûŒü‚É’e‚©‚ê‚é
            data.x += data.dir * 1.5f;

            // ‰ñ“]
            data.fallAngle += 0.18f * data.dir;

            // ‰æ–Ê‰º‚Ü‚Å—‚¿‚½‚çÁ‚·
            if (data.y > 768.0f)
            {
                data.isDead = true;
            }

            continue;
        }

        // “¥‚İ‚Â‚¯ƒAƒjƒ[ƒVƒ‡ƒ“
        if (data.isSquashed)
        {
            if (GetNowCount() - data.squashStartTime >= 400)
            {
                data.isDead = true;
            }

            continue;
        }

        // ’â~’†‚Ìb—…‚Í5•bŒã‚ÉƒmƒRƒmƒR‚Ö–ß‚é
        if (data.type == 55 &&
            data.shellState == 1 &&
            GetNowCount() - data.shellStartTime >= 5000)
        {
            data.y -= data.normalHeight - 24;
            data.height = data.normalHeight;
            data.shellState = 0;
        }

        // ‰æ–Ê“à‚É“ü‚Á‚½‚ç‹N“®
        if (!data.isActive)
        {
            if (data.x <= cameraX + SCREEN_WIDTH &&
                data.x + ENEMY_WIDTH >= cameraX)
            {
                data.isActive = true;
            }
        }

        if (!data.isActive)
            continue;

        // ‰¡ˆÚ“®
        float moveSpeed = MOVE_SPEED;

        // “]‚ª‚éb—…
        if (data.type == 55 && data.shellState == 2)
        {
            moveSpeed = 3.0f;
        }
        // ’â~’†‚Ìb—…
        else if (data.type == 55 && data.shellState == 1)
        {
            moveSpeed = 0.0f;
        }

        data.x += moveSpeed * data.dir;

        // •Ç‚Æ‚Ì“–‚½‚è”»’è
        int topMapY =
            (int)((data.y + 4.0f) / chipSize) + 1;

        int bottomMapY =
            (int)((data.y + data.height - 4.0f) / chipSize) + 1;

        if (data.dir == -1)
        {
            // ¶‚ÖˆÚ“®’†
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
            // ‰E‚ÖˆÚ“®’†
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

        // d—Í
        data.vy += GRAVITY;

        if (data.vy > MAX_FALL_SPEED)
        {
            data.vy = MAX_FALL_SPEED;
        }

        data.y += data.vy;

        // ‘«Œ³‚Ì’n–Ê”»’è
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

    // “]‚ª‚éb—…‚Æ“G‚Ì“–‚½‚è”»’è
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
                    // ƒNƒŠƒ{[‚ğ—‰ºó‘Ô‚É‚·‚é
                    target.isFalling = true;

                    // ­‚µã•ûŒü‚Ö’e‚¢‚Ä‚©‚ç—‰º‚³‚¹‚é
                    target.fallVy = -2.5f;
                    target.fallAngle = 0.0f;

                    // b—…‚Ìis•ûŒü‚Ö’e‚­
                    target.dir = shell.dir;
                }
                else
                {
                    target.isDead = true;
                }
            }
        }
    }

    // ƒNƒŠƒ{[“¯m‚Ì“–‚½‚è”»’è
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

            // ƒNƒŠƒ{[“¯m‚¾‚¯”»’è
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

// •`‰æˆ—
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

        // b—…‚É“–‚½‚Á‚Ä—‰º’†‚ÌƒNƒŠƒ{[
        if (data.isFalling)
        {
            int animIndex = (GetNowCount() / 300) % 2;
            int handle = kuriboHandles[animIndex];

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

        // ƒmƒRƒmƒR‚Ìb—…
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

                // ’â~’†‚Ìb—…‚Í3•bŒo‰ßŒã‚©‚ç2•bŠÔ‚®‚ç‚®‚ç—h‚ê‚é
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

        // ƒAƒjƒ[ƒVƒ‡ƒ“
        int animIndex =
            data.isActive ? ((GetNowCount() / 300) % 2) : 0;

        int handle =
            (data.type == 88)
            ? kuriboHandles[animIndex]
            : nokonokoHandles[animIndex];

        // “¥‚İ‚Â‚¯‚ç‚ê‚½ƒNƒŠƒ{[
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

// ‰ğ•úˆ—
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
}

// ƒvƒŒƒCƒ„[‚Æ‚Ì“–‚½‚è”»’è
// –ß‚è’lF0=ÚG‚È‚µA1=“¥‚ñ‚¾Eb—…‚ğR‚Á‚½A2=ƒ_ƒ[ƒW
int Kuribo::CheckPlayerCollision(
    float playerX,
    float playerY,
    int playerW,
    int playerH,
    float& playerVy)
{
    for (EnemyData& data : enemyDataList)
    {
        if (data.isDead ||
            !data.isActive ||
            data.isSquashed ||
            data.isFalling)
            continue;

        // “G‚Ì“–‚½‚è”»’è
        float eLeft = data.x + 4.0f;
        float eRight = data.x + 28.0f;
        float eTop = data.y + 4.0f;
        float eBottom = data.y + data.height;

        // ƒvƒŒƒCƒ„[‚Ì“–‚½‚è”»’è
        float pLeft = playerX + 4.0f;
        float pRight = playerX + playerW - 4.0f;
        float pTop = playerY + 4.0f;
        float pBottom = playerY + playerH;

        // d‚È‚è”»’è
        if (pLeft < eRight &&
            pRight > eLeft &&
            pTop < eBottom &&
            pBottom > eTop)
        {
            // ã‚©‚ç“¥‚ñ‚¾‚©”»’è
            bool stomp =
                playerVy > 0.0f &&
                (pBottom - playerVy) <=
                (data.y + data.height * 0.5f);

            // ƒNƒŠƒ{[
            if (data.type == 88)
            {
                if (stomp)
                {
                    data.isSquashed = true;
                    data.squashStartTime = GetNowCount();

                    playerVy = -8.0f;

                    return 1;
                }

                // ‰¡‚©‚çÚG
                return 2;
            }

            // ƒmƒRƒmƒR
            if (data.type == 55)
            {
                // ’Êí‚ÌƒmƒRƒmƒR‚ğ“¥‚Ş
                if (data.shellState == 0 && stomp)
                {
                    data.shellState = 1;
                    data.shellStartTime = GetNowCount();

                    // ’n–Ê‚ÌˆÊ’u‚ğˆÛ‚µ‚Äb—…‚É‚·‚é
                    data.y += data.normalHeight - 24;
                    data.height = 24;

                    playerVy = -8.0f;

                    return 1;
                }

                // ’â~’†‚Ìb—…
                if (data.shellState == 1)
                {
                    if (stomp)
                    {
                        // ƒ}ƒŠƒI‚ªb—…‚Ì‰E‘¤‚È‚ç‰EA
                        // ¶‘¤‚È‚ç¶‚É“]‚ª‚·
                        float playerCenter =
                            playerX + playerW * 0.5f;

                        float shellCenter =
                            data.x + 16.0f;

                        data.dir =
                            (playerCenter >= shellCenter) ? 1 : -1;

                        data.shellState = 2;
                        data.shellStartTime = GetNowCount();

                        playerVy = -8.0f;
                    }
                    else
                    {
                        // ‰¡‚©‚çG‚ê‚½ê‡‚Í”½‘Î•ûŒü‚ÖR‚é
                        data.shellState = 2;

                        data.dir =
                            (playerX + playerW * 0.5f <
                                data.x + 16.0f) ? 1 : -1;
                    }

                    return 1;
                }
                
                // “]‚ª‚éb—…‚ğã‚©‚ç“¥‚Ş‚Æ’â~
                if (data.shellState == 2 && stomp)
                {
                    data.shellState = 1;
                    data.shellStartTime = GetNowCount();

                    playerVy = -8.0f;

                    return 1;
                }

                // “]‚ª‚éb—…‚É‰¡‚©‚çG‚ê‚½
                return 2;
            }
        }
    }

    return 0;
}
