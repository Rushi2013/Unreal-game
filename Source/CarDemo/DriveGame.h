#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "InputCoreTypes.h"
#include "DriveGame.generated.h"
class UBoxComponent;
class UStaticMeshComponent;
class USpringArmComponent;
class UCameraComponent;

UCLASS()
class CARDEMO_API ACarPawn : public APawn
{
    GENERATED_BODY()
public:
    ACarPawn();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    float Steering = 0.f;
    float Gas = 0.f;
    float Brake = 0.f;
    float Reverse = 0.f;
private:
    UPROPERTY() UBoxComponent* Chassis;
    UPROPERTY() UStaticMeshComponent* Body;
    UPROPERTY() USpringArmComponent* Arm;
    UPROPERTY() UCameraComponent* Camera;
};

UCLASS()
class CARDEMO_API ADriveController : public APlayerController
{
    GENERATED_BODY()
public:
    ADriveController();
    virtual void SetupInputComponent() override;
    virtual void PlayerTick(float DeltaSeconds) override;
    virtual void OnUnPossess() override;
private:
    void TouchDown(ETouchIndex::Type Finger, FVector Position);
    void TouchMoved(ETouchIndex::Type Finger, FVector Position);
    void TouchUp(ETouchIndex::Type Finger, FVector Position);
    FVector2D TouchPosition[10];
    bool TouchActive[10] = {};
};

UCLASS()
class CARDEMO_API ADriveHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
};

UCLASS()
class CARDEMO_API ADriveGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    ADriveGameMode();
    virtual void BeginPlay() override;
};
