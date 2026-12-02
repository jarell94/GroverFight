#pragma once

#include "GameFramework/SaveGame.h"
#include "HomesteadProgress.h"
#include "RingMode.h"
#include "HomesteadMode.generated.h"

UCLASS()
class GROVERFIGHT_API UHomesteadSave : public USaveGame
{
    GENERATED_BODY()
public:
    Homestead::Progress Read() const;
    void Write(const Homestead::Progress& Value);

    UPROPERTY(SaveGame)
    bool bEnemyDefeated = false;
    UPROPERTY(SaveGame)
    bool bLootTaken = false;
    UPROPERTY(SaveGame)
    bool bPowered = false;
    UPROPERTY(SaveGame)
    bool bAssigned = false;
    UPROPERTY(SaveGame)
    bool bUsedHealing = false;
    UPROPERTY(SaveGame)
    int32 Part = 0;
    UPROPERTY(SaveGame)
    int32 StoredPart = 0;
    UPROPERTY(SaveGame)
    int32 Scrap = 0;
    UPROPERTY(SaveGame)
    int32 StoredScrap = 0;
    UPROPERTY(SaveGame)
    int32 HealingItems = 0;
};

UCLASS()
class GROVERFIGHT_API AHomesteadMode : public ARingMode
{
    GENERATED_BODY()
public:
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;

    bool IsMission() const { return !Practice && !bDuel; }
    bool IsFighting() const { return bFighting; }
    const Homestead::Progress& GetProgress() const { return Progress; }
    const FString& GetFeedback() const { return Feedback; }
    FString Prompt() const;
    FString Objective() const;

protected:
    virtual FBox2D CombatBounds() const override;

private:
    enum class Station { None, Generator, Survivor, Storage, Bench, Salvage };
    Station NearbyStation() const;
    void Interact();
    bool CommitProgress(const Homestead::Progress& Next);
    void BuildStronghold();
    void RefreshStronghold();
    void UpdateMissionView(float DeltaSeconds);
    void EnterMission();
    void ResetEncounter();

    UPROPERTY()
    TObjectPtr<AActor> Settlement;
    UPROPERTY()
    TObjectPtr<AActor> PoweredProps;
    UPROPERTY()
    TObjectPtr<AActor> Loot;
    UPROPERTY()
    TObjectPtr<ARingFighter> Survivor;
    UPROPERTY()
    TObjectPtr<class UAudioComponent> Hum;
    UPROPERTY()
    TObjectPtr<class USoundWaveProcedural> HumWave;

    Homestead::Progress Progress;
    FString Feedback;
    FVector2D SavedPosition = FVector2D::ZeroVector;
    int SavedHealth = 100;
    float HazardCooldown = 0;
    double CameraYaw = 0;
    double CameraPitch = 14;
    bool bDuel = false;
    bool bFighting = false;
    bool bFreshCamera = true;
};
