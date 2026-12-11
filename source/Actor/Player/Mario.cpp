//#include "Mario.h"
//#include <cmath>
//#include "../../Input/InputManager.h"
////#include "../../Scene/InGameScene.cpp"
//
//Mario::Mario(float x, float y)
//{
//    Mx = x;
//    My = y;
//
//    vx = 0.0f;
//    vy = 0.0f;
//
//    onGround = false;
//
//    for (int i = 0; i < 8; i++)
//    {
//        marioHandle[i] = -1;
//    }
//
//    int result = LoadDivGraph(
//        "assets/assets/Images/Mario/mario.png",
//        8,
//        8,
//        1,
//        32,
//        32,
//        marioHandle);
//
//    LoadDivGraph(
//        "assets/assets/Images/Mario/dekamario.png",
//        8,
//        8,
//        1,
//        32,
//        64,
//        superMarioHandle);
//
//    LoadDivGraph(
//        "assets/assets/Images/Mario/faiyamario.png",
//        8,
//        8,
//        1,
//        32,
//        64,
//        fireMarioHandle);
//
//    // ジャンプ音読み込み
//    seMiniJumpHandle =
//        LoadSoundMem("assets/assets/Sounds/SE_MiniJump.wav");
//
//    seSuperJumpHandle =
//        LoadSoundMem("assets/assets/Sounds/SE_SuperJump.wav");
//
//    marioState = SMALL_MARIO;
//
//    animFrame = 0;
//    animTimer = 0;
//
//    isRight = true;
//    animState = IDLE;
//    isDead = false;
//}
//
//Mario::~Mario()
//{
//    // ジャンプ音解放
//    if (seMiniJumpHandle != -1)
//    {
//        DeleteSoundMem(seMiniJumpHandle);
//        seMiniJumpHandle = -1;
//    }
//
//    if (seSuperJumpHandle != -1)
//    {
//        DeleteSoundMem(seSuperJumpHandle);
//        seSuperJumpHandle = -1;
//    }
//}
//
//void Mario::Update()
//{
//    static bool enterOld = false;
//
//    bool enterNow =
//        CheckHitKey(KEY_INPUT_RETURN);
//
//    if (enterNow && !enterOld)
//    {
//        marioState =
//            (MarioState)((marioState + 1) % 3);
//    }
//
//    enterOld = enterNow;
//
//    MoveX();
//    MoveY();
//    ApplyPhysics();
//
//    animTimer++;
//
//    if (fabs(vx) > 0.1f)
//    {
//        if (animTimer % 10 == 0)
//        {
//            animFrame++;
//
//            if (animFrame > 3)
//            {
//                animFrame = 1;
//            }
//        }
//    }
//    else
//    {
//        animFrame = 0;
//    }
//
//    //　死亡
//    if (isDead)
//    {
//        return;
//    }
//
//}
//
//void Mario::Draw(int cameraX)
//{
//    // printfDx("vx=%.2f", vx);
//
//    int graphNo = 0;
//    ///////////////////////////////////
//
//    if ((CheckHitKey(KEY_INPUT_S)&&
//        onGround))
//    {
//        animState = CROUCH;
//    }
//    else if (!onGround)
//    {
//        animState = JUMP;
//    }
//    else if (
//        (vx > 0.5f && CheckHitKey(KEY_INPUT_A))
//        ||(vx < -0.5f && CheckHitKey(KEY_INPUT_D))
//        )
//    {
//        animState = BRAKE;
//    }
//    else if (std::fabs(vx) > 0.1f)
//    {
//        if (animFrame == 1)
//            animState = WALK1;
//        else if (animFrame == 2)
//            animState = WALK2;
//        else
//            animState = WALK3;
//    }
//    else
//    {
//        animState = IDLE;
//    }
//
//    //　死亡
//    if (isDead)
//    {
//        vy += gravity;
//
//        My += vy;
//    }
//
//    //小まりお
//    int smallIndex = 0;
//
//    switch (animState)
//    {
//    case IDLE:   smallIndex = 0; break;
//    case CROUCH: smallIndex = 0; break;
//    case WALK1:  smallIndex = 1; break;
//    case WALK2:  smallIndex = 2; break;
//    case WALK3:  smallIndex = 3; break;
//    case BRAKE:  smallIndex = 4; break;
//    case JUMP:   smallIndex = 5; break;
//    }
//    //スーパーマリオ
//    int superIndex = 0;
//
//    switch (animState)
//    {
//    case IDLE:   superIndex = 0; break;
//    case CROUCH: superIndex = 1; break;
//    case WALK1:  superIndex = 2; break;
//    case WALK2:  superIndex = 3; break;
//    case WALK3:  superIndex = 4; break;
//    case BRAKE:  superIndex = 5; break;
//    case JUMP:   superIndex = 6; break;
//    }
//
//    // 使用する画像セットを決定
//    int* currentHandle = marioHandle;
//
//    int spriteIndex = 0;
//
//    switch (marioState)
//    {
//    case SMALL_MARIO:
//        currentHandle = marioHandle;
//        spriteIndex = smallIndex;
//        break;
//
//    case SUPER_MARIO:
//        currentHandle = superMarioHandle;
//        spriteIndex = superIndex;
//        break;
//
//    case FIRE_MARIO:
//        currentHandle = fireMarioHandle;
//        spriteIndex = superIndex;
//        break;
//    }
//
//    int drawX =
//        (int)(Mx - cameraX - 16);
//
//    int drawY =
//        (int)(My - GetHeight());
//
//#ifdef _DEBUG
//    // 当たり判定確認用
//    /*
//    DrawBox(
//        drawX,
//        drawY,
//        drawX + 32,
//        drawY + GetHeight(),
//        GetColor(255,0,0),
//        FALSE);
//    */
//#endif
//
//    if (isRight)
//    {
//        DrawGraph(
//            drawX,
//            drawY,
//            currentHandle[spriteIndex],
//            TRUE);
//    }
//    else
//    {
//        DrawTurnGraph(
//            drawX,
//            drawY,
//            currentHandle[spriteIndex],
//            TRUE);
//    }
//}
//
//void Mario::MoveX()
//{
//    float limitSpeed = maxSpeed;
//
//   
//
//
//    bool pushRight =
//        CheckHitKey(KEY_INPUT_D) ;
//
//    bool pushLeft =
//        CheckHitKey(KEY_INPUT_A) ;
//
//    // しゃがみ
//    if (CheckHitKey(KEY_INPUT_S)
//        &&
//        onGround)
//    {
//        if (vx > 0)
//        {
//            vx -= crouchDecel;
//            if (vx < 0) vx = 0;
//        }
//
//        if (vx < 0)
//        {
//            vx += crouchDecel;
//            if (vx > 0) vx = 0;
//        }
//
//        return;
//    }
//
//    // ダッシュ
//    if (CheckHitKey(KEY_INPUT_LSHIFT))
//    {
//        limitSpeed = dashSpeed;
//    }
//
//    // 左右同時押し
//
//    if (pushLeft && pushRight)
//    {
//        if (vx > 0)
//        {
//            vx -= moveDecel;
//
//            if (vx < 0)
//            {
//                vx = 0;
//            }
//        }
//
//        if (vx < 0)
//        {
//            vx += moveDecel;
//
//            if (vx > 0)
//            {
//                vx = 0;
//            }
//        }
//    }
//
//    // 右移動
//
//    else if (pushRight)
//    {
//        isRight = true;
//
//        vx += onGround ?
//            moveAccel :
//            airAccel;
//    }
//
//
//    // 左移動
//    else if (pushLeft)
//    {
//        isRight = false;
//
//        vx -= onGround ?
//            moveAccel :
//            airAccel;
//    }
//
//
//    // ニュートラル
//
//    else
//    {
//        if (vx > 0)
//        {
//            vx -= moveDecel;
//
//            if (vx < 0)
//            {
//                vx = 0;
//            }
//        }
//
//        if (vx < 0)
//        {
//            vx += moveDecel;
//
//            if (vx > 0)
//            {
//                vx = 0;
//            }
//        }
//    }
//
//
//    // 最高速度制限
//
//    if (vx > limitSpeed)
//    {
//        vx = limitSpeed;
//    }
//
//    if (vx < -limitSpeed)
//    {
//        vx = -limitSpeed;
//    }
//}
//
//
//void Mario::MoveY()
//{
//    // ジャンプ開始
//    if (onGround &&
//        CheckHitKey(KEY_INPUT_SPACE))
//    {
//        vy = jumpPower;
//        onGround = false;
//
//        // ジャンプ音
//        if (marioState == SMALL_MARIO)
//        {
//            if (seMiniJumpHandle != -1)
//            {
//                PlaySoundMem(
//                    seMiniJumpHandle,
//                    DX_PLAYTYPE_BACK);
//            }
//        }
//        else
//        {
//            if (seSuperJumpHandle != -1)
//            {
//                PlaySoundMem(
//                    seSuperJumpHandle,
//                    DX_PLAYTYPE_BACK);
//            }
//        }
//    }
//
//    // 可変ジャンプ
//    if (!CheckHitKey(KEY_INPUT_SPACE) &&
//        vy < 0.0f)
//    {
//        vy *= 0.85f;
//    }
//}
//
//void Mario::ApplyPhysics()
//{
//    vy += gravity;
//
//    Mx += vx;
//    My += vy;
//}
//
//float Mario::GetX() const
//{
//    return Mx;
//}
//
//float Mario::GetY() const
//{
//    return My;
//}
//
//float Mario::GetVX() const
//{
//    return vx;
//}
//
//float Mario::GetVY() const
//{
//    return vy;
//}
//
//void Mario::SetPos(float x, float y)
//{
//    Mx = x;
//    My = y;
//}
//
//void Mario::SetVX(float value)
//{
//    vx = value;
//}
//
//void Mario::SetVY(float value)
//{
//    vy = value;
//}
//
//void Mario::SetGround(bool flag)
//{
//    onGround = flag;
//}
//
//float Mario::GetFootLeftX() const
//{
//    return Mx - 12.0f;
//}
//
//float Mario::GetFootCenterX() const
//{
//    return Mx;
//}
//
//float Mario::GetFootRightX() const
//{
//    return Mx + 12.0f;
//}
//
//float Mario::GetFootY() const
//{
//    return My;
//}
//
//bool Mario::IsSuperMario() const
//{
//    return marioState != SMALL_MARIO;
//}
//
//void Mario::SetSuperMario(bool flag)
//{
//    isSuperMario = flag;
//}
//
//int Mario::GetHeight() const
//{
//    switch (marioState)
//    {
//    case SMALL_MARIO:
//        return 32;
//
//    case SUPER_MARIO:
//        return 64;
//
//    case FIRE_MARIO:
//        return 64;
//    }
//
//    return 32;
//}
//
//void Mario::SetMarioState(MarioState state)
//{
//    marioState = state;
//}
//



