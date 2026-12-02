#include "HomesteadMode.h"
#include "RingScene.h"
#include "Camera/CameraActor.h"
#include "Components/AudioComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWaveProcedural.h"

namespace
{
const FString SaveSlot(TEXT("HomesteadFirstPlayable"));
const FVector2D Home(0,0), Site(2390,0), Salvage(2580,115);
const FVector2D Cable(820,0);
const FVector2D Generator(40,-230), Bench(-210,215), Storage(-220,-205);
const FVector2D SurvivorHome(140,220), SurvivorWork(-210,310);
const FLinearColor Concrete(.18f,.22f,.24f), Steel(.11f,.17f,.20f), Rust(.45f,.19f,.07f),
    Amber(1,.57f,.23f), Warm(1,.82f,.56f), Blue(.61f,.76f,1);
FVector At(FVector2D Point,double Z) { return FVector(Point.X,Point.Y,Z); }
}

Homestead::Progress UHomesteadSave::Read() const
{
    return {bEnemyDefeated,bLootTaken,bPowered,bAssigned,bUsedHealing,
            Part,StoredPart,Scrap,StoredScrap,HealingItems};
}

void UHomesteadSave::Write(const Homestead::Progress& Value)
{
    bEnemyDefeated=Value.EnemyDefeated;
    bLootTaken=Value.LootTaken;
    bPowered=Value.Powered;
    bAssigned=Value.Assigned;
    bUsedHealing=Value.UsedHealing;
    Part=Value.Part;
    StoredPart=Value.StoredPart;
    Scrap=Value.Scrap;
    StoredScrap=Value.StoredScrap;
    HealingItems=Value.HealingItems;
}

void AHomesteadMode::BeginPlay()
{
    Super::BeginPlay();
    if (!PlayerFighter || !Cpu || !Camera) return;
    if (auto* Save=Cast<UHomesteadSave>(UGameplayStatics::LoadGameFromSlot(SaveSlot,0)))
        Progress=Save->Read();
    BuildStronghold();
    EnterMission();
}

void AHomesteadMode::BuildStronghold()
{
    Settlement=CreateSceneRoot(*GetWorld());
    PoweredProps=CreateSceneRoot(*GetWorld());
    Loot=CreateSceneRoot(*GetWorld());
    auto Box=[this](FVector Pos,FVector Size,FLinearColor Color)
    {
        RingScene::Box(*Settlement,Pos,Size,Color);
    };

    Box(FVector(1140,0,-36),FVector(3240,800,72),Concrete);
    Box(FVector(0,0,-7),FVector(780,800,14),Steel);
    Box(FVector(2430,0,-5),FVector(650,800,10),Rust*.5f);
    for (int Sign : {-1,1})
    {
        Box(FVector(0,Sign*400,102),FVector(780,30,204),Steel);
        Box(FVector(430,Sign*370,81),FVector(54,59,162),Concrete);
        Box(FVector(1320,Sign*400,39),FVector(1650,26,78),Concrete);
        Box(FVector(2410,Sign*398,103),FVector(680,30,206),Steel);
        RingScene::Box(*PoweredProps,FVector(0,Sign*352,210),FVector(180,24,23),Warm);
        RingScene::Light(*PoweredProps,FVector(0,Sign*274,244),Warm,18000,620);
    }
    Box(FVector(-391,0,103),FVector(29,800,206),Steel);
    Box(FVector(2749,0,90),FVector(30,800,180),Steel);
    Box(FVector(430,0,167),FVector(54,787,29),Concrete);
    Box(At(Generator,44),FVector(120,72,88),Rust);
    Box(At(Generator+FVector2D(0,11),94),FVector(95,49,13),Steel);
    Box(At(Storage,32),FVector(105,76,64),Concrete);
    Box(At(Storage,66),FVector(110,81,11),Steel);
    Box(At(Bench,83),FVector(132,68,14),Concrete);
    for (int Sign : {-1,1})
        Box(At(Bench+FVector2D(Sign*52,0),39),FVector(12,60,78),Steel);
    for (int X=685;X<=1840;X+=165)
        Box(FVector(X,0,1),FVector(74,6,2),Amber*.5f);
    Box(At(Salvage,20),FVector(105,88,40),Steel);
    Box(At(Cable,3),FVector(34,235,6),Rust);
    RingScene::Light(*PoweredProps,At(Cable,28),Amber,150,125);
    RingScene::Box(*Loot,At(Salvage,54),FVector(44,38,29),Amber);
    RingScene::Light(*Loot,At(Salvage,99),Amber,450,180);
    RingScene::Light(*Settlement,FVector(135,0,310),Blue,2300,520);
    RingScene::Light(*Settlement,FVector(900,0,430),Blue,18200,1120);
    RingScene::Light(*Settlement,FVector(1830,-85,440),Blue,18300,1100);
    RingScene::Light(*Settlement,FVector(2470,-185,365),Blue,11500,810);

    Survivor=GetWorld()->SpawnActor<ARingFighter>();
    Survivor->BuildProxy(FLinearColor(.67f,.54f,.20f));
    Survivor->SetActorTickEnabled(false);

    Hum=NewObject<UAudioComponent>(Settlement);
    Hum->SetupAttachment(Settlement->GetRootComponent());
    Hum->SetRelativeLocation(At(Generator,70));
    Hum->bAutoActivate=false;
    Hum->SetVolumeMultiplier(.12f);
    Settlement->AddInstanceComponent(Hum);
    Hum->RegisterComponent();

    HumWave=NewObject<USoundWaveProcedural>(this);
    HumWave->SetSampleRate(22050);
    HumWave->NumChannels=1;
    HumWave->Duration=INDEFINITELY_LOOPING_DURATION;
    Hum->SetSound(HumWave);
}

