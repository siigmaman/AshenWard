#include "Temple.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

ATemple::ATemple()
{
    static ConstructorHelpers::FObjectFinder<UStaticMesh> ColumnMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Origin")));
    auto Moon=CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("Moonlight"));
    Moon->SetupAttachment(RootComponent);
    Moon->SetRelativeRotation(FRotator(-47,132,0));
    Moon->SetLightColor(FLinearColor(.46,.69,1));
    Moon->SetIntensity(2.9f);
    Moon->SetDynamicShadowDistanceMovableLight(5500);
    auto Fill=CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("IndigoFill"));
    Fill->SetupAttachment(RootComponent);
    Fill->SetRelativeRotation(FRotator(-25,-36,0));
    Fill->SetIntensity(1.65f);
    Fill->SetLightColor(FLinearColor(.52,.52,1));
    Fill->SetCastShadows(false);
    auto Fog=CreateDefaultSubobject<UExponentialHeightFogComponent>(TEXT("Mist"));
    Fog->SetupAttachment(RootComponent);
    Fog->SetFogDensity(.038f);
    Fog->SetFogHeightFalloff(.21f);
    Fog->SetFogInscatteringColor(FLinearColor(.047,.093,.175));
    Fog->SetStartDistance(630);
    Fog->SetFogMaxOpacity(.87f);
}

TArray<FVector> ATemple::Piers()
{
    TArray<FVector> Result;
    for(int I=0;I<8;I++){
        Result.Add(FRotator(0,22.5+45*I,0).Vector()*1180.);
        Result.Add(FRotator(0,45*I,0).Vector()*2180.);
    }
    return Result;
}

void ATemple::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);
    if (!GetWorld()->IsGameWorld() && GetComponentsByTag(UInstancedStaticMeshComponent::StaticClass(),"Temple").IsEmpty()) Assemble();
}

void ATemple::PostRegisterAllComponents()
{
    Super::PostRegisterAllComponents();
#if WITH_EDITOR
    if(GetWorld() && GetWorld()->WorldType==EWorldType::Editor && GetComponentsByTag(UInstancedStaticMeshComponent::StaticClass(),"Temple").IsEmpty()) Assemble();
#endif
}

void ATemple::BeginPlay()
{
    Super::BeginPlay();
    if(GetComponentsByTag(UInstancedStaticMeshComponent::StaticClass(),"Temple").IsEmpty()) Assemble();
}