#include "Mario.h"
#include <cmath>
#include "../../Input/InputManager.h"

// ========================================
// コントローラー入力補助関数
// ========================================

// ボタンが押されているか（押した瞬間・押し続け）
bool IsPadDown(int button)
{
    eInputState state = InputManager::GetButtonState(button);

    return state == eInputState::ePressed ||
        state == eInputState::eHeld;
}

// ボタンを押した瞬間だけ
bool IsPadPressed(int button)
{
    return InputManager::GetButtonState(button)
        == eInputState::ePressed;
}

// ========================================
// Mario
// ========================================

Mario::Mario(float x, float y)
{
    Mx = x;
    My = y;

    vx = 0.0f;
    vy = 0.0f;

    onGround = false;

    for (int i = 0; i < 8; i++)
    {
        marioHandle[i] = -1;
        superMarioHandle[i] = -1;
        fireMarioHandle[i] = -1;
    }

    LoadDivGraph(
        "assets/assets/Images/Mario/mario.png",
        8, 8, 1, 32, 32,
        marioHandle);

    LoadDivGraph(
        "assets/assets/Images/Mario/dekamario.png",
        8, 8, 1, 32, 64,
        superMarioHandle);

    LoadDivGraph(
        "assets/assets/Images/Mario/faiyamario.png",
        8, 8, 1, 32, 64,
        fireMarioHandle);

    // ジャンプ音読み込み
    seMiniJumpHandle =
        LoadSoundMem("assets/assets/Sounds/SE_MiniJump.wav");

    seSuperJumpHandle =
        LoadSoundMem("assets/assets/Sounds/SE_SuperJump.wav");

    marioState = SMALL_MARIO;

    animFrame = 0;
    animTimer = 0;

    isRight = true;
    animState = IDLE;
    isDead = false;
}

