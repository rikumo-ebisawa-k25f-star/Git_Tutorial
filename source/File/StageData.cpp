#include "StageData.h"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <DxLib.h>

StageData::StageData()
{
    m_chipHandles.fill(-1);
    m_hatenaHandles.fill(-1);
}

StageData::~StageData()
{
    // インスタンス破棄時に確実に画像を解放
    UnloadMapImages();
}

bool StageData::LoadBgCSV(const std::string& fileName)
{
    return LoadCSVInternal(fileName, m_bgData);
}

bool StageData::LoadBlockCSV(const std::string& fileName)
{
    return LoadCSVInternal(fileName, m_blockData);
}

bool StageData::LoadCSVInternal(const std::string& fileName, MapGrid& targetMap)
{
    std::ifstream file(fileName);
    if (!file.is_open()) return false;

    // 配列をすべて0でクリア
    for (auto& row : targetMap)
    {
        row.fill(0);
    }

    std::string line;
    for (int y = 0; y < MAP_HEIGHT && std::getline(file, line); ++y)
    {
        std::stringstream ss(line);
        std::string token;
        int x = 0;

        while (x < MAP_WIDTH && std::getline(ss, token, ','))
        {
            try
            {
                targetMap[y][x] = std::stoi(token);
            }
            catch (...)
            {
                // 空文字や数値以外が入っていた場合は0にする
                targetMap[y][x] = 0;
            }
            ++x;
        }
    }

    return true;
}

bool StageData::LoadMapImages()
{
    // 二重読み込み防止のため一度解放
    UnloadMapImages();

    // 各チップIDに対応する画像をロード
   // --- 背景（雲・草・山・ポール・空・城） ---
    
    m_chipHandles[1] = LoadGraph("assets/assets/Images/cloud2.png");            // 雲
    m_chipHandles[2] = LoadGraph("assets/assets/Images/cloud3.png");            // 雲
    m_chipHandles[3] = LoadGraph("assets/assets/Images/cloud4.png");            // 雲
    m_chipHandles[4] = LoadGraph("assets/assets/Images/cloud5.png");            // 雲
    m_chipHandles[5] = LoadGraph("assets/assets/Images/cloud6.png");            // 雲

    m_chipHandles[12] = LoadGraph("assets/assets/Images/ha0.png");               // 草
    m_chipHandles[13] = LoadGraph("assets/assets/Images/ha1.png");               // 草
    m_chipHandles[14] = LoadGraph("assets/assets/Images/ha2.png");               // 草

    m_chipHandles[15] = LoadGraph("assets/assets/Images/mountain_left.png");     // 山
    m_chipHandles[16] = LoadGraph("assets/assets/Images/mountain_right.png");    // 山
    m_chipHandles[17] = LoadGraph("assets/assets/Images/mountain_surface.png");  // 山
    m_chipHandles[18] = LoadGraph("assets/assets/Images/mountain_surface1.png"); // 山
    m_chipHandles[19] = LoadGraph("assets/assets/Images/mountain_surface2.png"); // 山
    m_chipHandles[20] = LoadGraph("assets/assets/Images/mountain_up.png");       // 山

    m_chipHandles[21] = LoadGraph("assets/assets/Images/pole.png");              // ポールの頂点
    m_chipHandles[22] = LoadGraph("assets/assets/Images/pole_down.png");         // ポール
    m_chipHandles[24] = LoadGraph("assets/assets/Images/sora.png");              // 空
              // 城
    m_chipHandles[41] = LoadGraph("assets/assets/Images/cloud1.png");            // 雲
  

    // --- ブロック・土管 ---
    m_chipHandles[6] = LoadGraph("assets/assets/Images/dokan_left_down.png");   // 土管下側左
    m_chipHandles[7] = LoadGraph("assets/assets/Images/dokan_left_up.png");     // 土管上側左
    m_chipHandles[8] = LoadGraph("assets/assets/Images/dokan_right_down.png");  // 土管下側右
    m_chipHandles[9] = LoadGraph("assets/assets/Images/dokan_right_up.png");    // 土管上側右

    m_chipHandles[33] = LoadGraph("assets/assets/Images/Block/block.png");       // レンガ
    m_chipHandles[34] = LoadGraph("assets/assets/Images/Block/floor.png");       // 地面
    m_chipHandles[36] = LoadGraph("assets/assets/Images/Block/kai_block.png");   // 階段
    LoadDivGraph("assets/assets/Images/Block/hatena.png", 4, 4, 1, CHIP_SIZE, CHIP_SIZE, m_hatenaHandles.data());//ハテナブロック
    m_chipHandles[38] = LoadGraph("assets/assets/Images/Block/kara_block.png"); // 空ブロック
    m_chipHandles[40] = LoadGraph("assets/assets/Images/siro1.png");
    m_chipHandles[42] = LoadGraph("assets/assets/Images/Block/blackblock.png");
    m_chipHandles[43] = LoadGraph("assets/assets/Images/yokodokan_left_down.png");
    m_chipHandles[44] = LoadGraph("assets/assets/Images/yokodokan_left_up.png");
    m_chipHandles[45] = LoadGraph("assets/assets/Images/yokodokan_middle_down.png");
    m_chipHandles[46] = LoadGraph("assets/assets/Images/yokodokan_middle_up.png");
    m_chipHandles[47] = LoadGraph("assets/assets/Images/Block/tika_floor.png");
    m_chipHandles[48] = LoadGraph("assets/assets/Images/yokodokan_right_up.png");
    m_chipHandles[49] = LoadGraph("assets/assets/Images/yokodokan_right_down.png");
    return true;

}

