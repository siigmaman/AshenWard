#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Magic.generated.h"

class USphereComponent;
class UPointLightComponent;
class UInstancedStaticMeshComponent;

UCLASS()
class AWardEffect : public AActor
{
    GENERATED_BODY()
public:
    AWardEffect();
    virtual void Tick(float Dt) override;
    static AWardEffect* Create(UWorld* World,FVector At,bool bFrost,float Radius,FVector Direction=FVector::ZeroVector);
    void Detonate(FVector Where,AActor* Direct);
private:
    UPROPERTY()
    TObjectPtr<USphereComponent> Zone;
    UPROPERTY()
    TObjectPtr<UPointLightComponent> Light;
    UPROPERTY()
    TObjectPtr<UInstancedStaticMeshComponent> Shards;
    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> Core;
    UPROPERTY()
    TObjectPtr<UInstancedStaticMeshComponent> IceSpikes;
    UPROPERTY()
    TObjectPtr<UMaterialInstanceDynamic> Glow;
    float Age=0,Range=0;
    bool bIce=false,bProjectile=false;
    FVector Velocity=FVector::ZeroVector;
};
