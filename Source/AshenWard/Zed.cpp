#include "WardGame.h"
#include "WardAnim.h"
#include "Temple.h"
#include "Components/CapsuleComponent.h"
#include "Components/SphereComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "UObject/ConstructorHelpers.h"

AZed::AZed()
{
    PrimaryActorTick.bCanEverTick=true;
    AutoPossessAI=EAutoPossessAI::Disabled;
    GetCharacterMovement()->bRunPhysicsWithNoController=true;
    GetCharacterMovement()->MaxAcceleration=2400;
    GetCapsuleComponent()->InitCapsuleSize(37,94);
    GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
    GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Camera,ECR_Ignore);
    static ConstructorHelpers::FObjectFinder<USkeletalMesh> Body(TEXT("/Game/Actors/Zombie/Zombie.Zombie"));
    static ConstructorHelpers::FClassFinder<UAnimInstance> Anim(TEXT("/Game/Actors/ABP_Zombie"));
    GetMesh()->SetSkeletalMesh(Body.Object);
    GetMesh()->SetAnimInstanceClass(Anim.Class);
    GetMesh()->SetRelativeTransform(FTransform(FRotator(0,-90,0),{0,0,-94},FVector(.98)));
    GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    GetMesh()->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
    Claw=CreateDefaultSubobject<USphereComponent>("Claw");
    Claw->SetupAttachment(GetMesh(),"RightHand");
    Claw->InitSphereRadius(32);
    Claw->SetAbsolute(false,false,true);
    Claw->SetCollisionObjectType(ECC_WorldDynamic);
    Claw->SetCollisionResponseToAllChannels(ECR_Ignore);
    Claw->SetCollisionResponseToChannel(ECC_Pawn,ECR_Overlap);
    Claw->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void AZed::Change(EZedState NewState)
{
    State=NewState;
    Age=0;
    bHit=false;
    Claw->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    int Pose=0;
    switch(State){
        case EZedState::Walk: case EZedState::Slow: Pose=1;break;
        case EZedState::Rush: Pose=2;break;
        case EZedState::Roar: Pose=3;break;
        case EZedState::Strike: Pose=4;LastHand=Claw->GetComponentLocation();break;
        case EZedState::Dead: Pose=FMath::RandRange(5,6);break;
        default: break;
    }
    if(Pose!=1&&Pose!=2){
        GetCharacterMovement()->StopMovementImmediately();
        ConsumeMovementInputVector();
    }
    if(auto A=Cast<UWardAnim>(GetMesh()->GetAnimInstance()))A->PoseIndex=Pose;
}

void AZed::Impact(bool bDirect,bool bFrost,float Amount)
{
    if(HP<=0)return;
    bAlert=true;
    if(bDirect){
        const bool bCold=State==EZedState::Frozen||State==EZedState::Slow;
        HP=0;
        Change(EZedState::Dead);
        GetCharacterMovement()->DisableMovement();
        SetActorEnableCollision(false);
        SetLifeSpan(4.5f);
        auto G=GetWorld()->GetAuthGameMode<AWardMode>();
        G->Reward(GetActorLocation(),bCold);
    }else if(bFrost){
        bEnraged=false;
        SlowLeft=5.6f;
        Change(EZedState::Frozen);
    }else{
        HP=FMath::Max(1.f,HP-Amount);
        SlowLeft=0;
        bEnraged=true;
        Change(EZedState::Stagger);
    }
}

void AZed::Strike(AWardMode* G)
{
    // Sweep the hand between frames, including a frame which crossed the whole contact window.
    FVector Now=Claw->GetComponentLocation();
    if(Age>=.442f && Age-GetWorld()->GetDeltaSeconds()<=.59f && !bHit){
        Claw->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        TArray<FHitResult> Hits;
        GetWorld()->SweepMultiByObjectType(Hits,LastHand,Now,FQuat::Identity,FCollisionObjectQueryParams(ECC_Pawn),
            FCollisionShape::MakeSphere(Claw->GetScaledSphereRadius()),FCollisionQueryParams(SCENE_QUERY_STAT(Claw),false,this));
        for(auto& Hit:Hits){
            if(Hit.GetActor()==G->Hero && G->Clear(GetActorLocation(),G->Hero->GetActorLocation())){
                G->Hero->WoundPlayer();
                bHit=true;
                break;
            }
        }
    }
    LastHand=Now;
    if(bHit||Age>.59f)Claw->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    if(Age>=1.15f){Recovery=.30f;Change(EZedState::Idle);}
}