Mario::~Mario()
{
    if (seMiniJumpHandle != -1)
    {
        DeleteSoundMem(seMiniJumpHandle);
        seMiniJumpHandle = -1;
    }

    if (seSuperJumpHandle != -1)
    {
        DeleteSoundMem(seSuperJumpHandle);
        seSuperJumpHandle = -1;
    }
}

// ========================================
// 更新処理
// ========================================

void Mario::Update()
{
    // マリオの状態変更
    static bool enterOld = false;

    bool enterNow = CheckHitKey(KEY_INPUT_RETURN);

    bool changeState =
        (enterNow && !enterOld) ||
        IsPadPressed(4);

    if (changeState)
    {
        marioState =
            (MarioState)((marioState + 1) % 3);
    }

    enterOld = enterNow;

    // 死亡中は通常操作しない
    if (isDead)
    {
        return;
    }

    MoveX();
    MoveY();
    ApplyPhysics();

    // アニメーション更新
    animTimer++;

    if (fabs(vx) > 0.1f)
    {
        if (animTimer % 10 == 0)
        {
            animFrame++;

            if (animFrame > 3)
            {
                animFrame = 1;
            }
        }
    }
    else
    {
        animFrame = 0;
    }
}

// ========================================
// 描画処理
// ========================================

void Mario::Draw(int cameraX)
{
    // 入力状態
    bool crouch =
        CheckHitKey(KEY_INPUT_S) ||
        IsPadDown(1);

    bool pushRight =
        CheckHitKey(KEY_INPUT_D) ||
        IsPadDown(3);

    bool pushLeft =
        CheckHitKey(KEY_INPUT_A) ||
        IsPadDown(2);

    // アニメーション状態
    if (crouch && onGround)
    {
        animState = CROUCH;
    }
    else if (!onGround)
    {
        animState = JUMP;
    }
    else if (
        (vx > 0.5f && pushLeft) ||
        (vx < -0.5f && pushRight))
    {
        animState = BRAKE;
    }
    else if (std::fabs(vx) > 0.1f)
    {
        if (animFrame == 1)
            animState = WALK1;
        else if (animFrame == 2)
            animState = WALK2;
        else
            animState = WALK3;
    }
    else
    {
        animState = IDLE;
    }

    // 死亡処理
    if (isDead)
    {
        vy += gravity;
        My += vy;
    }

    // 小マリオ
    int smallIndex = 0;

    switch (animState)
    {
    case IDLE:   smallIndex = 0; break;
    case CROUCH: smallIndex = 0; break;
    case WALK1:  smallIndex = 1; break;
    case WALK2:  smallIndex = 2; break;
    case WALK3:  smallIndex = 3; break;
    case BRAKE:  smallIndex = 4; break;
    case JUMP:   smallIndex = 5; break;
    }

    // スーパーマリオ・ファイアマリオ
    int superIndex = 0;

    switch (animState)
    {
    case IDLE:   superIndex = 0; break;
    case CROUCH: superIndex = 1; break;
    case WALK1:  superIndex = 2; break;
    case WALK2:  superIndex = 3; break;
    case WALK3:  superIndex = 4; break;
    case BRAKE:  superIndex = 5; break;
    case JUMP:   superIndex = 6; break;
    }

    // 使用する画像セット
    int* currentHandle = marioHandle;
    int spriteIndex = 0;

    switch (marioState)
    {
    case SMALL_MARIO:
        currentHandle = marioHandle;
        spriteIndex = smallIndex;
        break;

    case SUPER_MARIO:
        currentHandle = superMarioHandle;
        spriteIndex = superIndex;
        break;

    case FIRE_MARIO:
        currentHandle = fireMarioHandle;
        spriteIndex = superIndex;
        break;
    }

    int drawX =
        (int)(Mx - cameraX - 16);

    int drawY =
        (int)(My - GetHeight());

#ifdef _DEBUG
    /*
    DrawBox(
        drawX,
        drawY,
        drawX + 32,
        drawY + GetHeight(),
        GetColor(255, 0, 0),
        FALSE);
    */
#endif

    // 左右反転描画
    if (isRight)
    {
        DrawGraph(
            drawX,
            drawY,
            currentHandle[spriteIndex],
            TRUE);
    }
    else
    {
        DrawTurnGraph(
            drawX,
            drawY,
            currentHandle[spriteIndex],
            TRUE);
    }
}

