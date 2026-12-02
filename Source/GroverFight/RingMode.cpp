#include "RingMode.h"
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
    PlayerFighter=GetWorld()->SpawnActor<ARingFighter>();
    Cpu=GetWorld()->SpawnActor<ARingFighter>();
    if (!ensure(PlayerFighter && Cpu)) return;
    if (auto* PC=GetWorld()->GetFirstPlayerController()) PC->Possess(PlayerFighter);
    PlayerFighter->GetCharacterMovement()->DisableMovement();
    Cpu->GetCharacterMovement()->DisableMovement();
    ResetRound();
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
    if (!PC || !PlayerFighter || !Cpu) return;
    auto& A=*PlayerFighter->Combat;
    auto& B=*Cpu->Combat;
    auto Press=[PC](FKey K){return PC->WasInputKeyJustPressed(K);};
    auto Down=[PC](FKey K){return PC->IsInputKeyDown(K);};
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
    if (!A.S.hp || !B.S.hp) return;

    V Walk=V(Down(EKeys::D)-Down(EKeys::A),Down(EKeys::S)-Down(EKeys::W)).GetSafeNormal();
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
        if (!Practice && Think<=0 && Delta.Size()<164 && B.S.move==Ring::Idle)
        {
            int Choice=FMath::RandRange(0,6);
            B.S.guard=Choice==0;
            if (Choice) B.S.Queue(Choice==1?Ring::Grab:Choice<=3?Ring::Light:Ring::Heavy,
                Choice==5?Ring::Forward:Choice==6?Ring::Back:Ring::Neutral);
            Think=FMath::FRandRange(.54f,.94f);
        }
        A.Step(B,Walk,Dt);
        B.Step(A,Practice?V::ZeroVector:Delta.Size()>130?Aim*.78:Side(Aim)*(.34*std::sin(Clock*3)),Dt);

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
            if (Practice) break;
            if (A.S.hp) ++Wins; else ++Losses;
            break;
        }
    }
    PlayerFighter->SetActorLocation(FVector(A.Pos.X,A.Pos.Y,100));
    Cpu->SetActorLocation(FVector(B.Pos.X,B.Pos.Y,100));
}
