#include "Magic.h"
#include "WardGame.h"
#include "Eclipse.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SphereComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

AWardEffect::AWardEffect()
{
    PrimaryActorTick.bCanEverTick=true;
    Zone=CreateDefaultSubobject<USphereComponent>("Radius");
    SetRootComponent(Zone);
    Zone->InitSphereRadius(16);
    Zone->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Zone->SetCollisionResponseToAllChannels(ECR_Ignore);
    Zone->SetCollisionResponseToChannel(ECC_Pawn,ECR_Block);
    Zone->SetCollisionResponseToChannel(ECC_WorldStatic,ECR_Block);
    Zone->SetCollisionResponseToChannel(ECC_WorldDynamic,ECR_Block);
    Zone->SetGenerateOverlapEvents(false);
    Core=CreateDefaultSubobject<UStaticMeshComponent>("Core");
    Shards=CreateDefaultSubobject<UInstancedStaticMeshComponent>("Sparks");
    IceSpikes=CreateDefaultSubobject<UInstancedStaticMeshComponent>("IceSpikes");
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cone(TEXT("/Engine/BasicShapes/Cone.Cone"));
    IceSpikes->SetStaticMesh(Cone.Object);
    Light=CreateDefaultSubobject<UPointLightComponent>("Light");
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Ball(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Box(TEXT("/Engine/BasicShapes/Cube.Cube"));
    Core->SetStaticMesh(Ball.Object);
    Shards->SetStaticMesh(Box.Object);
    for(auto C:{Core.Get(),static_cast<UStaticMeshComponent*>(Shards.Get()),static_cast<UStaticMeshComponent*>(IceSpikes.Get())}){
        C->SetupAttachment(Zone);
        C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        C->SetCastShadow(false);
    }
    Light->SetupAttachment(Zone);
    Light->SetUseInverseSquaredFalloff(false);
    Light->SetCastShadows(false);
    Light->SetAttenuationRadius(600);
}

AWardEffect* AWardEffect::Create(UWorld* World,FVector At,bool bFrost,float Radius,FVector Direction)
{
    auto G=World->GetAuthGameMode<AWardMode>();
    auto FX=World->SpawnActor<AWardEffect>(At,FRotator::ZeroRotator);
    FX->bIce=bFrost;
    FX->Range=Radius;
    FX->bProjectile=!Direction.IsNearlyZero();
    FX->Velocity=Direction*2430;
    FX->Zone->IgnoreActorWhenMoving(G->Hero,true);
    auto Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Temple/M_Rune.M_Rune"));
    FX->Glow=UMaterialInstanceDynamic::Create(Base,FX);
    FX->Glow->SetVectorParameterValue("Tint",bFrost?FLinearColor(.2,4,9):FLinearColor(10,2,.08));
    FX->Core->SetMaterial(0,FX->Glow);
    FX->Shards->SetMaterial(0,FX->Glow);
    FX->IceSpikes->SetMaterial(0,FX->Glow);
    FX->Light->SetLightColor(bFrost?FLinearColor(.06,.61,1):FLinearColor(1,.16,.02));
    FX->Light->SetIntensity(28);
    FX->Core->SetRelativeScale3D(FVector(.31));
    FX->Zone->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    if(!FX->bProjectile){
        FX->Zone->SetSphereRadius(Radius);
        G->Area(At,bFrost);
        FX->Zone->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        FX->Core->SetVisibility(false);
    }
    FX->SetLifeSpan(FX->bProjectile?3.f:(bFrost?.72f:.48f));
    return FX;
}

void AWardEffect::Detonate(FVector Where,AActor* Direct)
{
    if(!bProjectile||IsActorBeingDestroyed())return;
    bProjectile=false;
    Zone->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    if(auto Z=Cast<AZed>(Direct))Z->Impact(true,false,100);
    if(auto Eye=Cast<AEclipse>(Direct))Eye->HitEye();
    Create(GetWorld(),Where,false,Range);
    Destroy();
}

void AWardEffect::Tick(float Dt)
{
    Super::Tick(Dt);
    Age+=Dt;
    Shards->ClearInstances();
    IceSpikes->ClearInstances();
    if(bProjectile){
        FHitResult Hit;
        AddActorWorldOffset(Velocity*Dt,true,&Hit);
        if(Hit.bBlockingHit){Detonate(Hit.Location,Hit.GetActor());return;}
        Glow->SetVectorParameterValue("Tint",FLinearColor(10,2+FMath::Sin(Age*42),.11));
        FQuat Axis=Velocity.Rotation().Quaternion();
        for(int I=0;I<32;I++){
            float U=I/32.f, A=I*.62f+Age*23;
            FVector P(-U*FMath::Min(205.f,2430*Age),FMath::Sin(A)*19*(1-U),FMath::Cos(A)*19*(1-U));
            Shards->AddInstance(FTransform(Axis,Axis.RotateVector(P),FVector(.16,.065,.065)*(1-U)));
        }
        return;
    }
    float T=FMath::Clamp(Age/(bIce?.72f:.48f),0.f,1.f);
    float R=Range*(1-FMath::Square(1-T));
    Light->SetIntensity(58*FMath::Square(1-T));
    Glow->SetVectorParameterValue("Tint",(bIce?FLinearColor(.15,5,11):FLinearColor(12,1.8,.07))*(1-T));
    for(int I=0;I<72;I++){
        FRotator Rot(0,5*I,0);
        FVector Dir=Rot.Vector();
        double Z=bIce?-80:8;
        Shards->AddInstance(FTransform(Rot,Dir*R+FVector(0,0,Z),{.085,.00085*R,.11*(1-T)}));
        double H=(I%5+1)*.34*(1-T);
        if(bIce){
            IceSpikes->AddInstance(FTransform(FRotator(-23,5*I,0),Dir*(R*.93)+FVector(0,0,Z+H*44),{.3,.24,H}));
            Shards->AddInstance(FTransform(FRotator(42,5*I,45),Dir*(R*.8)+FVector(0,0,Z+H*190),FVector(.045)));
        }else{
            FVector Ray=FRotator(I*37%140-65,5*I,0).Vector();
            Shards->AddInstance(FTransform(Ray.Rotation(),Ray*R*(.4+.12*(I%5)),{H*.49,.052,.052}));
        }
    }
}
