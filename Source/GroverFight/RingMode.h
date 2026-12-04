#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "Rules.h"
#include "RingMode.generated.h"

class USceneComponent;
class UStaticMeshComponent;
class USpringArmComponent;
class UCameraComponent;
class UMaterialInstanceDynamic;

UCLASS(ClassGroup=(Combat), meta=(BlueprintSpawnableComponent))
class GROVERFIGHT_API UCombatComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    Ring::State S;
    FVector2D Pos=FVector2D::ZeroVector, Face=FVector2D(1,0), Travel=FVector2D::ZeroVector;
    float Flash=0;
    UFUNCTION(BlueprintCallable, Category="Combat")
    void LightAttack() { S.Queue(Ring::Light,Ring::Neutral); }
    UFUNCTION(BlueprintPure, Category="Combat")
    int32 GetHealth() const { return S.hp; }
    void Step(UCombatComponent& Other,FVector2D Walk,double Dt);
};

UCLASS()
class GROVERFIGHT_API ARingFighter : public ACharacter
{
    GENERATED_BODY()
public:
    ARingFighter();
    virtual void BeginPlay() override;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Combat")
    TObjectPtr<UCombatComponent> Combat;

    // Third-person camera, used by the player's fighter.
    UPROPERTY(VisibleAnywhere, Category="Camera")
    TObjectPtr<USpringArmComponent> Boom;
    UPROPERTY(VisibleAnywhere, Category="Camera")
    TObjectPtr<UCameraComponent> View;

    // Simple 3D body built from engine shapes. Rig is the parent that tips over on a KO.
    UPROPERTY()
    TObjectPtr<USceneComponent> Rig;
    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> Torso;
    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> Head;
    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> FistL;
    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> FistR;
    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> LegL;
    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> LegR;
    UPROPERTY()
    TObjectPtr<UMaterialInstanceDynamic> Paint;
    UPROPERTY()
    TObjectPtr<UMaterialInstanceDynamic> Glove;
    FLinearColor Tint=FLinearColor::White;

    void SetTint(FLinearColor InTint);
    // Poses the body parts from the combat state. Call once per frame.
    void UpdateVisual(double Clock);
};

UCLASS()
class GROVERFIGHT_API ARingMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    ARingMode();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    UPROPERTY()
    TObjectPtr<ARingFighter> PlayerFighter;
    UPROPERTY()
    TObjectPtr<ARingFighter> Cpu;
    double PauseLeft=0, Think=0, Clock=0;
    int Wins=0, Losses=0;
    bool Debug=false;
    void ResetRound();
    // Moves the 3D fighters to match the combat simulation.
    void Sync();
};

UCLASS()
class GROVERFIGHT_API ARingHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
};
