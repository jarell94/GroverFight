#include "RingMode.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/World.h"

// The arena and fighters are real 3D objects now. The HUD only draws the overlay.
void ARingHUD::DrawHUD()
{
    Super::DrawHUD();
    auto* M=Cast<ARingMode>(GetWorld()->GetAuthGameMode());
    if (!Canvas || !M || !M->Cpu || !M->PlayerFighter) return;
    using P=FVector2D;
    using C=FLinearColor;
    const C Shade(0.f,0.f,0.f,.55f), Track(.05f,.10f,.14f,.85f), Mint(.06f,.93f,.65f),
        Coral(1.f,.16f,.08f), Gold(1.f,.7f,.12f), White(.9f,.96f,1.f);
    float Z=FMath::Min(Canvas->ClipX/1280.f,Canvas->ClipY/720.f);
    P Origin((Canvas->ClipX-1280*Z)*.5,(Canvas->ClipY-720*Z)*.5);
    auto Box=[&](double X,double Y,double W,double H,C Tint)
    {
        DrawRect(Tint,Origin.X+X*Z,Origin.Y+Y*Z,W*Z,H*Z);
    };
    auto Label=[&](double X,double Y,FString T,C Tint,float Size=1.2f)
    {
        DrawText(T,Tint,Origin.X+X*Z,Origin.Y+Y*Z,GEngine->GetSmallFont(),Z*Size);
    };
    auto& A=*M->PlayerFighter->Combat;
    auto& B=*M->Cpu->Combat;

    // Dim strips behind the text so it stays readable over the 3D scene.
    Box(0,0,1280,104,Shade);
    Box(0,618,1280,102,Shade);
    Label(555,22,TEXT("GROVER  /  FIGHT"),White,1.5f);
    Label(595,55,FString::Printf(TEXT("%02d  :  %02d"),M->Wins,M->Losses),Gold,1.7f);
    auto Bar=[&](UCombatComponent& F,int X,C Tint,const TCHAR* Name)
    {
        auto& S=F.S;
        Label(X,20,FString::Printf(TEXT("%s    %03d    /    %s"),Name,S.hp,
            S.guard && S.move==Ring::Idle?TEXT("Guard"):UTF8_TO_TCHAR(Ring::Data(S.move).label)),Tint,1.45f);
        Box(X,56,460,16,Track);
        Box(X,56,S.hp*4.6,16,S.hp<=20?Gold:Tint);
        if (M->Debug)
            Label(X,84,FString::Printf(TEXT("t %.2f   pulse %d   buffer %d   air %.2f   gap %.0f"),
                S.age,S.pulse,int(S.queued),S.air,(A.Pos-B.Pos).Size()),White);
    };
    Bar(A,55,Mint,TEXT("01   YOU"));
    Bar(B,765,Coral,TEXT("02   CPU"));
    Label(90,633,TEXT("W / S   Toward / away       A / D   Circle       J   Light       K   Heavy       L   Grab       SHIFT   Guard       SPACE   Dodge       R   Reset       TAB   Debug"),White);
    Label(90,672,TEXT("J J J   Combo        Away + K   Launch        Toward + K   Flurry        L   Finish a grounded rival at 20 HP or less"),Gold);
    if (!A.S.hp || !B.S.hp)
    {
        Box(440,266,400,116,Shade);
        Label(520,280,A.S.hp?TEXT("YOU WIN"):TEXT("CPU WINS"),A.S.hp?Mint:Coral,2.6f);
        Label(537,344,TEXT("R    /    NEXT ROUND"),White,1.4f);
    }
}
