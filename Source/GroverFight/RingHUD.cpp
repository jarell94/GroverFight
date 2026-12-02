#include "RingMode.h"
#include "HomesteadMode.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/World.h"

void ARingHUD::DrawHUD()
{
    Super::DrawHUD();
    auto* M=Cast<ARingMode>(GetWorld()->GetAuthGameMode());
    if (!Canvas || !M || !M->Cpu || !M->PlayerFighter) return;
    auto* Mission=Cast<AHomesteadMode>(M);
    const bool bMission=Mission && Mission->IsMission();
    using P=FVector2D;
    using C=FLinearColor;
    const C Ink(.008,.014,.025), Grid(.05,.10,.14), Mint(.06,.93,.65),
        Coral(1,.16,.08), Gold(1,.7,.12), White(.9,.96,1);
    float Z=FMath::Min(Canvas->ClipX/1280.f,Canvas->ClipY/720.f);
    P Origin((Canvas->ClipX-1280*Z)*.5,(Canvas->ClipY-720*Z)*.5);
    if (M->UsesFlatHUD()) DrawRect(Ink,0,0,Canvas->ClipX,Canvas->ClipY);
    auto Box=[&](double X,double Y,double W,double H,C Tint)
    {
        DrawRect(Tint,Origin.X+X*Z,Origin.Y+Y*Z,W*Z,H*Z);
    };
    auto Line=[&](P A,P B,double Width,C Tint)
    {
        A=Origin+A*Z; B=Origin+B*Z;
        DrawLine(A.X,A.Y,B.X,B.Y,Tint,Width*Z);
    };
    auto Label=[&](double X,double Y,FString T,C Tint,float Size=1.2f)
    {
        DrawText(T,Tint,Origin.X+X*Z,Origin.Y+Y*Z,GEngine->GetSmallFont(),Z*Size);
    };
    auto Floor=[](P A){return P(640+A.X,435+A.Y*.56);};
    auto& A=*M->PlayerFighter->Combat;
    auto& B=*M->Cpu->Combat;
    if (M->UsesFlatHUD())
    {
    Box(90,267,1100,336,C(.021,.044,.066));
    for(int I=-550;I<=550;I+=50)
        Line(Floor(P(I,-300)),Floor(P(I,300)),1,Grid);
    for(int I=-300;I<=300;I+=50)
        Line(Floor(P(-550,I)),Floor(P(550,I)),1,Grid);
    Box(90,604,550,4,Mint);
    Box(640,604,550,4,Coral);
    }
    if (!bMission)
    {
        Label(555,22,TEXT("GROVER  /  FIGHT"),White,1.5f);
        Label(595,55,FString::Printf(TEXT("%02d  :  %02d"),M->Wins,M->Losses),Gold,1.7f);
    }
    auto Bar=[&](UCombatComponent& F,int X,C Tint,const TCHAR* Name)
    {
        auto& S=F.S;
        Label(X,20,FString::Printf(TEXT("%s    %03d    /    %s"),Name,S.hp,
            S.guard && S.move==Ring::Idle?TEXT("Guard"):UTF8_TO_TCHAR(Ring::Data(S.move).label)),Tint,1.45f);
        Box(X,56,460,16,Grid);
        Box(X,56,S.hp*4.6,16,S.hp<=20?Gold:Tint);
        if (M->Debug)
            Label(X,84,FString::Printf(TEXT("t %.2f   pulse %d   buffer %d   air %.2f   gap %.0f"),
                S.age,S.pulse,int(S.queued),S.air,(A.Pos-B.Pos).Size()),White);
    };
    Bar(A,55,Mint,TEXT("01   YOU"));
    if (bMission)
    {
        if (Mission->IsFighting()) Bar(B,765,Coral,TEXT("SALVAGE GUARD"));
        const auto& Progress=Mission->GetProgress();
        Box(52,145,505,106,C(.01,.022,.03,.87));
        Label(68,153,FString::Printf(TEXT("HOMESTEAD    /    %s"),Progress.Powered?TEXT("POWER ON"):TEXT("POWER OFF")),Gold);
        Label(68,181,FString::Printf(TEXT("CARRY    Regulator %d    Scrap %d    Dressing %d"),Progress.Part,Progress.Scrap,Progress.HealingItems),White);
        Label(68,204,FString::Printf(TEXT("STORAGE    Regulator %d    Scrap %d"),Progress.StoredPart,Progress.StoredScrap),White);
        Label(68,226,FString::Printf(TEXT("MORGAN    %s    /    Dressing costs 3 stored scrap"),Progress.Assigned?TEXT("Workbench"):TEXT("Unassigned")),White);
        Box(52,589,870,104,C(.01,.022,.03,.87));
        Label(68,598,Mission->Objective(),Gold,1.3f);
        Label(68,625,Mission->Prompt(),Mint,1.3f);
        Label(68,650,Mission->GetFeedback(),White);
        Label(68,675,TEXT("WASD Move   Mouse Look   E Interact   Q Heal   H Duel   T Practice   Tab Debug"),White,1.f);
        if (Mission->IsFighting())
            Label(68,561,TEXT("J Combo   K Heavy   Away + K Launch   Toward + K Flurry   Shift Guard   Space Dodge   L Grab"),White,1.f);
        return;
    }
    Bar(B,765,Coral,M->Practice?TEXT("02   DUMMY"):TEXT("02   CPU"));
    Label(90,698,M->Practice?TEXT("PRACTICE    /    F   Set up finisher     R   Restore dummy     T   Exit practice     V   Toggle view"):TEXT("T   Enter practice     H   Return to Homestead"),Mint,1.f);
    auto Figure=[&](UCombatComponent& F,C Tint)
    {
        auto& S=F.S;
        auto D=Ring::Data(S.move);
        P Base=Floor(F.Pos), Up(0,-1), Axis(F.Face.X,F.Face.Y*.56);
        Line(Base-P(43,0),Base+P(43,0),12,Ink);
        if (!S.hp) { Line(Base-Axis*56,Base+Axis*52,22,Tint); return; }
        if (M->Debug && D.damage) Line(Base,Base+Axis*D.reach,3,Gold);
        if (F.Flash>0) Tint=White;
        P Feet=Base+Up*(S.air>0?65*FMath::Min(1.,S.air/.18):0.);
        double Peak=D.impact;
        if (S.move==Ring::Rush) Peak+=.115*FMath::Clamp(std::round((S.age-Peak)/.115),0.,2.);
        double Extend=D.damage?FMath::Max(0.,1.-std::abs(S.age-Peak)/(S.move==Ring::Rush?.065:.14)):0.;
        P Hip=Feet+Up*(S.move==Ring::Slip?27:50);
        P Chest=Hip+Up*(37+2*std::sin(M->Clock*6))+Axis*(S.move==Ring::Stagger?-19:8+20*Extend);
        P Head=Chest+Up*25;
        bool Kick=S.move==Ring::Kick;
        auto Limb=[&](P From,P To,int Width,C Color)
        {
            Line(From,To,Width+5,Ink);
            Line(From,To,Width,Color);
        };
        Limb(Hip,Feet-Axis*31,13,Tint);
        Limb(Hip,Feet+Axis*(30+(Kick?120*Extend:0))+Up*(Kick?91*Extend:0),14,Tint);
        Limb(Hip,Chest,28,Tint);
        Box(Head.X-13,Head.Y-14,26,28,Ink);
        Box(Head.X-11,Head.Y-12,22,24,Tint);
        Box(Head.X-8+4*Axis.X,Head.Y-4,16,5,Ink);
        bool Block=S.guard && S.move==Ring::Idle;
        P Hand=Chest+Axis*(33+(Kick?0:79*Extend))+Up*(Block?24:S.move==Ring::Lift?43*Extend:6);
        Limb(Chest,Chest-Axis*14-Up*23,10,Tint);
        Limb(Chest-Axis*14-Up*23,Chest+Axis*18,10,Tint);
        Limb(Chest,Hand,12,Tint);
        Box(Hand.X-9,Hand.Y-9,18,18,Block||D.damage?Gold:White);
    };
    if (M->UsesFlatHUD())
    {
        if (A.Pos.Y<B.Pos.Y) { Figure(A,Mint); Figure(B,Coral); }
        else { Figure(B,Coral); Figure(A,Mint); }
    }
    Label(90,633,TEXT("WASD   Move       J   Light       K   Heavy       L   Grab       SHIFT   Guard       SPACE   Dodge       R   Reset       TAB   Debug"),White);
    Label(90,672,TEXT("J J J   Combo        Away + K   Launch        Toward + K   Flurry        L   Finish a grounded rival at 20 HP or less"),Gold);
    if (!A.S.hp || !B.S.hp)
    {
        Box(440,266,400,116,Ink);
        Label(520,280,A.S.hp?TEXT("YOU WIN"):TEXT("CPU WINS"),A.S.hp?Mint:Coral,2.6f);
        Label(537,344,TEXT("R    /    NEXT ROUND"),White,1.4f);
    }
}