void AHomesteadMode::RefreshStronghold()
{
    Settlement->SetActorHiddenInGame(!IsMission());
    Loot->SetActorHiddenInGame(!IsMission() || Progress.LootTaken);
    PoweredProps->SetActorHiddenInGame(!IsMission() || !Progress.Powered);
    // Hidden actors can still contribute point lights.
    TArray<USceneComponent*> Components;
    PoweredProps->GetRootComponent()->GetChildrenComponents(true,Components);
    for (auto* Component : Components)
        Component->SetVisibility(IsMission() && Progress.Powered);
    Components.Reset();
    Settlement->GetRootComponent()->GetChildrenComponents(true,Components);
    for (auto* Component : Components) Component->SetVisibility(IsMission());
    Components.Reset();
    Loot->GetRootComponent()->GetChildrenComponents(true,Components);
    for (auto* Component : Components) Component->SetVisibility(IsMission() && !Progress.LootTaken);

    Survivor->SetActorHiddenInGame(!IsMission());
    Survivor->SetActorLocation(At(Progress.Assigned ? SurvivorWork : SurvivorHome,0));
    Survivor->SetActorRotation(FRotator(0,Progress.Assigned ? -90 : 180,0));
    Survivor->PoseProxy(0);
    if (!IsMission() || !Progress.Powered)
    {
        Hum->Stop();
        HumWave->ResetAudio();
    }
}

FBox2D AHomesteadMode::CombatBounds() const
{
    if (!IsMission()) return Super::CombatBounds();
    if (bFighting) return FBox2D(FVector2D(1740,-343),FVector2D(2705,343));
    return FBox2D(FVector2D(-350,-343),FVector2D(2705,343));
}

void AHomesteadMode::ResetEncounter()
{
    auto& Enemy=*Cpu->Combat;
    Enemy.S=Ring::State{};
    Enemy.Pos=Site;
    Enemy.Face=FVector2D(-1,0);
    Enemy.Flash=0;
    bFighting=false;
    PauseLeft=Think=Clock=0;
}

void AHomesteadMode::EnterMission()
{
    Arena->SetActorHiddenInGame(true);
    Arena->GetRootComponent()->SetVisibility(false,true);
    auto& Player=*PlayerFighter->Combat;
    Player.S=Ring::State{};
    Player.S.hp=SavedHealth;
    Player.Pos=SavedPosition;
    Player.Face=FVector2D(1,0);
    Player.Flash=0;
    ResetEncounter();
    if (Progress.EnemyDefeated) Cpu->Combat->S.hp=0;
    RefreshStronghold();
    bFreshCamera=true;
    if (Camera && GetWorld()->GetFirstPlayerController()) UpdateMissionView(0);
}

bool AHomesteadMode::CommitProgress(const Homestead::Progress& Next)
{
    auto* Save=NewObject<UHomesteadSave>(this);
    Save->Write(Next);
    if (!UGameplayStatics::SaveGameToSlot(Save,SaveSlot,0))
    {
        Feedback=TEXT("Save failed. Try again.");
        return false;
    }
    Progress=Next;
    RefreshStronghold();
    return true;
}

AHomesteadMode::Station AHomesteadMode::NearbyStation() const
{
    if (bFighting || !PlayerFighter->Combat->S.hp) return Station::None;
    const FVector2D Pos=PlayerFighter->Combat->Pos;
    const FVector2D SurvivorPosition=Progress.Assigned ? SurvivorWork : SurvivorHome;
    const FVector2D Stations[]={Generator,SurvivorPosition,Storage,Bench,Salvage};
    double Nearest=148;
    Station Result=Station::None;
    for (int Index=0;Index<UE_ARRAY_COUNT(Stations);++Index)
    {
        if (Index==4 && Progress.LootTaken) continue;
        const double Distance=FVector2D::Distance(Pos,Stations[Index]);
        if (Distance>=Nearest) continue;
        Nearest=Distance;
        Result=static_cast<Station>(Index+1);
    }
    return Result;
}

