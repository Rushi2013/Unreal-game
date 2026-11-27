#include "DriveGame.h"
#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "Components/InputComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Canvas.h"
#include "Engine/DirectionalLight.h"
#include "Engine/SkyLight.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "GameFramework/SpringArmComponent.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"

ACarPawn::ACarPawn()
{
    PrimaryActorTick.bCanEverTick = true;
    Chassis = CreateDefaultSubobject<UBoxComponent>(TEXT("Chassis"));
    SetRootComponent(Chassis);
    Chassis->SetBoxExtent(FVector(195.f, 85.f, 40.f));
    Chassis->SetCollisionProfileName(TEXT("PhysicsActor"));
    Chassis->SetLinearDamping(0.04f);
    Chassis->SetAngularDamping(1.8f);
    Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CarVisual"));
    Body->SetupAttachment(Chassis);
    Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Arm = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraArm"));
    Arm->SetupAttachment(Chassis);
    Arm->TargetArmLength = 700.f;
    Arm->SetRelativeLocation(FVector(0.f, 0.f, 100.f));
    Arm->SetRelativeRotation(FRotator(-12.f, 0.f, 0.f));
    Arm->bEnableCameraLag = true;
    Arm->CameraLagSpeed = 7.f;
    Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
    Camera->SetupAttachment(Arm, USpringArmComponent::SocketName);
    Camera->FieldOfView = 65.f;
    AutoPossessPlayer = EAutoReceiveInput::Player0;
}

void ACarPawn::BeginPlay()
{
    Super::BeginPlay();
    Chassis->SetSimulatePhysics(true);
    Chassis->SetMassOverrideInKg(NAME_None, 1300.f, true);
    UStaticMesh* CarMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Car/CarConcept.CarConcept"));
    if (CarMesh)
    {
        Body->SetStaticMesh(CarMesh);
        const FBoxSphereBounds Bounds = CarMesh->GetBounds();
        const float Largest = FMath::Max(Bounds.BoxExtent.X, Bounds.BoxExtent.Y);
        const float Scale = Largest > 0.01f ? 205.f / Largest : 1.f;
        Body->SetRelativeScale3D(FVector(Scale));
        Body->SetRelativeRotation(Bounds.BoxExtent.Y > Bounds.BoxExtent.X ? FRotator(0.f, 90.f, 0.f) : FRotator::ZeroRotator);
        Body->SetRelativeLocation(FVector(0.f, 0.f, -40.f - (Bounds.Origin.Z - Bounds.BoxExtent.Z) * Scale));
    }
}

void ACarPawn::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (!Chassis || !GetWorld()) return;
    const FVector Up = GetActorUpVector();
    const FVector Fwd = GetActorForwardVector();
    const FVector Right = GetActorRightVector();
    const FVector Velocity = Chassis->GetPhysicsLinearVelocity();
    const float ForwardSpeed = FVector::DotProduct(Velocity, Fwd);
    const float SideSpeed = FVector::DotProduct(Velocity, Right);
    const FVector WheelOffsets[] = { FVector(130,-72,-25), FVector(130,72,-25), FVector(-130,-72,-25), FVector(-130,72,-25) };
    int Grounded = 0;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(CarSuspension), false, this);
    for (const FVector& Offset : WheelOffsets)
    {
        FVector Start = GetActorTransform().TransformPosition(Offset);
        FHitResult Hit;
        if (GetWorld()->LineTraceSingleByChannel(Hit, Start, Start - Up * 100.f, ECC_Visibility, Params))
        {
            ++Grounded;
            const float Compression = FMath::Clamp(100.f - Hit.Distance, 0.f, 60.f);
            const float VerticalSpeed = FVector::DotProduct(Chassis->GetPhysicsLinearVelocityAtPoint(Start), Up);
            const float Force = FMath::Clamp(Compression * 9000.f - VerticalSpeed * 2000.f, 0.f, 650000.f);
            Chassis->AddForceAtLocation(Up * Force, Start);
        }
    }
    if (Grounded > 0)
    {
        float Drive = Gas - Reverse * 0.7f;
        if (Reverse > 0.f && ForwardSpeed > 180.f) Drive = 0.f;
        Chassis->AddForce(Fwd * Drive * 650000.f);
        Chassis->AddForce(-Right * SideSpeed * 1900.f);
        const float BrakeAmount = FMath::Max(Brake, Reverse > 0.f && ForwardSpeed > 180.f ? Reverse : 0.f);
        if (BrakeAmount > 0.f) Chassis->AddForce(-Fwd * ForwardSpeed * 2700.f * BrakeAmount);
        float SpeedFactor = FMath::Clamp(FMath::Abs(ForwardSpeed) / 400.f, 0.f, 1.f);
        float Sign = ForwardSpeed < -20.f ? -1.f : 1.f;
        Chassis->AddTorqueInRadians(Up * Steering * Sign * SpeedFactor * 42000000.f);
    }
}

