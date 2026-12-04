#include "RingMode.h"
#include "Camera/CameraComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "Components/LightComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputCoreTypes.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Modules/ModuleManager.h"
#include "UObject/ConstructorHelpers.h"

IMPLEMENT_PRIMARY_GAME_MODULE(FDefaultGameModuleImpl, GroverFight, "GroverFight");

using V = FVector2D;

namespace
{
const TCHAR* ShapeMaterial=TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial");
const FLinearColor Mint(.06f,.93f,.65f), Coral(1.f,.16f,.08f), Gold(1.f,.7f,.12f), Ice(.9f,.96f,1.f);
}

ARingFighter::ARingFighter()
{
    Combat=CreateDefaultSubobject<UCombatComponent>(TEXT("Combat"));
    SetActorEnableCollision(false);
    GetCharacterMovement()->GravityScale=0;
    // The simulation decides where the fighter faces, not the mouse.
    bUseControllerRotationYaw=false;
    bUseControllerRotationPitch=false;
    bUseControllerRotationRoll=false;

    static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeAsset(TEXT("/Engine/BasicShapes/Cube.Cube"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> BallAsset(TEXT("/Engine/BasicShapes/Sphere.Sphere"));

    Rig=CreateDefaultSubobject<USceneComponent>(TEXT("Rig"));
    Rig->SetupAttachment(RootComponent);
    auto Part=[this](const TCHAR* Name,UStaticMesh* Mesh,FVector Scale)
    {
        auto* C=CreateDefaultSubobject<UStaticMeshComponent>(Name);
        C->SetupAttachment(Rig);
        C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        if (Mesh) C->SetStaticMesh(Mesh);
        C->SetRelativeScale3D(Scale);
        return C;
    };
    UStaticMesh* Cube=CubeAsset.Succeeded()?CubeAsset.Object.Get():nullptr;
    UStaticMesh* Ball=BallAsset.Succeeded()?BallAsset.Object.Get():nullptr;
    Torso=Part(TEXT("Torso"),Cube,FVector(.42,.55,.7));
    Head=Part(TEXT("Head"),Ball,FVector(.3,.3,.3));
    FistL=Part(TEXT("FistL"),Ball,FVector(.17,.17,.17));
    FistR=Part(TEXT("FistR"),Ball,FVector(.17,.17,.17));
    LegL=Part(TEXT("LegL"),Cube,FVector(.2,.2,.8));
    LegR=Part(TEXT("LegR"),Cube,FVector(.2,.2,.8));

    // Camera sits behind the fighter. The fighter always turns to face the rival,
    // so this keeps both fighters in view.
    Boom=CreateDefaultSubobject<USpringArmComponent>(TEXT("Boom"));
    Boom->SetupAttachment(RootComponent);
    Boom->TargetArmLength=520.f;
    Boom->SetRelativeRotation(FRotator(-14.,0.,0.));
    Boom->SocketOffset=FVector(0,70,60);
    Boom->bUsePawnControlRotation=false;
    Boom->bDoCollisionTest=false;
    Boom->bEnableCameraLag=true;
    Boom->CameraLagSpeed=8.f;
    Boom->bEnableCameraRotationLag=true;
    Boom->CameraRotationLagSpeed=6.f;
    View=CreateDefaultSubobject<UCameraComponent>(TEXT("View"));
    View->SetupAttachment(Boom,USpringArmComponent::SocketName);
    View->bUsePawnControlRotation=false;
}

void ARingFighter::BeginPlay()
{
    Super::BeginPlay();
    auto* Base=LoadObject<UMaterialInterface>(nullptr,ShapeMaterial);
    if (!Base) return;
    Paint=UMaterialInstanceDynamic::Create(Base,this);
    Glove=UMaterialInstanceDynamic::Create(Base,this);
    UStaticMeshComponent* Body[]={Torso,Head,LegL,LegR};
    for (auto* C:Body) C->SetMaterial(0,Paint);
    FistL->SetMaterial(0,Glove);
    FistR->SetMaterial(0,Glove);
    Glove->SetVectorParameterValue(TEXT("Color"),Ice);
    SetTint(Tint);
}

void ARingFighter::SetTint(FLinearColor InTint)
{
    Tint=InTint;
    if (Paint) Paint->SetVectorParameterValue(TEXT("Color"),Tint);
}

void ARingFighter::UpdateVisual(double Clock)
{
    if (!Paint || !Glove || !Rig) return;
    const auto& S=Combat->S;
    const auto D=Ring::Data(S.move);
    const bool Dead=S.hp<=0;
    const bool Kick=S.move==Ring::Kick;
    const bool Block=S.guard && S.move==Ring::Idle;

    // Same strike-extension curve the old 2D drawing used.
    double Peak=D.impact;
    if (S.move==Ring::Rush) Peak+=.115*FMath::Clamp(std::round((S.age-Peak)/.115),0.,2.);
    const double Extend=D.damage?FMath::Max(0.,1.-std::abs(S.age-Peak)/(S.move==Ring::Rush?.065:.14)):0.;

    Paint->SetVectorParameterValue(TEXT("Color"),Combat->Flash>0?Ice:Tint);
    Glove->SetVectorParameterValue(TEXT("Color"),(Block||D.damage)?Gold:Ice);

    // The actor origin is the capsule centre, so the floor is 88 cm below it.
    const double Floor=-88.;
    const double Hip=Floor+80;
    const double Hop=S.air>0?65*FMath::Min(1.,S.air/.18):0.;
    const double Lean=S.move==Ring::Stagger?-19.:0.;
    const double Crouch=S.move==Ring::Slip?-25.:0.;
    const double Bob=2*std::sin(Clock*6);

    if (Dead)
    {
        Rig->SetRelativeRotation(FRotator(-88.,0.,0.));
        Rig->SetRelativeLocation(FVector(0,0,-58));
    }
    else
    {
        Rig->SetRelativeRotation(FRotator::ZeroRotator);
        Rig->SetRelativeLocation(FVector(0,0,Hop));
    }

    Torso->SetRelativeLocation(FVector(Lean,0,Hip+35+Crouch+Bob));
    Head->SetRelativeLocation(FVector(Lean+4,0,Hip+86+Crouch+Bob));
    LegL->SetRelativeLocation(FVector(0,-12,Floor+40));

    // Hook kick swings the right leg forward from the hip.
    const double Swing=Kick?80*Extend:0.;
    const double Rad=FMath::DegreesToRadians(Swing);
    LegR->SetRelativeRotation(FRotator(Swing,0.,0.));
    LegR->SetRelativeLocation(FVector(40*std::sin(Rad),12,Hip-40*std::cos(Rad)));

    const double Shoulder=Hip+60+Crouch+Bob;
    const double Raise=(Block?22.:0.)+(S.move==Ring::Lift?45*Extend:0.);
    FistR->SetRelativeLocation(FVector(Lean+30+(Kick?0.:110*Extend),18,Shoulder-10+Raise));
    FistL->SetRelativeLocation(FVector(Lean+26,-26,Shoulder-14+(Block?22.:0.)));
}

static V Bound(V P)
{
    return V(FMath::Clamp(P.X,-490.,490.),FMath::Clamp(P.Y,-250.,250.));
}

static V Side(V F) { return V(-F.Y,F.X); }

static Ring::Direction DirectionOf(V Walk,V F)
{
    if (Walk.IsNearlyZero()) return Ring::Neutral;
    double A=Walk|F, B=Walk|Side(F);
    if (std::abs(A)>=std::abs(B)) return A>0 ? Ring::Forward : Ring::Back;
    return B>0 ? Ring::Right : Ring::Left;
}

void UCombatComponent::Step(UCombatComponent& Other,V Walk,double Dt)
{
    Flash=FMath::Max(0.f,Flash-float(Dt));
    S.Advance(Dt);
    V Delta=Other.Pos-Pos;
    V Aim=Delta.GetSafeNormal();
    if (S.move==Ring::Idle) Face=Aim;
    if (S.Start(Other.S,Delta.Size(),Face|Aim))
    {
        Face=Aim;
        Travel=S.active==Ring::Forward ? Face : S.active==Ring::Left ? -Side(Face)
              : S.active==Ring::Right ? Side(Face) : -Face;
        // Apply the approach step exactly once on entering an attack.
        if (S.move!=Ring::Slip && Delta.Size()<222)
            Pos+=Face*FMath::Clamp(Delta.Size()-110.,0.,26.);
    }
    if (S.move==Ring::Idle) Pos+=Walk*(Dt*(S.guard?120:290));
    if (S.move==Ring::Slip && S.age<.24) Pos+=Travel*(Dt*720);
    Pos=Bound(Pos);
}

ARingMode::ARingMode()
{
    PrimaryActorTick.bCanEverTick=true;
    PrimaryActorTick.bStartWithTickEnabled=true;
    PrimaryActorTick.TickGroup=TG_PostUpdateWork;
    DefaultPawnClass=nullptr;
    HUDClass=ARingHUD::StaticClass();
}

void ARingMode::BeginPlay()
{
    Super::BeginPlay();
    UWorld* World=GetWorld();

    // Arena: a floor and four low rails, all plain engine shapes.
    auto Block=[World](const TCHAR* MeshPath,FVector Where,FVector Scale,FLinearColor Color)
    {
        auto* Actor=World->SpawnActor<AStaticMeshActor>(Where,FRotator::ZeroRotator);
        if (!Actor) return;
        auto* C=Actor->GetStaticMeshComponent();
        C->SetMobility(EComponentMobility::Movable);
        C->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,MeshPath));
        C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Actor->SetActorScale3D(Scale);
        if (auto* Base=LoadObject<UMaterialInterface>(nullptr,ShapeMaterial))
        {
            auto* Paint=UMaterialInstanceDynamic::Create(Base,Actor);
            Paint->SetVectorParameterValue(TEXT("Color"),Color);
            C->SetMaterial(0,Paint);
        }
    };
    const TCHAR* Plane=TEXT("/Engine/BasicShapes/Plane.Plane");
    const TCHAR* Cube=TEXT("/Engine/BasicShapes/Cube.Cube");
    const FLinearColor Rail(.05f,.45f,.55f);
    Block(Plane,FVector(0,0,0),FVector(11.,5.6,1.),FLinearColor(.02f,.045f,.07f));
    Block(Cube,FVector(0,-280,7.5),FVector(11.,.1,.15),Rail);
    Block(Cube,FVector(0,280,7.5),FVector(11.,.1,.15),Rail);
    Block(Cube,FVector(-550,0,7.5),FVector(.1,5.6,.15),Rail);
    Block(Cube,FVector(550,0,7.5),FVector(.1,5.6,.15),Rail);

    // Two lights so nothing is pitch black: a strong key light and a dim fill from the other side.
    auto Lamp=[World](FRotator Aim,float Intensity)
    {
        if (auto* L=World->SpawnActor<ADirectionalLight>(FVector::ZeroVector,Aim))
        {
            L->GetRootComponent()->SetMobility(EComponentMobility::Movable);
            L->GetLightComponent()->SetIntensity(Intensity);
        }
    };
    Lamp(FRotator(-50.,-35.,0.),4.f);
    Lamp(FRotator(-30.,145.,0.),1.5f);

    PlayerFighter=World->SpawnActor<ARingFighter>();
    Cpu=World->SpawnActor<ARingFighter>();
    if (!ensure(PlayerFighter && Cpu)) return;
    PlayerFighter->SetTint(Mint);
    Cpu->SetTint(Coral);
    if (auto* PC=World->GetFirstPlayerController())
    {
        PC->Possess(PlayerFighter);
        PC->SetViewTarget(PlayerFighter);
    }
    PlayerFighter->GetCharacterMovement()->DisableMovement();
    Cpu->GetCharacterMovement()->DisableMovement();
    ResetRound();
    Sync();
}