void ATemple::Assemble()
{
    // One instance batch per surface and shape. Only the floor, walls and piers block movement.
    auto Attach=[this](USceneComponent* C){
        C->CreationMethod=EComponentCreationMethod::UserConstructionScript;
        C->ComponentTags.Add(TEXT("Temple"));
        C->SetupAttachment(RootComponent);
        C->RegisterComponent();
    };
    auto Batch=[&](FString Shape,FLinearColor Color,bool Lit=true,bool Solid=false){
        auto C=NewObject<UInstancedStaticMeshComponent>(this);
        C->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,*("/Engine/BasicShapes/"+Shape+"."+Shape)));
        C->SetCollisionProfileName(Solid?TEXT("BlockAll"):TEXT("NoCollision"));
        C->SetCanEverAffectNavigation(false);
        C->SetCastShadow(Lit);
        auto Base=LoadObject<UMaterialInterface>(nullptr,Lit?TEXT("/Game/Temple/M_Basalt.M_Basalt"):TEXT("/Game/Temple/M_Rune.M_Rune"));
        auto Mat=UMaterialInstanceDynamic::Create(Base,C);
        Mat->SetVectorParameterValue("Tint",Color);
        C->SetMaterial(0,Mat);
        Attach(C);
        return C;
    };
    auto Add=[](UInstancedStaticMeshComponent* C,FVector At,FVector Size,FRotator Rot=FRotator::ZeroRotator){
        C->AddInstance(FTransform(Rot,At,Size/100.));
    };
    auto Lamp=[&](FVector Point,FLinearColor Color,float Power,float Radius){
        auto L=NewObject<UPointLightComponent>(this);
        L->SetUseInverseSquaredFalloff(false);
        L->SetAttenuationRadius(Radius);
        L->SetCastShadows(false);
        L->SetLightColor(Color);
        L->SetIntensity(Power);
        L->SetRelativeLocation(Point);
        Attach(L);
    };
    auto Wall=Batch("Cube",{.065,.079,.12},true,true);
    auto Rock=Batch("Cube",{.13,.16,.21});
    auto Dark=Batch("Cube",{.04,.055,.092});
    auto Gold=Batch("Cube",{.48,.24,.065});
    auto Body=Batch("Cylinder",{.11,.145,.2},true,true);
    auto Cap=Batch("Cylinder",{.22,.25,.28});
    auto Ember=Batch("Cube",{6,1.3,.24},false);
    auto Ice=Batch("Cube",{.1,2.1,3.8},false);
    auto Inlay=Batch("Cube",{.69,.32,.073},false);
    auto Star=Batch("Sphere",{1.25,1.9,3.2},false);
    auto Sky=Batch("Sphere",{.013,.022,.068},false);
    auto Tile=Batch("Cube",{.031,.045,.069});
    auto Slate=Batch("Cube",{.027,.039,.061});
    auto Spire=Batch("Cube",{.036,.051,.081});
    FRandomStream R(78931);
    Add(Wall,{0,0,-53},{6120,6120,100});
    for(int X=-10;X<10;X++) for(int Y=-10;Y<10;Y++)
        Add(R.FRand()<.58?Tile:Slate,{300.*X+150,300.*Y+150,-6},{298,298,12});
    auto Ring=[&](FVector P,double Rad,int Count,double Width,UInstancedStaticMeshComponent* C, bool Vertical=false){
        for(int I=0;I<Count;I++){
            FRotator Rot(Vertical?I*360./Count:0,Vertical?90:I*360./Count,0);
            Add(C,P+Rot.Vector()*Rad,Vertical?FVector(Width,Width,6.12*Rad/Count):FVector(Width,6.12*Rad/Count,1.6),Rot);
        }
    };
    for(int I=0;I<4;I++){
        FRotator Rot(0,90*I,0);
        auto Place=[&](double X,double Y,double Z){return Rot.RotateVector({X,Y,Z});};
        Add(Wall,Place(3100,0,124),{200,6300,260},Rot);
        Add(Rock,Place(3090,0,260),{226,6220,28},Rot);
        for(int J=-5;J<=5;J++){
            double H=R.FRandRange(450,950);
            Add(Rock,Place(3120,J*550,H/2),{215,168,H},Rot);
            Add(Dark,Place(3120,J*550,H),{250,210,65},Rot);
            Add(Gold,Place(3120,J*550,H-48),{220,184,15},Rot);
            if(J%2==0){
                Add(Ember,Place(3008,J*550,335),{12,14,205},Rot);
                Lamp(Place(2870,J*550,350),{1,.27,.09},13,800);
            }
            if(J<5){
                Add(Rock,Place(3130,550*J+275,715),{175,422,100},Rot);
                for(double Side:{-1.,1.})
                    Add(Dark,Place(3130,550*J+275+Side*118,585),{140,341,78},FRotator(0,90*I,Side*38));
            }
        }
        for(int J=0;J<40;J++){
            double H=R.FRandRange(380,2100);
            double Offset=R.FRandRange(-7000,7000);
            if(I==0 && FMath::Abs(Offset)<1900)continue;
            double Distance=R.FRandRange(4000,8000);
            FRotator Tilt(R.FRandRange(-14,14),R.FRandRange(0,90),R.FRandRange(-8,8));
            Add(Spire,Place(Distance,Offset,H/2-200),
                {R.FRandRange(185,710),R.FRandRange(210,730),H},Tilt);
            if(J%4==0) Add(Rock,Place(Distance,Offset,H*.55-160),{112,112,H*1.1},Tilt);
        }
    }
    int N=0;
    for(FVector P:Piers()){
        bool Warm=N%2==0;
        auto Glyph=Warm?Ember:Ice;
        double H=Warm?480:655;
        Add(Body,P+FVector(0,0,H/2),{234,234,H});
        for(double Z:{24.,H-30}) Add(Cap,P+FVector(0,0,Z),{268,268,55});
        for(double Z:{63.,H-70}) Ring(P+FVector(0,0,Z),120,24,7,Glyph);
        for(int K=0;K<8;K++){
            FRotator Rot(0,K*45,0);
            Add(Dark,P+Rot.Vector()*113+FVector(0,0,H/2),{24,41,H-145},Rot);
            Add(Glyph,P+Rot.Vector()*126+FVector(0,0,H*.57),{3,5,111},Rot);
            Add(Gold,P+Rot.Vector()*127+FVector(0,0,H*.57-79),{5,29,29},FRotator(0,K*45,45));
        }
        Ring(P+FVector(0,0,1.2),164,36,3,Inlay);
        Add(Glyph,P+FVector(0,0,H+89),{56,56,56},FRotator(35.26,0,45));
        for(int I=0;I<4;I++){
            FRotator Rot(0,90*I+45,0);
            Add(Gold,P+Rot.Vector()*81+FVector(0,0,H+29),{15,15,104},FRotator(19,90*I+45,0));
        }
        Lamp(P-P.GetSafeNormal()*225+FVector(0,0,280),Warm?FLinearColor(1,.24,.055):FLinearColor(.08,.58,1),13,830);
        N++;
    }
    for(double Radius:{300.,319.,870.,900.,1620.,2590.})Ring({0,0,1.3},Radius,96,3,Inlay);
    for(int I=0;I<24;I++){
        FRotator Rot(0,15*I,0);
        Add(Inlay,Rot.Vector()*840+FVector(0,0,1.1),{(I%3==0)?110.:35.,5,2},Rot);
        if(I%3==0){
            Add(Inlay,Rot.Vector()*229+FVector(0,0,1.1),{37,37,2},FRotator(0,15*I+45,0));
            Add(Inlay,Rot.Vector()*102+FVector(0,0,1.1),{176,4,2},Rot);
        }
    }
    // A fractured luminous eclipse, beyond the eastern arcade.
    FVector Eclipse(7350,0,2100);
    Add(Sky,Eclipse,{1410,1410,1410});
    Ring(Eclipse,735,112,38,Ember,true);
    Ring(Eclipse,827,88,9,Inlay,true);
    for(int I=0;I<24;I++){
        FRotator Rot(I*15,90,0);
        Add(Ember,Eclipse+Rot.Vector()*882,{I%3==0?133.:51.,13,12},Rot);
    }
    for(int I=0;I<850;I++){
        FVector A=R.VRand(); A.Z=FMath::Abs(A.Z);
        Add(Star,A*11500.,FVector(R.FRandRange(3,19)));
    }
}
