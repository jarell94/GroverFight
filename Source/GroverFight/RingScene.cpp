#include "RingScene.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"

UStaticMeshComponent* RingScene::Shape(AActor& Owner, FName Name, const TCHAR* Mesh, FLinearColor Color)
{
    auto* Part = NewObject<UStaticMeshComponent>(&Owner, Name);
    Part->SetMobility(EComponentMobility::Movable);
    Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    const FString Path = FString::Printf(TEXT("/Engine/BasicShapes/%s.%s"), Mesh, Mesh);
    Part->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, *Path));
    Part->SetupAttachment(Owner.GetRootComponent());
    Owner.AddInstanceComponent(Part);
    Part->RegisterComponent();
    if (auto* Material = Part->CreateDynamicMaterialInstance(0))
        Material->SetVectorParameterValue(TEXT("Color"), Color);
    return Part;
}

void RingScene::Box(AActor& Owner, FVector Location, FVector Size, FLinearColor Color)
{
    auto* Part = Shape(Owner, NAME_None, TEXT("Cube"), Color);
    Part->SetRelativeLocation(Location);
    Part->SetRelativeScale3D(Size / 100);
}

void RingScene::Light(AActor& Owner, FVector Location, FLinearColor Color, float Intensity, float Radius)
{
    auto* Lamp = NewObject<UPointLightComponent>(&Owner);
    Lamp->SetupAttachment(Owner.GetRootComponent());
    Lamp->SetRelativeLocation(Location);
    Lamp->SetMobility(EComponentMobility::Movable);
    Lamp->SetIntensity(Intensity);
    Lamp->SetAttenuationRadius(Radius);
    Lamp->SetLightColor(Color);
    Lamp->SetCastShadows(false);
    Owner.AddInstanceComponent(Lamp);
    Lamp->RegisterComponent();
}
