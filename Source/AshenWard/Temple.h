#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Temple.generated.h"

UCLASS()
class ASHENWARD_API ATemple : public AActor
{
    GENERATED_BODY()
public:
    ATemple();
    virtual void OnConstruction(const FTransform& Transform) override;
    virtual void PostRegisterAllComponents() override;
    virtual void BeginPlay() override;

    static TArray<FVector> Piers();
private:
    void Assemble();
};
