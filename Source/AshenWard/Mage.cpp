#include "WardGame.h"
#include "WardAnim.h"
#include "Magic.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/InputComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"

AMage::AMage()
{
    PrimaryActorTick.bCanEverTick=true;
    bUseControllerRotationYaw=true;
    GetCapsuleComponent()->InitCapsuleSize(37,89);
    static ConstructorHelpers::FObjectFinder<USkeletalMesh> Body(TEXT("/Game/Actors/Hero/Hero.Hero"));
    static ConstructorHelpers::FClassFinder<UAnimInstance> Anim(TEXT("/Game/Actors/ABP_Hero"));
    GetMesh()->SetSkeletalMesh(Body.Object);
    GetMesh()->SetAnimInstanceClass(Anim.Class);
    GetMesh()->SetRelativeTransform(FTransform(FRotator(0,-90,0),{0,0,-90},FVector(.107)));
    GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    GetMesh()->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
    GetCharacterMovement()->bAlwaysCheckFloor=true;
    GetCharacterMovement()->MaxWalkSpeed=420;
    GetCharacterMovement()->MaxAcceleration=3000;
    GetCharacterMovement()->BrakingDecelerationWalking=2600;
    auto Boom=CreateDefaultSubobject<USpringArmComponent>("Shoulder");
    Boom->SetupAttachment(RootComponent);
    Boom->SetRelativeLocation({0,0,81});
    Boom->TargetArmLength=457;
    Boom->SocketOffset={0,65,6};
    Boom->bUsePawnControlRotation=true;
    auto Camera=CreateDefaultSubobject<UCameraComponent>("Lens");
    Camera->SetupAttachment(Boom,USpringArmComponent::SocketName);
    Camera->SetFieldOfView(85);
    Hand=CreateDefaultSubobject<UPointLightComponent>("Magic");
    Hand->SetupAttachment(GetMesh(),"RightHand");
    Hand->SetCastShadows(false);
    Hand->SetUseInverseSquaredFalloff(false);
    Hand->SetAttenuationRadius(275);
    Hand->SetLightColor(FLinearColor(1,.38,.09));
    Hand->SetIntensity(2);
}

void AMage::BeginPlay()
{
    Super::BeginPlay();
    GetCharacterMovement()->SetMovementMode(MOVE_Walking);
    if(Controller){
        Controller->SetControlRotation(FRotator(-3.3,GetActorRotation().Yaw,0));
#if !UE_BUILD_SHIPPING
        if(FParse::Param(FCommandLine::Get(),TEXT("WardTest")))Controller->SetIgnoreLookInput(true);
#endif
    }
}

void AMage::SetupPlayerInputComponent(UInputComponent* IC)
{
    Super::SetupPlayerInputComponent(IC);
    IC->BindAxis("Forward",this,&AMage::Forward);
    IC->BindAxis("Strafe",this,&AMage::Strafe);
    IC->BindAxis("Yaw",this,&AMage::Turn);
    IC->BindAxis("Pitch",this,&AMage::Look);
    IC->BindKey(EKeys::LeftMouseButton,IE_Pressed,this,&AMage::Fire);
    IC->BindKey(EKeys::RightMouseButton,IE_Pressed,this,&AMage::Ice);
    IC->BindKey(EKeys::R,IE_Pressed,this,&AMage::Restart);
    IC->BindKey(EKeys::H,IE_Pressed,this,&AMage::ToggleRadii);
}
void AMage::Forward(float V){if(Health>0)AddMovementInput(GetActorForwardVector(),V);}
void AMage::Strafe(float V){if(Health>0)AddMovementInput(GetActorRightVector(),V);}
void AMage::Turn(float V){if(Health>0)AddControllerYawInput(V*.84f);}
void AMage::Look(float V){if(Health>0)AddControllerPitchInput(V*.68f);}
void AMage::ToggleRadii(){if(auto* G=GetWorld()->GetAuthGameMode<AWardMode>())G->bRadii=!G->bRadii;}
void AMage::Restart(){if(Health<=0 && GetWorld()->GetAuthGameMode<AWardMode>()->EndAge>2.1f) UGameplayStatics::OpenLevel(this,TEXT("/Game/Temple/Sanctum"));}
void AMage::Fire()
{
    if(Health<=0||bCasting||FireCD>0)return;
    FireCD=.74f; bCasting=true; bIce=false; bReleased=false; CastAge=0;
}
void AMage::Ice()
{
    if(Health<=0||bCasting||FrostCD>0)return;
    FrostCD=6.f; bCasting=true; bIce=true; bReleased=false; CastAge=0;
}

