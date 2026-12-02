#include "RingMode.h"
#include "RingScene.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/StaticMesh.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"
#include "InputCoreTypes.h"
#include "Modules/ModuleManager.h"

IMPLEMENT_PRIMARY_GAME_MODULE(FDefaultGameModuleImpl, GroverFight, "GroverFight");

using V = FVector2D;

ARingFighter::ARingFighter()
{
    Combat=CreateDefaultSubobject<UCombatComponent>(TEXT("Combat"));
    SetActorEnableCollision(false);
    GetCharacterMovement()->GravityScale=0;
}

FBox2D ARingMode::CombatBounds() const
{
    return FBox2D(V(-490,-250), V(490,250));
}

V ARingMode::Bound(V Position) const
{
    const FBox2D Bounds=CombatBounds();
    return V(FMath::Clamp(Position.X,Bounds.Min.X,Bounds.Max.X),
             FMath::Clamp(Position.Y,Bounds.Min.Y,Bounds.Max.Y));
}

static V Side(V F) { return V(-F.Y,F.X); }

static Ring::Direction DirectionOf(V Walk,V F)
{
    if (Walk.IsNearlyZero()) return Ring::Neutral;
    double A=Walk|F, B=Walk|Side(F);
    if (std::abs(A)>=std::abs(B)) return A>0 ? Ring::Forward : Ring::Back;
    return B>0 ? Ring::Right : Ring::Left;
}

void UCombatComponent::Step(UCombatComponent& Other,V Walk,double Dt,const FBox2D& Bounds)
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
    Pos.X=FMath::Clamp(Pos.X,Bounds.Min.X,Bounds.Max.X);
    Pos.Y=FMath::Clamp(Pos.Y,Bounds.Min.Y,Bounds.Max.Y);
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
    PlayerFighter=GetWorld()->SpawnActor<ARingFighter>();
    Cpu=GetWorld()->SpawnActor<ARingFighter>();
    if (!ensure(PlayerFighter && Cpu)) return;
    PlayerFighter->GetCharacterMovement()->DisableMovement();
    Cpu->GetCharacterMovement()->DisableMovement();
    PlayerFighter->BuildProxy(FLinearColor(.04f,.42f,.33f));
    Cpu->BuildProxy(FLinearColor(.66f,.15f,.06f));
    Arena=CreateSceneRoot(*GetWorld());
    RingScene::Box(*Arena,FVector(0,0,-25),FVector(1100,640,50),FLinearColor(.16f,.19f,.22f));
    for (int SideSign : {-1,1})
    {
        RingScene::Box(*Arena,FVector(0,SideSign*320,43),FVector(1120,20,86),FLinearColor(.21f,.24f,.29f));
        RingScene::Light(*Arena,FVector(SideSign*340,-240,420),FLinearColor(.72f,.84f,1),12500,1450);
    }
    Camera=GetWorld()->SpawnActor<ACameraActor>();
    Camera->GetCameraComponent()->SetFieldOfView(80);
    if (auto* PC=GetWorld()->GetFirstPlayerController()) BindPlayer(*PC);
    ResetRound();
    UpdatePresentation(0);
}

void ARingMode::ResetRound()
{
    auto& A=*PlayerFighter->Combat;
    auto& B=*Cpu->Combat;
    A.S=B.S=Ring::State{};
    A.Pos=V(Practice?-64:-240,0);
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
    if (!PC || !PlayerFighter || !Cpu || !BindPlayer(*PC)) return;
    auto& A=*PlayerFighter->Combat;
    auto& B=*Cpu->Combat;
    auto Press=[PC](FKey K){return PC->WasInputKeyJustPressed(K);};
    if (Press(EKeys::T))
    {
        Practice=!Practice;
        ResetRound();
    }
    if (Practice && Press(EKeys::F))
    {
        ResetRound();
        B.S.hp=20;
    }
    if (Press(EKeys::R)) ResetRound();
    if (Press(EKeys::Tab)) Debug=!Debug;
    if (Practice && Press(EKeys::V)) FlatPractice=!FlatPractice;
    if (A.S.hp && B.S.hp)
    {
        const V Walk=ReadWalk(*PC);
        QueueCombatInput(*PC,Walk);
        Simulate(Walk,DeltaSeconds,Practice);
        if (!Practice)
        {
            if (!A.S.hp) ++Losses;
            else if (!B.S.hp) ++Wins;
        }
    }
    UpdatePresentation(DeltaSeconds);
}