void StageData::UnloadMapImages()
{
    for (int& handle : m_chipHandles)
    {
        if (handle != -1)
        {
            DeleteGraph(handle);
            handle = -1;
        }
    }

    for (int& handle : m_hatenaHandles)
    {
        if (handle != -1)
        {
            DeleteGraph(handle);
            handle = -1;
        }
    }
}
void StageData::StartBounce(int chipX, int chipY)
{
    int targetY = chipY + 1;
    // すでに同じ場所が揺れていたら二重に追加しない
    for (const auto& b : m_bounceBlocks) {
        if (b.chipX == chipX && b.chipY == chipY) return;
    }
    m_bounceBlocks.push_back({ chipX, chipY, 0.0f, 0.0f });
}
void StageData::UpdateMap()
{
    ++m_animTimer;
    if (m_animTimer % 12 == 0)
    {
        m_animFrame = (m_animFrame + 1) % static_cast<int>(m_hatenaHandles.size());
    }

    // ブロックの揺れアニメーション更新（約12フレーム＝0.2秒で元に戻る）
    for (auto it = m_bounceBlocks.begin(); it != m_bounceBlocks.end(); )
    {
        it->timer += 1.0f;
        float duration = 12.0f;

        if (it->timer >= duration) {
            it = m_bounceBlocks.erase(it);
        }
        else {
            float progress = it->timer / duration;
            it->offsetY = -std::sin(progress * 3.14159f) * 8.0f;
            ++it;
        }
    }
}

