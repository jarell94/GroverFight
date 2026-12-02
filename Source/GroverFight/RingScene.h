#pragma once

#include "CoreMinimal.h"

class UStaticMeshComponent;

namespace RingScene
{
UStaticMeshComponent* Shape(AActor& Owner, FName Name, const TCHAR* Mesh, FLinearColor Color);
void Box(AActor& Owner, FVector Location, FVector Size, FLinearColor Color);
void Light(AActor& Owner, FVector Location, FLinearColor Color, float Intensity, float Radius);
}