// ========================================
// 横移動
// ========================================

void Mario::MoveX()
{
    float limitSpeed = maxSpeed;

    // 左右入力
    bool pushRight =
        CheckHitKey(KEY_INPUT_D) ||
        IsPadDown(3);

    bool pushLeft =
        CheckHitKey(KEY_INPUT_A) ||
        IsPadDown(2);

    // しゃがみ
    bool crouch =
        CheckHitKey(KEY_INPUT_S) ||
        IsPadDown(1);

    if (crouch && onGround)
    {
        if (vx > 0)
        {
            vx -= crouchDecel;

            if (vx < 0)
                vx = 0;
        }

        if (vx < 0)
        {
            vx += crouchDecel;

            if (vx > 0)
                vx = 0;
        }

        return;
    }

    // ダッシュ
    bool dash =
        CheckHitKey(KEY_INPUT_LSHIFT) ||
        IsPadDown(13);

    if (dash)
    {
        limitSpeed = dashSpeed;
    }

    // 左右同時押し
    if (pushLeft && pushRight)
    {
        if (vx > 0)
        {
            vx -= moveDecel;

            if (vx < 0)
                vx = 0;
        }

        if (vx < 0)
        {
            vx += moveDecel;

            if (vx > 0)
                vx = 0;
        }
    }

    // 右移動
    else if (pushRight)
    {
        isRight = true;

        vx += onGround ?
            moveAccel :
            airAccel;
    }

    // 左移動
    else if (pushLeft)
    {
        isRight = false;

        vx -= onGround ?
            moveAccel :
            airAccel;
    }

    // ニュートラル
    else
    {
        if (vx > 0)
        {
            vx -= moveDecel;

            if (vx < 0)
                vx = 0;
        }

        if (vx < 0)
        {
            vx += moveDecel;

            if (vx > 0)
                vx = 0;
        }
    }

    // 最高速度制限
    if (vx > limitSpeed)
        vx = limitSpeed;

    if (vx < -limitSpeed)
        vx = -limitSpeed;
}

