#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Eclipse.generated.h"

enum class ESigil : uint8 { Eye, Cinders, Bolt, Slip, Collapse };

UCLASS()
class AEclipse : public AActor
{
    GENERATED_BODY()
public:
    AEclipse();
    static AEclipse* Spawn(UWorld* World,FVector At,ESigil Kind,FVector End=FVector::ZeroVector);
    virtual void Tick(float Dt) override;
    void HitEye(int Damage=1);
    int HP=5,MaxHP=5;
    float Warning=0,Flash=0;
    FVector Target=FVector::ZeroVector;
    static constexpr float Hazard=295.f;
private:
    UPROPERTY()
    TObjectPtr<class USphereComponent> Orb;
    UPROPERTY()
    TObjectPtr<class UStaticMeshComponent> Heart;
    UPROPERTY()
    TObjectPtr<class UPointLightComponent> Light;
    UPROPERTY()
    TObjectPtr<class UInstancedStaticMeshComponent> Lines;
    UPROPERTY()
    TObjectPtr<class UInstancedStaticMeshComponent> Sparks;
    UPROPERTY()
    TObjectPtr<class UMaterialInstanceDynamic> Glow;
    UPROPERTY()
    TObjectPtr<class UMaterialInstanceDynamic> Gold;
    FVector Anchor,Destination;
    ESigil Kind=ESigil::Cinders;
    float Age=0,Delay=2.3f;
    TArray<FTransform> Strokes,Flares;
    void Stroke(FVector A,FVector B,double Width,bool Hot=false);
    void Circle(FVector Origin,FVector U,FVector V,double R,double Width,int Count,bool Hot=false);
    void DrawEye(float Dt);
    void Lightning(FVector A,FVector B,int Seed);
};