V ARingMode::ReadWalk(const APlayerController& PC) const
{
    auto Down=[&PC](FKey Key){return PC.IsInputKeyDown(Key);};
    const double Forward=Down(EKeys::W)-Down(EKeys::S);
    const double Right=Down(EKeys::D)-Down(EKeys::A);
    if (UsesFlatHUD()) return V(Right,-Forward).GetSafeNormal();
    const FVector Facing=Camera->GetActorForwardVector();
    const V Axis=V(Facing.X,Facing.Y).GetSafeNormal();
    return (Axis*Forward+Side(Axis)*Right).GetSafeNormal();
}

void ARingMode::QueueCombatInput(const APlayerController& PC,V Walk)
{
    auto& A=*PlayerFighter->Combat;
    auto Press=[&PC](FKey Key){return PC.WasInputKeyJustPressed(Key);};
    const auto Dir=DirectionOf(Walk,(Cpu->Combat->Pos-A.Pos).GetSafeNormal());
    if (Press(EKeys::J)) A.S.Queue(Ring::Light,Dir);
    if (Press(EKeys::K)) A.S.Queue(Ring::Heavy,Dir);
    if (Press(EKeys::L)) A.S.Queue(Ring::Grab,Dir);
    if (Press(EKeys::SpaceBar)) A.S.Queue(Ring::Evade,Dir);
    A.S.guard=PC.IsInputKeyDown(EKeys::LeftShift);
}

void ARingMode::Simulate(V Walk,float DeltaSeconds,bool Passive)
{
    auto& A=*PlayerFighter->Combat;
    auto& B=*Cpu->Combat;
    const auto Bounds=CombatBounds();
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
        if (!Passive && Think<=0 && Delta.Size()<164 && B.S.move==Ring::Idle)
        {
            int Choice=FMath::RandRange(0,6);
            B.S.guard=Choice==0;
            if (Choice) B.S.Queue(Choice==1?Ring::Grab:Choice<=3?Ring::Light:Ring::Heavy,
                Choice==5?Ring::Forward:Choice==6?Ring::Back:Ring::Neutral);
            Think=FMath::FRandRange(.54f,.94f);
        }
        A.Step(B,Walk,Dt,Bounds);
        B.Step(A,Passive?V::ZeroVector:Delta.Size()>130?Aim*.78:Side(Aim)*(.34*std::sin(Clock*3)),Dt,Bounds);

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
        if (!A.S.hp || !B.S.hp) break;
    }
}

AActor* ARingMode::CreateSceneRoot(UWorld& World)
{
    auto* Actor=World.SpawnActor<AActor>();
    auto* Root=NewObject<USceneComponent>(Actor);
    Actor->SetRootComponent(Root);
    Actor->AddInstanceComponent(Root);
    Root->RegisterComponent();
    return Actor;
}

bool ARingMode::BindPlayer(APlayerController& PC) const
{
    if (!Camera || !PlayerFighter) return false;
    if (PC.GetPawn()!=PlayerFighter) PC.Possess(PlayerFighter);
    if (PC.GetViewTarget()!=Camera) PC.SetViewTarget(Camera);
    return true;
}

void ARingMode::UpdateFighters()
{
    for (ARingFighter* Fighter : {PlayerFighter.Get(),Cpu.Get()})
    {
        const auto& F=*Fighter->Combat;
        const FVector Position(F.Pos.X,F.Pos.Y,0);
        const bool Moving=F.S.move==Ring::Idle &&
            FVector::DistSquared(Fighter->GetActorLocation(),Position)>.01;
        Fighter->SetActorLocation(Position);
        Fighter->SetActorRotation(FVector(F.Face.X,F.Face.Y,0).Rotation());
        Fighter->PoseProxy(Clock,Moving);
    }
}

