#include "Eclipse.h"
#include "WardGame.h"
#include "Components/SphereComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

AEclipse::AEclipse()
{
    PrimaryActorTick.bCanEverTick=true;
    Orb=CreateDefaultSubobject<USphereComponent>("CoreHitbox");
    SetRootComponent(Orb);
    Orb->InitSphereRadius(117);
    Orb->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Orb->SetCollisionObjectType(ECC_WorldDynamic);
    Orb->SetCollisionResponseToAllChannels(ECR_Ignore);
    Orb->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
    Orb->SetCollisionResponseToChannel(ECC_WorldDynamic,ECR_Block);
    Heart=CreateDefaultSubobject<UStaticMeshComponent>("BlackSun");
    Lines=CreateDefaultSubobject<UInstancedStaticMeshComponent>("Orbits");
    Sparks=CreateDefaultSubobject<UInstancedStaticMeshComponent>("Filaments");
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Ball(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Box(TEXT("/Engine/BasicShapes/Cube.Cube"));
    Heart->SetStaticMesh(Ball.Object);
    Lines->SetStaticMesh(Box.Object);
    Sparks->SetStaticMesh(Box.Object);
    for(auto C:{Heart.Get(),static_cast<UStaticMeshComponent*>(Lines.Get()),static_cast<UStaticMeshComponent*>(Sparks.Get())}){
        C->SetupAttachment(Orb);
        C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        C->SetCastShadow(false);
        C->SetCanEverAffectNavigation(false);
    }
    Light=CreateDefaultSubobject<UPointLightComponent>("Radiance");
    Light->SetupAttachment(Orb);
    Light->SetUseInverseSquaredFalloff(false);
    Light->SetCastShadows(false);
    Light->SetAttenuationRadius(730.f);
    Light->SetIntensity(0);
}

AEclipse* AEclipse::Spawn(UWorld* World,FVector At,ESigil Type,FVector End)
{
    auto A=World->SpawnActor<AEclipse>(At,FRotator::ZeroRotator);
    A->Anchor=At;
    A->Destination=End;
    A->Kind=Type;
    auto Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Temple/M_Rune.M_Rune"));
    A->Glow=UMaterialInstanceDynamic::Create(Base,A);
    A->Gold=UMaterialInstanceDynamic::Create(Base,A);
    A->Lines->SetMaterial(0,A->Glow);
    A->Sparks->SetMaterial(0,A->Gold);
    A->Heart->SetVisibility(Type==ESigil::Eye);
    A->Glow->SetVectorParameterValue("Tint",FLinearColor(6,.05,.025));
    A->Gold->SetVectorParameterValue("Tint",FLinearColor(4,1.52,.23));
    if(Type==ESigil::Eye){
        auto Dark=UMaterialInstanceDynamic::Create(Base,A);
        Dark->SetVectorParameterValue("Tint",FLinearColor(.009,.001,.018));
        A->Heart->SetMaterial(0,Dark);
        A->Heart->SetRelativeScale3D(FVector(1.86));
        A->Orb->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        A->Light->SetLightColor(FLinearColor(1,.012,.08));
    }else if(Type!=ESigil::Cinders){
        A->SetLifeSpan(Type==ESigil::Bolt?.57f:Type==ESigil::Slip?.33f:.92f);
        A->Light->SetLightColor(Type==ESigil::Slip?FLinearColor(.08,.72,1):FLinearColor(.66,.27,1));
    }
    return A;
}

// World-space line segments are collected into two batches, one per emissive material.
void AEclipse::Stroke(FVector A,FVector B,double Width,bool Hot)
{
    const FVector D=B-A;
    (Hot?Flares:Strokes).Emplace(D.Rotation(),(A+B)*.5-GetActorLocation(),FVector(D.Size()+Width*.34,Width,Width)/100.);
}

void AEclipse::Circle(FVector Origin,FVector U,FVector V,double R,double Width,int Count,bool Hot)
{
    FVector Prev=Origin+U*R;
    for(int I=1;I<=Count;++I){
        float Angle=I*2.f*PI/Count;
        FVector P=Origin+R*(U*FMath::Cos(Angle)+V*FMath::Sin(Angle));
        Stroke(Prev,P,Width,Hot);Prev=P;
    }
}

void AEclipse::HitEye(int Damage)
{
    if(Kind!=ESigil::Eye||HP<=0)return;
    HP=FMath::Max(0,HP-Damage);
    auto G=GetWorld()->GetAuthGameMode<AWardMode>();
    G->HitFlash=.17f;
    Flash=.18f;
    if(!HP){
        Orb->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        G->WinEye(GetActorLocation());
        Destroy();
    }
}

void AEclipse::Lightning(FVector A,FVector B,int Seed)
{
    FRandomStream R(Seed+int(Age*10.f));
    FVector P=A;
    for(int I=1;I<=16;++I){
        FVector Q=FMath::Lerp(A,B,I/16.)+(I==16?FVector::ZeroVector:R.VRand()*62);
        Stroke(P,Q,5.25);
        Stroke(P+FVector(3,4,0),Q+FVector(3,4,0),3,true);
        if(I%3==0){
            FVector K=Q+R.VRand()*132;
            Stroke(Q,K,3);
            Stroke(K,K+R.VRand()*92,1.6,true);
        }
        P=Q;
    }
}

void AEclipse::DrawEye(float Dt)
{
    auto G=GetWorld()->GetAuthGameMode<AWardMode>();
    const FVector Player=G->Hero->GetActorLocation();
    const FVector O=Anchor+FVector(0,0,24*FMath::Sin(2.2*Age));
    SetActorLocation(O);
    const FVector F=(Player-O).GetSafeNormal2D();
    const FVector U(-F.Y,F.X,0), V=FVector::UpVector;
    const FVector Front=O+F*96.;
    Flash=FMath::Max(0.f,Flash-Dt);
    Glow->SetVectorParameterValue("Tint",Flash>0?FLinearColor(9,5,4):FLinearColor(7,.021,.036));
    Light->SetIntensity(21+7*FMath::Sin(5*Age)+Flash*140);
    Circle(O,U,V,103,7,60);
    Circle(O,U,V,143,2.4,64,true);
    Circle(O,U,V,190,2.1,72);
    Circle(Front,U,V,33+5*FMath::Sin(Age*4),5,32,true);
    for(int K=-1;K<=1;K+=2){
        FVector P=Front-U*85;
        for(int I=1;I<=16;I++){
            float A=PI*I/16;
            FVector Q=Front-U*(85*FMath::Cos(A))+V*(K*45*FMath::Sin(A));
            Stroke(P,Q,4);P=Q;
        }
    }
    Stroke(Front-V*22,Front+V*22,9);
    for(int K=0;K<24;++K){
        double A=Age*.31+K*PI/12.;
        FVector N=U*FMath::Cos(A)+V*FMath::Sin(A);
        FVector T=U*FMath::Sin(A)-V*FMath::Cos(A);
        Stroke(O+N*153,O+N*176,3.8,true);
        if(K%3==0){
            FVector Tip=O+N*(246+10*FMath::Sin(Age*3));
            Stroke(O+N*191+T*17,Tip,4,true);
            Stroke(O+N*191-T*17,Tip,4,true);
        }
    }
    for(int K=0;K<HP;++K){
        double A=-Age*.62+K*2*PI/MaxHP;
        FVector N=U*FMath::Cos(A)+V*FMath::Sin(A);
        FVector T=U*FMath::Sin(A)-V*FMath::Cos(A);
        Stroke(O+N*127-T*13,O+N*127+T*13,12);
    }
    if(Warning<=0){
        if((Delay-=Dt)>0)return;
        Target=Player; Target.Z=4;
        Warning=1.65f;
        G->Play("Omen",Player,.69f);
    }
    Warning-=Dt;
    const FVector X=FVector::ForwardVector,Y=FVector::RightVector;
    Circle(Target,X,Y,Hazard,8,64);
    Circle(Target,X,Y,Hazard*FMath::Max(.02f,Warning/1.65f),4,56,true);
    for(int I=0;I<12;++I){
        FVector Dir=FRotator(0,I*30+Age*40,0).Vector();
        Stroke(Target+Dir*Hazard,Target+Dir*(Hazard-36),6);
        Stroke(Target+Dir*Hazard,Target+Dir*Hazard+V*32,3,true);
    }
    if(Warning<=0){
        Warning=0;
        Delay=HP<=2?1.95f:3.2f;
        G->Play("Thunder",Target,.78f);
        Spawn(GetWorld(),Target+V*85,ESigil::Bolt);
        if(FVector::Dist2D(Target,Player)<=Hazard)G->Hero->WoundPlayer();
    }
}

void AEclipse::Tick(float Dt)
{
    Super::Tick(Dt);
    auto G=GetWorld()->GetAuthGameMode<AWardMode>();
    if(!G||!G->Hero||!Glow)return;
    Age+=Dt;
    Strokes.Reset();Flares.Reset();
    const FVector Up=FVector::UpVector;
    if(Kind==ESigil::Eye){
        DrawEye(Dt);
        if(IsActorBeingDestroyed())return;
    }else if(Kind==ESigil::Cinders){
        for(int I=0;I<270;I++){
            const double A=I*2.39996, R=130+FMath::Fmod(I*73.,2850.);
            FVector P(R*FMath::Cos(A)+48*FMath::Sin(Age*.7+I),R*FMath::Sin(A),FMath::Fmod(I*137.+Age*(18+I%27),690.));
            double Size=.65+.5*FMath::Sin(Age*2+I);
            Stroke(P,P+Up*Size*3,Size,I%3!=0);
        }
    }else{
        float T=FMath::Min(1.f,Age/(Kind==ESigil::Slip?.33f:Kind==ESigil::Bolt?.57f:.92f));
        float Bright=1-T;
        Glow->SetVectorParameterValue("Tint",(Kind==ESigil::Slip?FLinearColor(.08,5,9):FLinearColor(2.6,.47,10))*Bright);
        Gold->SetVectorParameterValue("Tint",FLinearColor(5,6,9)*Bright);
        Light->SetIntensity(32*Bright*Bright);
        if(Kind==ESigil::Slip){
            FVector Side=((Destination-Anchor).GetSafeNormal2D()^Up);
            for(int I=0;I<8;I++){
                FVector D=Up*(I*19-67)+Side*(I%2?24:-24);
                Stroke(FMath::Lerp(Anchor,Destination,double(T))+D,Destination+D,2.8,I%3==0);
            }
            Circle(Destination,Side,Up,38+51*T,4*Bright,40);
        }else{
            if(Kind==ESigil::Bolt && T<.68)Lightning(Anchor+Up*1470,Anchor-Up*84,123);
            FVector Bottom=Anchor-Up*82;
            Circle(Bottom,FVector::ForwardVector,FVector::RightVector,42+195*T,5*Bright,56);
            FRandomStream R(831);
            for(int I=0;I<(Kind==ESigil::Bolt?26:56);++I){
                FVector Ray=R.VRand();
                FVector P=Anchor+Ray*(42+T*(Kind==ESigil::Bolt?216:514))-Up*(T*T*135);
                Stroke(P,P+Ray*(15+Bright*54),3.7*Bright,I%3==0);
            }
        }
    }
    auto Submit=[](UInstancedStaticMeshComponent* C,const TArray<FTransform>& Instances){
        if(C->GetInstanceCount()!=Instances.Num()){
            C->ClearInstances();
            if(!Instances.IsEmpty())C->AddInstances(Instances,false,false,false);
        }else if(!Instances.IsEmpty())C->BatchUpdateInstancesTransforms(0,Instances,false,true,true);
    };
    Submit(Lines,Strokes); Submit(Sparks,Flares);
}