ADriveController::ADriveController()
{
    bShowMouseCursor = false;
    bEnableTouchEvents = true;
}
void ADriveController::SetupInputComponent()
{
    Super::SetupInputComponent();
    InputComponent->BindTouch(IE_Pressed, this, &ADriveController::TouchDown);
    InputComponent->BindTouch(IE_Repeat, this, &ADriveController::TouchMoved);
    InputComponent->BindTouch(IE_Released, this, &ADriveController::TouchUp);
}
void ADriveController::TouchDown(ETouchIndex::Type Finger, FVector Position)
{
    const int32 I = static_cast<int32>(Finger);
    if (I >= 0 && I < 10) { TouchActive[I] = true; TouchPosition[I] = FVector2D(Position.X, Position.Y); }
}
void ADriveController::TouchMoved(ETouchIndex::Type Finger, FVector Position)
{
    const int32 I = static_cast<int32>(Finger);
    if (I >= 0 && I < 10) { TouchActive[I] = true; TouchPosition[I] = FVector2D(Position.X, Position.Y); }
}
void ADriveController::TouchUp(ETouchIndex::Type Finger, FVector Position)
{
    const int32 I = static_cast<int32>(Finger);
    if (I >= 0 && I < 10) TouchActive[I] = false;
}
void ADriveController::OnUnPossess()
{
    for (bool& Active : TouchActive) Active = false;
    Super::OnUnPossess();
}
void ADriveController::PlayerTick(float DeltaSeconds)
{
    Super::PlayerTick(DeltaSeconds);
    ACarPawn* Car = Cast<ACarPawn>(GetPawn());
    if (!Car) return;
    int32 Width = 0, Height = 0;
    GetViewportSize(Width, Height);
    float Steer = 0, Gas = 0, Brake = 0, Reverse = 0;
    if (Width > 0 && Height > 0)
    {
        for (int32 I = 0; I < 10; ++I)
        {
            if (!TouchActive[I]) continue;
            const float X = TouchPosition[I].X / Width;
            const float Y = TouchPosition[I].Y / Height;
            if (Y > 0.72f && X < 0.16f) Steer -= 1.f;
            else if (Y > 0.72f && X < 0.32f) Steer += 1.f;
            else if (Y > 0.72f && X > 0.84f) Gas = 1.f;
            else if (Y > 0.72f && X > 0.68f) Brake = 1.f;
            else if (Y > 0.72f && X > 0.52f) Reverse = 1.f;
        }
    }
    if (IsInputKeyDown(EKeys::A) || IsInputKeyDown(EKeys::Left)) Steer -= 1.f;
    if (IsInputKeyDown(EKeys::D) || IsInputKeyDown(EKeys::Right)) Steer += 1.f;
    if (IsInputKeyDown(EKeys::W) || IsInputKeyDown(EKeys::Up)) Gas = 1.f;
    if (IsInputKeyDown(EKeys::SpaceBar)) Brake = 1.f;
    if (IsInputKeyDown(EKeys::S) || IsInputKeyDown(EKeys::Down)) Reverse = 1.f;
    Car->Steering = FMath::Clamp(Steer, -1.f, 1.f);
    Car->Gas = Gas; Car->Brake = Brake; Car->Reverse = Reverse;
}

void ADriveHUD::DrawHUD()
{
    Super::DrawHUD();
    if (!Canvas) return;
    const float W = Canvas->SizeX, H = Canvas->SizeY;
    const float Y = H * 0.74f, BH = H * 0.20f, BW = W * 0.13f;
    auto Button = [this, W, Y, BW, BH](float X, const FString& Label, FLinearColor Colour)
    {
        DrawRect(Colour, W * X, Y, BW, BH);
        DrawText(Label, FLinearColor::White, W * X + BW * 0.23f, Y + BH * 0.3f, nullptr, 1.4f, false);
    };
    Button(0.02f, TEXT("LEFT"), FLinearColor(0.04f,0.12f,0.20f,0.65f));
    Button(0.18f, TEXT("RIGHT"), FLinearColor(0.04f,0.12f,0.20f,0.65f));
    Button(0.53f, TEXT("REV"), FLinearColor(0.10f,0.13f,0.25f,0.65f));
    Button(0.69f, TEXT("BRAKE"), FLinearColor(0.30f,0.07f,0.07f,0.70f));
    Button(0.85f, TEXT("GAS"), FLinearColor(0.05f,0.25f,0.10f,0.70f));
}

ADriveGameMode::ADriveGameMode()
{
    DefaultPawnClass = ACarPawn::StaticClass();
    PlayerControllerClass = ADriveController::StaticClass();
    HUDClass = ADriveHUD::StaticClass();
}
void ADriveGameMode::BeginPlay()
{
    Super::BeginPlay();
    FActorSpawnParameters Params;
    AStaticMeshActor* Ground = GetWorld()->SpawnActor<AStaticMeshActor>(AStaticMeshActor::StaticClass(), FVector(0,0,-50), FRotator::ZeroRotator, Params);
    UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
    if (Ground && Cube)
    {
        UStaticMeshComponent* Mesh = Ground->GetStaticMeshComponent();
        Mesh->SetMobility(EComponentMobility::Movable);
        Mesh->SetStaticMesh(Cube);
        Mesh->SetWorldScale3D(FVector(200.f,200.f,1.f));
        Mesh->SetCollisionProfileName(TEXT("BlockAll"));
    }
    ADirectionalLight* Sun = GetWorld()->SpawnActor<ADirectionalLight>(ADirectionalLight::StaticClass(), FVector(0,0,1000), FRotator(-45,-30,0), Params);
    if (Sun) Sun->SetActorEnableCollision(false);
    GetWorld()->SpawnActor<ASkyLight>(ASkyLight::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, Params);
}
