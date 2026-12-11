
#include "Item.h"
#include "DxLib.h"

Item::Item(ItemType itemType, float startX, float startY, int handle)
    : type(itemType)
    , x(startX)
    , y(startY)
    , vx(0.0f)
    , vy(0.0f)
    , width(32.0f)
    , height(32.0f)
    , isAlive(true)
    , graphHandle(handle)
{
    // キノコ系なら最初から右へ移動させる
    if (type == ItemType::Mushroom || type == ItemType::OneUp)
    {
        vx = 40.0f; // 1秒間に100ピクセル右へ移動
    }
    else if (type == ItemType::star) 
    {
        vx = 60.0f;
        vy = -250.0f;
    }
    
    if (type == ItemType::Coin)
    {
        vy = -6.0f; // マイナスなので上に向かって飛び出す！
    }
}

void Item::Update(float delta_time, const StageData& stage)
{
    if (!isAlive) return;

    x += vx * delta_time;

    if (type == ItemType::Coin)
    {
        // 地下に配置したコインは動かず、消えない
        if (isFixedCoin)
        {
            return;
        }

        y += vy;
        vy += 0.5f; // マイナスなので上に向かって飛び出す！

        coinTimer++;
        if (coinTimer >= 20) // 20フレーム（1周）したら消す
        {
            isAlive = false;
        }

        return; // コインはここで終わり
    }

    if (type == ItemType::Flower)
    {
        return; // コインはここで終わり
    }

    // 上端と下端の2点で壁チェック（めり込み防止のため少し内側を見る）
    int topChipY = static_cast<int>((y + 4.0f) / StageData::CHIP_SIZE);
    int bottomChipY = static_cast<int>((y + height - 4.0f) / StageData::CHIP_SIZE);

    if (vx > 0.0f) // 右へ移動中
    {
        int rightChipX = static_cast<int>((x + width) / StageData::CHIP_SIZE);

        if (stage.IsSolidBlock(rightChipX, topChipY) ||
            stage.IsSolidBlock(rightChipX, bottomChipY))
        {
            x = rightChipX * StageData::CHIP_SIZE - width;
            vx = -vx; // 左へ反転！
        }
    }
    else if (vx < 0.0f) // 左へ移動中
    {
        int leftChipX = static_cast<int>(x / StageData::CHIP_SIZE);

        if (stage.IsSolidBlock(leftChipX, topChipY) ||
            stage.IsSolidBlock(leftChipX, bottomChipY))
        {
            x = (leftChipX + 1) * StageData::CHIP_SIZE;
            vx = -vx; // 右へ反転！
        }
    }

    // -----------------------------------------
    // 2. 重力と縦移動（落下）
    // -----------------------------------------
    const float GRAVITY = 980.0f;       // 重力加速度
    const float MAX_FALL_SPEED = 500.0f; // 最大落下速度

    vy += GRAVITY * delta_time;

    if (vy > MAX_FALL_SPEED)
    {
        vy = MAX_FALL_SPEED;
    }

    y += vy * delta_time;

    // -----------------------------------------
    // 3. 床（地面）との当たり判定
    // -----------------------------------------
    if (vy >= 0.0f)
    {
        int leftFootX = static_cast<int>((x + 4.0f) / StageData::CHIP_SIZE);
        int rightFootX = static_cast<int>((x + width - 4.0f) / StageData::CHIP_SIZE);
        int footChipY = static_cast<int>((y + height) / StageData::CHIP_SIZE);

        if (stage.IsSolidBlock(leftFootX, footChipY) ||
            stage.IsSolidBlock(rightFootX, footChipY))
        {
            y = footChipY * StageData::CHIP_SIZE - height;
            vy = 0.0f;
            if (type == ItemType::star)
            {
                vy = -350.0f; // ★スターは地面に着いたら上へ大きくバウンド！
            }
            else
            {
                vy = 0.0f;
            }
        }
    }

    // 画面下の穴に落ちたら消滅させる
    if (y > StageData::MAP_HEIGHT * StageData::CHIP_SIZE)
    {
        isAlive = false;
    }
}

void Item::Draw(int cameraX) const
{
    if (!isAlive || graphHandle == -1) return;

    int drawX = static_cast<int>(x) - cameraX;
    int drawY = static_cast<int>(y);

    DrawGraph(drawX, drawY, graphHandle, TRUE);
}

void Item::OnCollideWithPlayer()
{
    // プレイヤーに取られたら消える
    isAlive = false;
}