void AMage::Release()
{
    bReleased=true;
    auto* G=GetWorld()->GetAuthGameMode<AWardMode>();
    if(bIce){
        AWardEffect::Create(GetWorld(),GetActorLocation(),true,G->FrostRadius);
        return;
    }
    FVector Eye; FRotator Aim;
    Controller->GetPlayerViewPoint(Eye,Aim);
    FVector End=Eye+Aim.Vector()*10000;
    FCollisionQueryParams Filter(SCENE_QUERY_STAT(Aim),false,this);
    FHitResult Hit;
    if(GetWorld()->LineTraceSingleByChannel(Hit,Eye,End,ECC_Visibility,Filter))End=Hit.ImpactPoint;
    FVector Palm=GetMesh()->GetSocketLocation("RightHand");
    FVector Origin=GetActorLocation()+FVector(0,0,28);
    // Keep the muzzle on the near side of a wall even if the outstretched hand clips it.
    bool bBlocked=GetWorld()->SweepSingleByChannel(Hit,Origin,Palm,FQuat::Identity,ECC_Visibility,FCollisionShape::MakeSphere(16),Filter);
    if(bBlocked)Palm=Hit.Location;
    G->Play("Cast",Palm);
    auto* Orb=AWardEffect::Create(GetWorld(),Palm,false,G->SplashRadius,(End-Palm).GetSafeNormal());
    if(bBlocked)Orb->Detonate(Palm,Hit.GetActor());
}

void AMage::Tick(float Dt)
{
    Super::Tick(Dt);
    Wound=FMath::Max(0.f,Wound-Dt);
    if(Health<=0){
        if(auto Boom=FindComponentByClass<USpringArmComponent>()){
            Boom->TargetArmLength=FMath::FInterpTo(Boom->TargetArmLength,695.f,Dt,2.4f);
            Boom->bUsePawnControlRotation=false;
            Boom->SetRelativeRotation(FMath::RInterpTo(Boom->GetRelativeRotation(),FRotator(-32,0,0),Dt,2.2f));
        }
        return;
    }
    auto PC=Cast<APlayerController>(Controller);
    if(!PC)return;
    bool Walk=PC->IsInputKeyDown(EKeys::LeftShift);
    FireCD=FMath::Max(0.f,FireCD-Dt);
    FrostCD=FMath::Max(0.f,FrostCD-Dt);
    if(PC->IsInputKeyDown(EKeys::LeftMouseButton))Fire();
    GetCharacterMovement()->MaxWalkSpeed=bCasting?168:(Walk?185:420);
    FVector V=GetActorRotation().UnrotateVector(GetVelocity());
    int Pose=0;
    if(bCasting){
        Rest=0;
        CastAge+=Dt;
        Pose=bIce?10:9;
        if(!bReleased && CastAge>=(bIce?.551f:.283f))Release();
        if(CastAge>=(bIce?.95f:.68f))bCasting=false;
    }else if(V.Size2D()>12){
        Rest=0;
        Pose=FMath::Abs(V.X)>=FMath::Abs(V.Y)?(V.X>0?1:2):(V.Y<0?3:4);
        if(Walk)Pose+=4;
    }else{
        Rest+=Dt;
        if(Rest>7)Pose=12;
        if(Rest>12.2f)Rest=0;
    }
    Hand->SetLightColor(bCasting && bIce?FLinearColor(.07,.6,1):FLinearColor(1,.33,.06));
    Hand->SetIntensity(bCasting&&!bReleased?15:2.4);
    if(auto A=Cast<UWardAnim>(GetMesh()->GetAnimInstance()))A->PoseIndex=Pose;
}

void AMage::WoundPlayer()
{
    if(Health<=0||Wound>0)return;
    auto G=GetWorld()->GetAuthGameMode<AWardMode>();
    Wound=.52f;
    Health=FMath::Max(0,Health-20);
    G->Play("Hurt",GetActorLocation());
    if(!Health){
        bCasting=false;
        Hand->SetIntensity(0);
        bUseControllerRotationYaw=false;
        GetCharacterMovement()->StopMovementImmediately();
        GetCharacterMovement()->DisableMovement();
        if(auto A=Cast<UWardAnim>(GetMesh()->GetAnimInstance()))A->PoseIndex=11;
        G->EndRun();
    }
}