FString AHomesteadMode::Prompt() const
{
    if (!PlayerFighter->Combat->S.hp) return TEXT("R  /  Recover at the stronghold");
    if (bFighting) return TEXT("Defeat the salvage guard");
    if (Progress.Powered && FVector2D::Distance(PlayerFighter->Combat->Pos,Cable)<225)
        return TEXT("Live cable across the road");
    switch (NearbyStation())
    {
        case Station::Generator: return Progress.Powered ? TEXT("E  /  Check generator") : TEXT("E  /  Inspect or repair generator");
        case Station::Survivor: return TEXT("E  /  Talk to Morgan");
        case Station::Storage: return TEXT("E  /  Store carried supplies");
        case Station::Bench: return TEXT("E  /  Use workbench");
        case Station::Salvage: return TEXT("E  /  Collect regulator and scrap");
        default: return FString();
    }
}

FString AHomesteadMode::Objective() const
{
    if (Progress.UsedHealing) return TEXT("Power restored  /  Field dressing tested");
    if (Progress.HealingItems) return TEXT("Take the dressing outside and use it after losing health [Q]");
    if (Progress.Assigned) return TEXT("Craft a field dressing at the workbench");
    if (Progress.Powered) return TEXT("Speak to Morgan to assign the workbench");
    if (Progress.StoredPart) return TEXT("Install the regulator at the generator");
    if (Progress.LootTaken) return TEXT("Return home and deposit supplies in storage");
    if (Progress.EnemyDefeated) return TEXT("Collect the salvage");
    return TEXT("Find a regulator at the salvage yard beyond the east gate");
}

void AHomesteadMode::Interact()
{
    auto Next=Progress;
    FString Success;
    switch (NearbyStation())
    {
        case Station::Generator:
            if (!Next.Repair())
            {
                Feedback=Next.Powered ? TEXT("Generator running. Workbench online.")
                    : TEXT("Generator needs one voltage regulator in stronghold storage.");
                return;
            }
            Success=TEXT("Regulator installed. Power restored.");
            break;
        case Station::Survivor:
            if (!Next.Assign())
            {
                Feedback=Next.Assigned ? TEXT("Morgan is working at the bench.")
                    : TEXT("Morgan: The salvage yard has a voltage regulator. Bring it and three scrap back to storage.");
                return;
            }
            Success=TEXT("Morgan assigned to the workbench.");
            break;
        case Station::Storage:
            if (!Next.Store())
            {
                Feedback=TEXT("No carried supplies to deposit.");
                return;
            }
            Success=TEXT("Supplies transferred to stronghold storage.");
            break;
        case Station::Bench:
            if (!Next.Craft())
            {
                Feedback=!Next.Powered ? TEXT("Workbench needs power.") :
                    !Next.Assigned ? TEXT("Talk to Morgan to assign the workbench.") :
                    TEXT("A field dressing requires three stored scrap.");
                return;
            }
            Success=TEXT("Field dressing crafted. Press Q outside to use it.");
            break;
        case Station::Salvage:
            if (!Next.TakeLoot()) return;
            Success=TEXT("Collected one voltage regulator and three scrap.");
            break;
        default:
            return;
    }
    if (CommitProgress(Next)) Feedback=MoveTemp(Success);
}