void ARingMode::UpdatePresentation(float DeltaSeconds)
{
    UpdateFighters();
    const V Mid=(PlayerFighter->Combat->Pos+Cpu->Combat->Pos)*.5;
    const double Gap=FVector2D::Distance(PlayerFighter->Combat->Pos,Cpu->Combat->Pos);
    const FVector Target(Mid.X,Mid.Y,100);
    const FVector Desired=Target+FVector(-.24,-1,.62)*(440+Gap*.62);
    const FVector Location=DeltaSeconds>0
        ? FMath::VInterpTo(Camera->GetActorLocation(),Desired,DeltaSeconds,9)
        : Desired;
    Camera->SetActorLocationAndRotation(Location,(Target-Location).Rotation());
}

void ARingFighter::BuildProxy(FLinearColor Color)
{
    const auto Dark=Color*.45f;
    for (int Index=0;Index<6;++Index)
        Parts.Add(RingScene::Shape(*this,NAME_None,Index==1?TEXT("Sphere"):TEXT("Cube"),
                                   Index==0 || Index==1 ? Color : Dark));
}

void ARingFighter::PoseProxy(double Clock, bool Moving)
{
    const auto& S=Combat->S;
    const auto Frame=Ring::Data(S.move);
    const double Air=FMath::Clamp(S.air/.20,0.,1.)*72;
    double Peak=Frame.impact;
    if (S.move==Ring::Rush)
        Peak+=.115*FMath::Clamp(std::round((S.age-Peak)/.115),0.,2.);
    const double Reach=Frame.damage ? FMath::Max(0.,1.-std::abs(S.age-Peak)/.14) : 0.;
    const bool Kick=S.move==Ring::Kick;
    const bool LeftPunch=S.move==Ring::Cross || (S.move==Ring::Rush && Peak==Frame.impact+.115);
    const double Crouch=S.move==Ring::Slip ? 34 : 0;
    const double Guard=S.guard && S.move==Ring::Idle ? 33 : 0;
    const double Stride=Moving ? 24*std::sin(Clock*12) : 0;
    const double Bob=2*std::sin(Clock*(Moving ? 24 : 6));
    const double Lean=S.move==Ring::Stagger ? -20 : 20*Reach;
    const FVector Hip(0,0,83+Air-Crouch);
    const FVector Chest(Lean,0,127+Air-Crouch+Bob);
    auto Limb=[this,&S](int Index,FVector From,FVector To,double Width)
    {
        if (!S.hp)
        {
            From=FVector(From.Z-85,From.Y,20);
            To=FVector(To.Z-85,To.Y,20);
        }
        const FVector Span=To-From;
        Parts[Index]->SetRelativeLocationAndRotation((From+To)*.5,Span.Rotation());
        Parts[Index]->SetRelativeScale3D(FVector(Span.Size(),Width,Width)/100);
    };
    Limb(0,Hip,Chest,42);
    Limb(1,Chest+FVector(0,0,12),Chest+FVector(0,0,44),30);
    Limb(2,Chest+FVector(0,23,-5),Chest+FVector(23+(Kick || LeftPunch ? 0 : 73*Reach),27,-24+Guard+(S.move==Ring::Lift?60*Reach:0)),15);
    Limb(3,Chest+FVector(0,-23,-5),Chest+FVector(19+(LeftPunch ? 76*Reach : 0),-25,-28+Guard),15);
    Limb(4,Hip+FVector(0,13,0),FVector(14+Stride+(Kick?112*Reach:0),20,10+Air+(Kick?87*Reach:0)),19);
    Limb(5,Hip+FVector(0,-13,0),FVector(-20-Stride,-19,10+Air),19);
}