void AZed::Pursue(AWardMode* G,FVector Target)
{
    const FVector Here=GetActorLocation();
    FVector Dir=(Target-Here).GetSafeNormal2D();
    // In the plane each pier is a disc. Keep the chosen side until a clear route opens.
    static const TArray<FVector> Piers=ATemple::Piers();
    double Nearest=FVector::Dist2D(Target,Here);
    int32 Block=-1;
    for(int32 I=0;I<Piers.Num();I++){
        FVector Offset=Piers[I]-Here;
        double Along=Offset|Dir;
        if(Along>0 && Along<Nearest && Offset.SizeSquared2D()-Along*Along<163*163){
            Block=I;Nearest=Along;
        }
    }
    if(Block>=0){
        FVector Away=(Here-Piers[Block]).GetSafeNormal2D();
        FVector Tangent(-Away.Y,Away.X,0);
        if(Pier!=Block)Side=(Tangent|Dir)>0?1:-1;
        double D=FVector::Dist2D(Here,Piers[Block]);
        double Approach=FMath::Clamp((D-189)/FMath::Max(115.,D*.45),-.38,3.);
        Dir=(Side*Tangent-Approach*Away).GetSafeNormal2D();
    }
    Pier=Block;
    FVector Repulsion=FVector::ZeroVector;
    for(auto Z:G->Horde){
        if(Z==this||!IsValid(Z)||Z->HP<=0)continue;
        FVector Delta=Here-Z->GetActorLocation();
        if(Delta.Size2D()<140)Repulsion+=Delta.GetSafeNormal2D()*(1.-Delta.Size2D()/140.);
    }
    Dir=(Dir+Repulsion*1.52).GetSafeNormal2D();
    SetActorRotation(FMath::RInterpTo(GetActorRotation(),Dir.Rotation(),GetWorld()->GetDeltaSeconds(),10));
    GetCharacterMovement()->MaxWalkSpeed=State==EZedState::Rush?G->SprintSpeed:(State==EZedState::Slow?74.f:G->WalkSpeed);
    AddMovementInput(Dir,1,true);
}

void AZed::Tick(float Dt)
{
    Super::Tick(Dt);
    if(State==EZedState::Dead)return;
    auto G=GetWorld()->GetAuthGameMode<AWardMode>();
    if(!G||!G->Hero||!G->bStarted||!G->Hero->Health){
        if(State!=EZedState::Idle)Change(EZedState::Idle);
        return;
    }
    Age+=Dt; Recovery-=Dt; SlowLeft-=Dt;
    FVector Target=G->Hero->GetActorLocation();
    float D=FVector::Dist2D(Target,GetActorLocation());
    if(State==EZedState::Strike){Strike(G);return;}
    if(State==EZedState::Frozen && Age<1.6f)return;
    if(State==EZedState::Stagger && Age<.62f)return;
    if(State==EZedState::Roar){
        if(Age<1.05f)return;
        bEnraged=true;
    }
    if(!bAlert && D>G->WakeRadius)return;
    bAlert=true;
    if(D<119 && G->Clear(GetActorLocation(),Target)){
        SetActorRotation((Target-GetActorLocation()).GetSafeNormal2D().Rotation());
        if(Recovery<=0)Change(EZedState::Strike);
        else if(State!=EZedState::Idle)Change(EZedState::Idle);
        return;
    }
    if(!bEnraged && SlowLeft<=0 && D<G->RoarRadius){
        Change(EZedState::Roar);
        G->Play("Roar",GetActorLocation(),.72f);
        return;
    }
    EZedState Next=SlowLeft>0?EZedState::Slow:(bEnraged?EZedState::Rush:EZedState::Walk);
    if(State!=Next)Change(Next);
    Pursue(G,Target);
}