void ARingMode::Sync()
{
    if (!PlayerFighter || !Cpu) return;
    for (ARingFighter* F:{PlayerFighter.Get(),Cpu.Get()})
    {
        const auto& C=*F->Combat;
        const double Yaw=FMath::RadiansToDegrees(std::atan2(C.Face.Y,C.Face.X));
        F->SetActorLocation(FVector(C.Pos.X,C.Pos.Y,88));
        F->SetActorRotation(FRotator(0.,Yaw,0.));
        F->UpdateVisual(Clock);
    }
}

void ARingMode::ResetRound()
{
    auto& A=*PlayerFighter->Combat;
    auto& B=*Cpu->Combat;
    A.S=B.S=Ring::State{};
    A.Pos=V(-240,0);
    B.Pos=-A.Pos;
    A.Face=V(1,0);
    B.Face=-A.Face;
    A.Flash=B.Flash=0;
    PauseLeft=Think=Clock=0;
}

void ARingMode::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    auto* PC=GetWorld()->GetFirstPlayerController();
    if (!PC || !PlayerFighter || !Cpu) return;
    auto& A=*PlayerFighter->Combat;
    auto& B=*Cpu->Combat;
    auto Press=[PC](FKey K){return PC->WasInputKeyJustPressed(K);};
    auto Down=[PC](FKey K){return PC->IsInputKeyDown(K);};
    if (Press(EKeys::R)) ResetRound();
    if (Press(EKeys::Tab)) Debug=!Debug;
    if (!A.S.hp || !B.S.hp)
    {
        // Round is over: keep the knocked-out pose on screen and stop the simulation.
        A.Flash=B.Flash=0;
        Sync();
        return;
    }

    // Movement is relative to the camera: W walks toward the rival, S away, A and D circle.
    auto Axis=[&](FKey Plus,FKey Minus){return double(Down(Plus))-double(Down(Minus));};
    V Walk=(A.Face*Axis(EKeys::W,EKeys::S)+Side(A.Face)*Axis(EKeys::D,EKeys::A)).GetSafeNormal();
    auto Dir=DirectionOf(Walk,A.Face);
    if (Press(EKeys::J)) A.S.Queue(Ring::Light,Dir);
    if (Press(EKeys::K)) A.S.Queue(Ring::Heavy,Dir);
    if (Press(EKeys::L)) A.S.Queue(Ring::Grab,Dir);
    if (Press(EKeys::SpaceBar)) A.S.Queue(Ring::Evade,Dir);
    A.S.guard=Down(EKeys::LeftShift);

    // Small simulation steps keep short impact windows intact at low frame rates.
    for (double Remaining=FMath::Min(double(DeltaSeconds),.1); Remaining>0;)
    {
        double Dt=FMath::Min(Remaining,1./120);
        Remaining-=Dt;
        if (PauseLeft>0) { PauseLeft-=Dt; continue; }
        Clock+=Dt;
        Think-=Dt;
        V Delta=A.Pos-B.Pos;
        V Aim=Delta.GetSafeNormal();
        if (Think<=0 && Delta.Size()<164 && B.S.move==Ring::Idle)
        {
            int Choice=FMath::RandRange(0,6);
            B.S.guard=Choice==0;
            if (Choice) B.S.Queue(Choice==1?Ring::Grab:Choice<=3?Ring::Light:Ring::Heavy,
                Choice==5?Ring::Forward:Choice==6?Ring::Back:Ring::Neutral);
            Think=FMath::FRandRange(.54f,.94f);
        }
        A.Step(B,Walk,Dt);
        B.Step(A,Delta.Size()>130?Aim*.78:Side(Aim)*(.34*std::sin(Clock*3)),Dt);

        // Bounded, nonrecursive contact correction, including wall pressure.
        for (int I=0;I<6;++I)
        {
            V Gap=B.Pos-A.Pos;
            if (Gap.Size()>=84) break;
            V Push=(Gap.IsNearlyZero()?V(1,0):Gap.GetSafeNormal())*((84-Gap.Size())*.5);
            A.Pos=Bound(A.Pos-Push);
            B.Pos=Bound(B.Pos+Push);
        }
        auto Hit=[this](UCombatComponent& X,UCombatComponent& Y)
        {
            V Gap=Y.Pos-X.Pos;
            int Result=X.S.Strike(Y.S,Gap.Size(),X.Face|Gap.GetSafeNormal());
            if (!Result) return;
            PauseLeft=Result==2?.055:.025;
            Y.Flash=.10f;
            if (Result==2 && (X.S.move==Ring::Toss || X.S.move==Ring::Kick || X.S.move==Ring::Palm))
                Y.Pos=Bound(Y.Pos+X.Face*88);
        };
        Hit(A,B);
        Hit(B,A);
        if (!A.S.hp || !B.S.hp)
        {
            if (A.S.hp) ++Wins; else ++Losses;
            break;
        }
    }
    Sync();
}
