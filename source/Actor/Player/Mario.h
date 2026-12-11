#pragma once

#include "DxLib.h"

class Mario
{
public:
    enum MarioState
    {
        SMALL_MARIO,
        SUPER_MARIO,
        FIRE_MARIO
    };
    Mario(float x, float y);
    ~Mario();

    void Update();
    void Draw(int cameraX);

    float GetX() const;
    float GetY() const;

    float GetVX() const;
    float GetVY() const;

    void SetPos(float x, float y);

    void SetVX(float value);
    void SetVY(float value);

    void SetGround(bool flag);

    float GetFootLeftX() const;
    float GetFootCenterX() const;
    float GetFootRightX() const;
    float GetFootY() const;

    bool IsSuperMario() const;
    void SetSuperMario(bool flag);
    void SetMarioState(MarioState state);
    void StartStar(int durationFrames = 600);

    int GetHeight() const;

    int marioHandle[8];
    int superMarioHandle[8];
    int fireMarioHandle[8];

    int animFrame = 0;
    int animTimer = 0;

    MarioState marioState;

    enum AnimationState
    {
        IDLE,
        WALK1,
        WALK2,
        WALK3,
        JUMP,
        CROUCH,
        BRAKE
    };

    AnimationState animState;

    bool isRight;

private:

    void MoveX();
    void MoveY();
    void ApplyPhysics();

private:

    float Mx;
    float My;

    float vx;
    float vy;

    bool onGround;

    const float gravity = 0.3f;

    const float moveAccel = 0.10f;
    const float moveDecel = 0.07f;
    const float brakeSpeed = 2.5f;
    // const float brakeDecel = 0.03f;

    const float airAccel = 0.10f;

    const float maxSpeed = 2.0f;
    const float dashSpeed = 3.0f;

    const float jumpPower = -9.8f;

    const float crouchDecel = 0.08f;

    bool isSuperMario = false;
    bool isDead;

    // ƒWƒƒƒ“ƒv‰¹
    int seMiniJumpHandle;
    int seSuperJumpHandle;
};