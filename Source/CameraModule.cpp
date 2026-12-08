#include "Globals.h" 
#include "CameraModule.h"
#include <cmath>
#include "Keyboard.h"
#include "Mouse.h"
#include "Application.h"
#include "TimeModule.h"

using namespace DirectX;
using namespace DirectX::SimpleMath;

bool CameraModule::init()
{
    RecalculateVerticalFOV();
    LookAt(0.0f, 0.0f, 0.0f);
    return true;
}

bool CameraModule::cleanUp()
{
    return true;
}

void CameraModule::update()
{
    Mouse& mouse = Mouse::Get();
    const Mouse::State& mouseState = mouse.GetState();

    Keyboard& keyboard = Keyboard::Get();
    const Keyboard::State& keyState = keyboard.GetState();

    const float deltaTime = app->getTime()->DeltaTime() * 0.001f;

    constexpr float MOVE_SPEED = 5000.f;
    constexpr float ROTATION_SPEED = 0.003f;

    Vector3 movement = Vector3::Zero;

    if (mouseState.rightButton)
    {
        const float deltaX = float(dragPosX - mouseState.x);
        const float deltaY = float(dragPosY - mouseState.y);

        const float yaw = deltaX * ROTATION_SPEED;
        const float pitch = deltaY * ROTATION_SPEED;

        Quaternion yawRotation =
            Quaternion::CreateFromAxisAngle(
                Vector3::UnitY,
                yaw
            );

        Quaternion pitchRotation =
            Quaternion::CreateFromAxisAngle(
                Vector3::UnitX,
                pitch
            );

        orientation = yawRotation * orientation * pitchRotation;

        orientation.Normalize();
    }

    if (mouseState.rightButton)
    {
        if (keyState.W) movement.z -= 1.0f;
        if (keyState.S) movement.z += 1.0f;

        if (keyState.A) movement.x -= 1.0f;
        if (keyState.D) movement.x += 1.0f;

        if (keyState.Q) movement.y -= 1.0f;
        if (keyState.E) movement.y += 1.0f;
    }

    if (movement.LengthSquared() > 0.0f)
        movement.Normalize();

    Vector3 worldMovement =
        Vector3::Transform(movement, orientation);

    position += worldMovement * MOVE_SPEED * deltaTime;

    dragPosX = mouseState.x;
    dragPosY = mouseState.y;
}

void CameraModule::RecalculateVerticalFOV()
{
    verticalFov = 2.0f * atanf(tanf(horizontalFov * 0.5f) / aspectRatio);
}

void CameraModule::SetFOV(float newHorizontalFov)
{
    horizontalFov = newHorizontalFov;
    RecalculateVerticalFOV();
}

void CameraModule::SetAspectRatio(float newAspectRatio)
{
    if (newAspectRatio <= 0.0f) return;

    aspectRatio = newAspectRatio;
    RecalculateVerticalFOV();
}

void CameraModule::SetPlaneDistances(float nearDist, float farDist)
{
    nearPlane = nearDist;
    farPlane = farDist;
}

void CameraModule::OnWindowResized(unsigned width, unsigned height)
{
    if (width == 0 || height == 0) return;

    SetAspectRatio(static_cast<float>(width) / static_cast<float>(height));
}

void CameraModule::SetPosition(const Vector3& newPosition)
{
    position = newPosition;
}

void CameraModule::SetOrientation(const Quaternion& newOrientation)
{
    orientation = newOrientation;
    orientation.Normalize();
}

void CameraModule::LookAt(float x, float y, float z)
{
    LookAt(Vector3(x, y, z));
}

void CameraModule::LookAt(const Vector3& target)
{
    Vector3 forward = target - position;
    if (forward.LengthSquared() < 1e-8f) return;
    forward.Normalize();

    Vector3 up = Vector3::Up;
    if (fabsf(forward.Dot(up)) > 0.999f)
        up = Vector3::Forward;

    Matrix world = Matrix::CreateWorld(Vector3::Zero, forward, up);
    orientation = Quaternion::CreateFromRotationMatrix(world);
    orientation.Normalize();
}

Vector3 CameraModule::Forward() const { return Vector3::Transform(Vector3::Forward, orientation); }
Vector3 CameraModule::Right()   const { return Vector3::Transform(Vector3::Right, orientation); }
Vector3 CameraModule::Up()      const { return Vector3::Transform(Vector3::Up, orientation); }

Matrix CameraModule::GetViewMatrix() const
{
    return Matrix::CreateLookAt(position, position + Forward(), Up());
}

Matrix CameraModule::GetProjectionMatrix() const
{
    return Matrix::CreatePerspectiveFieldOfView(verticalFov, aspectRatio, nearPlane, farPlane);
}