void AHomesteadMode::Tick(float DeltaSeconds)
{
    auto* PC=GetWorld()->GetFirstPlayerController();
    if (!PC || !PlayerFighter || !Cpu || !Settlement || !BindPlayer(*PC)) return;
    auto Press=[PC](FKey Key){return PC->WasInputKeyJustPressed(Key);};
    auto& Player=*PlayerFighter->Combat;
    if (Press(EKeys::H) && !Practice)
    {
        bDuel=!bDuel;
        if (bDuel)
        {
            SavedPosition=Player.Pos;
            SavedHealth=Player.S.hp;
            Arena->SetActorHiddenInGame(false);
            Arena->GetRootComponent()->SetVisibility(true,true);
            ResetRound();
            RefreshStronghold();
            UpdatePresentation(0);
        }
        else EnterMission();
        return;
    }
    if (Press(EKeys::T) && !bDuel)
    {
        Practice=!Practice;
        if (Practice)
        {
            SavedPosition=Player.Pos;
            SavedHealth=Player.S.hp;
            Arena->SetActorHiddenInGame(false);
            Arena->GetRootComponent()->SetVisibility(true,true);
            ResetRound();
            RefreshStronghold();
            UpdatePresentation(0);
        }
        else EnterMission();
        return;
    }
    if (!IsMission())
    {
        Super::Tick(DeltaSeconds);
        return;
    }

    AGameModeBase::Tick(DeltaSeconds);
    if (Press(EKeys::Tab)) Debug=!Debug;
    if (!Player.S.hp && Press(EKeys::R))
    {
        SavedPosition=Home;
        SavedHealth=100;
        EnterMission();
        Feedback=TEXT("Recovered at home. Carried supplies are intact.");
        return;
    }
    HazardCooldown=FMath::Max(0.f,HazardCooldown-DeltaSeconds);
    if (Player.S.hp)
    {
        const FVector2D Walk=ReadWalk(*PC);
        if (bFighting)
        {
            QueueCombatInput(*PC,Walk);
            Simulate(Walk,DeltaSeconds,false);
            if (!Cpu->Combat->S.hp)
            {
                auto Next=Progress;
                Next.EnemyDefeated=true;
                if (CommitProgress(Next))
                {
                    bFighting=false;
                    Player.S=Ring::State{Player.S.hp};
                    Feedback=TEXT("Salvage guard defeated.");
                }
                // A failed save leaves the encounter active so it can retry without another fight.
            }
            else if (!Player.S.hp) Feedback=TEXT("Defeated. Press R to recover at the stronghold.");
        }
        else
        {
            Player.Pos=Bound(Player.Pos+Walk*(290*FMath::Min(DeltaSeconds,.1f)));
            if (!Walk.IsNearlyZero()) Player.Face=Walk;
            Clock+=DeltaSeconds;
            if (!Progress.EnemyDefeated && Player.Pos.X>=1900)
            {
                bFighting=true;
                Feedback=TEXT("Salvage guard spotted.");
            }
            if (Progress.Powered && HazardCooldown<=0 && Player.S.hp>1 &&
                FMath::Abs(Player.Pos.X-Cable.X)<25 && FMath::Abs(Player.Pos.Y-Cable.Y)<117)
            {
                Player.S.hp=FMath::Max(1,Player.S.hp-12);
                HazardCooldown=2;
                Feedback=TEXT("Live cable. Step clear.");
            }
            if (Press(EKeys::E)) Interact();
        }
        if (Press(EKeys::Q))
        {
            auto Next=Progress;
            int Health=Player.S.hp;
            if (bFighting || Player.Pos.X<450)
                Feedback=TEXT("Use the dressing outside the gate, after combat.");
            else if (!Next.UseHealing(Health))
                Feedback=Health==100 ? TEXT("Health is already full.") : TEXT("No field dressing carried.");
            else if (CommitProgress(Next))
            {
                Player.S.hp=Health;
                Feedback=TEXT("Field dressing applied.");
            }
        }
    }
    if (Progress.Powered)
    {
        const double Distance=FVector2D::Distance(Player.Pos,Generator);
        Hum->SetVolumeMultiplier(.18f*FMath::Clamp(1.-Distance/570.,0.,1.));
        if (HumWave->GetAvailableAudioByteCount()<22050)
        {
            TArray<int16> Samples;
            Samples.SetNumUninitialized(22050);
            for (int Index=0;Index<Samples.Num();++Index)
            {
                const double Phase=2*PI*Index/22050.;
                Samples[Index]=int16(3600*FMath::Sin(60*Phase)+1800*FMath::Sin(120*Phase));
            }
            HumWave->QueueAudio(reinterpret_cast<const uint8*>(Samples.GetData()),Samples.Num()*sizeof(int16));
        }
        if (!Hum->IsPlaying()) Hum->Play();
    }
    UpdateMissionView(DeltaSeconds);
}

void AHomesteadMode::UpdateMissionView(float DeltaSeconds)
{
    if (bFighting && PlayerFighter->Combat->S.hp)
    {
        UpdatePresentation(DeltaSeconds);
        bFreshCamera=true;
        return;
    }
    auto* PC=GetWorld()->GetFirstPlayerController();
    float X=0,Y=0;
    PC->GetInputMouseDelta(X,Y);
    CameraYaw=FMath::UnwindDegrees(CameraYaw+X*.22);
    CameraPitch=FMath::Clamp(CameraPitch+Y*.18,5.,55.);
    const FRotator Look(-CameraPitch,CameraYaw,0);
    const FVector Pivot=At(PlayerFighter->Combat->Pos,145);
    const FVector Offset=Look.RotateVector(FVector(-285,58,0));
    // Keep the camera inside the perimeter and above the low walls.
    FVector Position=Pivot+Offset;
    Position.X=FMath::Clamp(Position.X,-370.,2730.);
    Position.Y=FMath::Clamp(Position.Y,-375.,375.);
    const FVector Target=Pivot+Look.Vector()*260;
    Camera->SetActorLocationAndRotation(
        bFreshCamera ? Position : FMath::VInterpTo(Camera->GetActorLocation(),Position,DeltaSeconds,14),
        (Target-Position).Rotation());
    bFreshCamera=false;
    UpdateFighters();
}