// ========================================
// 縦移動・ジャンプ
// ========================================

void Mario::MoveY()
{
    // ジャンプ入力
    bool jumpKey =
        CheckHitKey(KEY_INPUT_SPACE);

    bool jumpButton =
        IsPadDown(12);

    bool jump =
        jumpKey || IsPadPressed(12);

    // ボタンを押し続けているか
    bool jumpKeep =
        jumpKey || jumpButton;

    // ジャンプ開始
    if (onGround && jump)
    {
        vy = jumpPower;
        onGround = false;

        // ジャンプ音
        if (marioState == SMALL_MARIO)
        {
            if (seMiniJumpHandle != -1)
            {
                PlaySoundMem(
                    seMiniJumpHandle,
                    DX_PLAYTYPE_BACK);
            }
        }
        else
        {
            if (seSuperJumpHandle != -1)
            {
                PlaySoundMem(
                    seSuperJumpHandle,
                    DX_PLAYTYPE_BACK);
            }
        }
    }

    // 可変ジャンプ
    if (!jumpKeep && vy < 0.0f)
    {
        vy *= 0.85f;
    }
}

// ========================================
// 物理演算
// ========================================

void Mario::ApplyPhysics()
{
    vy += gravity;

    Mx += vx;
    My += vy;
}

// ========================================
// 座標・速度取得
// ========================================

float Mario::GetX() const
{
    return Mx;
}

float Mario::GetY() const
{
    return My;
}

float Mario::GetVX() const
{
    return vx;
}

float Mario::GetVY() const
{
    return vy;
}

// ========================================
// 座標・速度設定
// ========================================

void Mario::SetPos(float x, float y)
{
    Mx = x;
    My = y;
}

void Mario::SetVX(float value)
{
    vx = value;
}

void Mario::SetVY(float value)
{
    vy = value;
}

void Mario::SetGround(bool flag)
{
    onGround = flag;
}

// ========================================
// 足元の当たり判定
// ========================================

float Mario::GetFootLeftX() const
{
    return Mx - 12.0f;
}

float Mario::GetFootCenterX() const
{
    return Mx;
}

float Mario::GetFootRightX() const
{
    return Mx + 12.0f;
}

float Mario::GetFootY() const
{
    return My;
}

// ========================================
// マリオの状態
// ========================================

bool Mario::IsSuperMario() const
{
    return marioState != SMALL_MARIO;
}

void Mario::SetSuperMario(bool flag)
{
    isSuperMario = flag;
}

int Mario::GetHeight() const
{
    switch (marioState)
    {
    case SMALL_MARIO:
        return 32;

    case SUPER_MARIO:
        return 64;

    case FIRE_MARIO:
        return 64;
    }

    return 32;
}

void Mario::SetMarioState(MarioState state)
{
    marioState = state;
}