void StageData::DrawMap(int cameraX, int screenWidth) const
{
    int startX = (std::max)(0, cameraX / CHIP_SIZE - 5);
    int endX = (std::min)(MAP_WIDTH - 1, (cameraX + screenWidth) / CHIP_SIZE);
    const unsigned int hatenaFallbackColor = GetColor(255, 255, 0);
    const unsigned int blockFallbackColor = GetColor(0, 200, 0);

    // 1パス目：まず「空（24番）」を全マスに敷き詰める（sora.png の色をそのまま使う）
    if (!m_isUnderground && m_chipHandles[24] != -1)
    {
        for (int y = 0; y < MAP_HEIGHT; ++y)
        {
            for (int x = startX; x <= endX; ++x)
            {
                int drawX = x * CHIP_SIZE - cameraX;
                int drawY = (y - 1) * CHIP_SIZE;
                DrawGraph(drawX, drawY, m_chipHandles[24], TRUE);

            }
        }
    }

    // 2パス目：空（24番）以外の背景（雲・山・ポール・お城）とブロックを上から描く
    for (int y = 0; y < MAP_HEIGHT; ++y)
    {
        for (int x = startX; x <= endX; ++x)
        {
            int drawX = x * CHIP_SIZE - cameraX;
            int drawY = (y - 1) * CHIP_SIZE;

            int bgType = m_bgData[y][x];
            if (bgType != 24 && bgType > 0 && bgType < MAX_CHIP_TYPES && m_chipHandles[bgType] != -1)
            {
                DrawGraph(drawX, drawY, m_chipHandles[bgType], TRUE);
            }

            int blockType = m_blockData[y][x];
            if (blockType == 0 || blockType == 39) continue;

            int bounceOffsetY = 0;
            for (const auto& b : m_bounceBlocks) {
                if (b.chipX == x && b.chipY == y) {
                    bounceOffsetY = static_cast<int>(b.offsetY);
                    break;
                }
            }
            int blockDrawY = drawY + bounceOffsetY;

            if (blockType == 37)
            {
                if (m_hatenaHandles[m_animFrame] != -1)
                {
                    DrawGraph(drawX, blockDrawY, m_hatenaHandles[m_animFrame], TRUE);
                }
                else
                {
                    DrawBox(drawX, blockDrawY, drawX + CHIP_SIZE, blockDrawY + CHIP_SIZE, hatenaFallbackColor, TRUE);
                }
            }
            else if (blockType > 0 && blockType < MAX_CHIP_TYPES && m_chipHandles[blockType] != -1)
            {
                DrawGraph(drawX, blockDrawY, m_chipHandles[blockType], TRUE);
            }
            else
            {
                DrawBox(drawX, blockDrawY, drawX + CHIP_SIZE, blockDrawY + CHIP_SIZE, blockFallbackColor, TRUE);
            }
        }
    }
}
int StageData::GetBlockChip(int x, int y) const
{
    int targetY = y + 1;
    if (x < 0 || x >= MAP_WIDTH || targetY < 0 || targetY >= MAP_HEIGHT)
    {
        return 0; // 範囲外は空気扱い
    }
    return m_blockData[targetY][x];
}
bool StageData::IsSolidBlock(int chipX, int chipY) const
{
    int targetY = chipY + 1; // 描画を (y - 1) にした分、判定は +1 して合わせる
    if (chipX < 0 || chipX >= MAP_WIDTH || targetY < 0 || targetY >= MAP_HEIGHT)
        return false;

    int id = m_blockData[targetY][chipX];

    // 0（空気）や、ゴールポール（21, 22）など「すり抜けるもの」以外は壁（true）とする
    if (id == 0 || id == 21 || id == 22||id==39)
    {
        return false;
    }
    return true;
}
void StageData::BreakBlock(int chipX, int chipY)
{
    int targetY = chipY + 1;
    if (chipX < 0 || chipX >= MAP_WIDTH || targetY < 0 || targetY >= MAP_HEIGHT)
        return;

    if (m_blockData[targetY][chipX] == 33) // レンガブロックなら
    {
        m_blockData[targetY][chipX] = 0;   // 0（空気）にして消す
    }
}
void StageData::ChangeBlock(int chipX, int chipY, int newBlockID)
{
    // 範囲外アクセス防止（BreakBlockと同じチェック）
    if (chipY < 0 || chipY >= MAP_HEIGHT || chipX < 0 || chipX >= MAP_WIDTH)
    {
        return;
    }
    m_blockData[chipY][chipX] = newBlockID;
}
int StageData::GetBgChip(int x, int y) const
{
    int targetY = y + 1;
    if (x < 0 || x >= MAP_WIDTH || targetY < 0 || targetY >= MAP_HEIGHT)
    {
        return 0;
    }
    return m_bgData[targetY][x];
}