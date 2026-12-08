#pragma once
#include "Module.h"
#include "SimpleMath.h"

class CameraModule : public Module
{
public:
    CameraModule() = default;
    ~CameraModule() override = default;

    bool init() override;
    bool cleanUp() override;
    void update() override;

    void SetFOV(float horizontalFov);

    void SetAspectRatio(float aspectRatio);

    void SetPlaneDistances(float nearPlane, float farPlane);

    void OnWindowResized(unsigned width, unsigned height);

    void SetPosition(const DirectX::SimpleMath::Vector3& position);
    void SetOrientation(const DirectX::SimpleMath::Quaternion& orientation);
    void LookAt(float x, float y, float z);
    void LookAt(const DirectX::SimpleMath::Vector3& target);

    const DirectX::SimpleMath::Vector3& Position()    const { return position; }
    const DirectX::SimpleMath::Quaternion& Orientation() const { return orientation; }
    DirectX::SimpleMath::Vector3 Forward() const;
    DirectX::SimpleMath::Vector3 Right()   const;
    DirectX::SimpleMath::Vector3 Up()      const;

    float GetHorizontalFOV() const { return horizontalFov; }
    float GetVerticalFOV()   const { return verticalFov; }
    float GetAspectRatio()   const { return aspectRatio; }
    float GetNearPlane()     const { return nearPlane; }
    float GetFarPlane()      const { return farPlane; }

    DirectX::SimpleMath::Matrix GetViewMatrix() const;
    DirectX::SimpleMath::Matrix GetProjectionMatrix() const;

private:
    void RecalculateVerticalFOV();

private:
    DirectX::SimpleMath::Vector3    position = { 0.0f, 2.0f, 5.0f };
    DirectX::SimpleMath::Quaternion orientation = DirectX::SimpleMath::Quaternion::Identity;

    float horizontalFov = DirectX::XMConvertToRadians(90.0f);
    float verticalFov = 0.0f;
    float aspectRatio = 16.0f / 9.0f;
    float nearPlane = 0.1f;
    float farPlane = 1000.0f;

    int dragPosX = 0;
    int dragPosY = 0;
};