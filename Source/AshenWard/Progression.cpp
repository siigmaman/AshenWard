#include "WardGame.h"
#include "Eclipse.h"
#include "Components/AudioComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/ConfigCacheIni.h"

bool AWardMode::Playing() const
{
    return Hero && Hero->Health>0 && bStarted && !bChoosing && !UGameplayStatics::IsGamePaused(this);
}

void AWardMode::Announce(const FString& Title,float Duration)
{
    Banner=Title;
    BannerTime=Duration;
}

void AWardMode::BeginRound()
{
    if(bStarted||!Hero)return;
    bStarted=true;
    Play("Bell",Hero->GetActorLocation(),.5f);
}

void AWardMode::ToggleMusic()
{
    bMusic=!bMusic;
    if(Music) Music->SetVolumeMultiplier(bMusic?.32f:0.f);
    GConfig->SetBool(TEXT("AshenWard"),TEXT("Music"),bMusic,GGameUserSettingsIni);
    GConfig->Flush(false,GGameUserSettingsIni);
}

void AMage::MenuKey(FKey Key)
{
    auto G=GetWorld()->GetAuthGameMode<AWardMode>();
    if(!G)return;
    if(Key==EKeys::M){G->ToggleMusic();return;}
    if(!G->bStarted){
        if(Key==EKeys::Enter)G->BeginRound();
        return;
    }
    if(!Health)return;
    if(G->bChoosing){
        if(Key==EKeys::One)G->Choose(0);
        if(Key==EKeys::Two)G->Choose(1);
        if(Key==EKeys::Three)G->Choose(2);
        return;
    }
    if(Key==EKeys::P)UGameplayStatics::SetGamePaused(this,!UGameplayStatics::IsGamePaused(this));
}

void AWardMode::Choose(int32 Index)
{
    if(!bChoosing||Index<0||Index>2)return;
    if(Blessings[Index]<3){
        ++Blessings[Index];
        if(Index==1)FrostRadius+=75.f;
    }else{
        Hero->Health=FMath::Min(100,Hero->Health+30);
        Points+=250;
    }
    if(Index==0)Hero->FireCD=0;
    if(Index==1)Hero->FrostCD=0;
    if(Index==2)Hero->BlinkCD=0;
    Hero->Invulnerable=1.f;
    bChoosing=false;
    UGameplayStatics::SetGamePaused(this,false);
    Play("Chime",Hero->GetActorLocation(),.7f);
    Announce(FString::Printf(TEXT("ВОЛНА  %02d"),Wave));
}

void AMage::Blink()
{
    auto G=GetWorld()->GetAuthGameMode<AWardMode>();
    if(!G||!G->Playing()||BlinkCD>0)return;
    FVector Dir=GetLastMovementInputVector().GetSafeNormal2D();
    if(Dir.IsNearlyZero())Dir=GetActorForwardVector();
    FVector From=GetActorLocation();
    FHitResult Hit;
    // Pass through the crowd, but never through a pillar or into an occupied landing spot.
    FCollisionShape Shape=GetCapsuleComponent()->GetCollisionShape();
    FCollisionQueryParams Query(SCENE_QUERY_STAT(Blink),false,this);
    float Travel=435.f;
    if(GetWorld()->SweepSingleByObjectType(Hit,From,From+Dir*Travel,FQuat::Identity,
        FCollisionObjectQueryParams(ECC_WorldStatic),Shape,Query))Travel=Hit.Distance-2;
    while(Travel>=35 && GetWorld()->OverlapBlockingTestByChannel(From+Dir*Travel,FQuat::Identity,ECC_Pawn,Shape,Query)){
        Travel-=15;
    }
    if(Travel<35)return;
    SetActorLocation(From+Dir*Travel,false,nullptr,ETeleportType::TeleportPhysics);
    GetCharacterMovement()->StopMovementImmediately();
    BlinkCD=G->DashDelay();
    Invulnerable=.32f;
    AEclipse::Spawn(GetWorld(),From,ESigil::Slip,GetActorLocation());
    G->Play("Blink",GetActorLocation(),.83f);
}

void AMage::CallStorm()
{
    auto G=GetWorld()->GetAuthGameMode<AWardMode>();
    if(!G||!G->Playing()||G->Charge<3)return;
    if(bCasting){if(!bStorm)Queued=2;return;}
    Queued=0; bStorm=true; bIce=true; bCasting=true; bReleased=false; CastAge=0;
}

void AWardMode::Reward(FVector At,bool Frozen)
{
    ++Kills;
    ++Chain;
    MaxChain=FMath::Max(MaxChain,Chain);
    ChainTime=4.5f;
    const int Gain=100+25*FMath::Min(4,Chain-1)+(Frozen?75:0);
    Points+=Gain;
    Popups.Add({At+FVector(0,0,85),Gain,.95f});
    HitFlash=.2f;
    bool bReady=false;
    if(!bStormKill && Charge<3){
        ++Charge;
        bReady=Charge==3;
    }
    if(bReady){
        Play("Chime",Hero->GetActorLocation(),.68f);
        Announce(TEXT("ГРОМ ГОТОВ     [ Q ]"));
    }else if(Frozen){
        Announce(TEXT("РАСКОЛ     +75"),1.1f);
    }
}

void AWardMode::Storm()
{
    FVector Start=Hero->GetActorLocation();
    TArray<AZed*> InRange;
    for(AZed* Z:Horde){
        if(IsValid(Z)&&Z->HP>0&&FVector::Dist2D(Start,Z->GetActorLocation())<=1600&&Clear(Start,Z->GetActorLocation()))InRange.Add(Z);
    }
    InRange.Sort([Start](const AZed& A,const AZed& B){
        return FVector::DistSquared(A.GetActorLocation(),Start)<FVector::DistSquared(B.GetActorLocation(),Start);
    });
    bool bEye=IsValid(Eye)&&FVector::Dist2D(Start,Eye->GetActorLocation())<=1600&&Clear(Start,Eye->GetActorLocation());
    if(!bEye&&InRange.IsEmpty()){Announce(TEXT("НЕТ ЦЕЛЕЙ В РАДИУСЕ 16 М"),1.4f);return;}
    Charge=0;
    Play("Thunder",Start,.95f);
    TGuardValue<bool> NoRecharge(bStormKill,true);
    if(bEye){
        AEclipse::Spawn(GetWorld(),Eye->GetActorLocation(),ESigil::Bolt);
        Eye->HitEye(2);
    }
    for(int I=0;I<FMath::Min(InRange.Num(),5);++I){
        AZed* Z=InRange[I];
        AEclipse::Spawn(GetWorld(),Z->GetActorLocation(),ESigil::Bolt);
        Z->Impact(true,false,100);
    }
}

void AWardMode::SummonEye()
{
    const FVector Here=Hero->GetActorLocation();
    for(int I=0;I<18;++I){
        FVector P=Here+FRotator(0,Hero->GetActorRotation().Yaw+(I%2?1:-1)*((I+1)/2)*20.,0).Vector()*1360.;
        P.Z=344;
        if(FMath::Max(FMath::Abs(P.X),FMath::Abs(P.Y))>2670)continue;
        if(!Clear(Here,P)||GetWorld()->OverlapAnyTestByObjectType(P,FQuat::Identity,FCollisionObjectQueryParams(ECC_WorldStatic),FCollisionShape::MakeSphere(215)))continue;
        Eye=AEclipse::Spawn(GetWorld(),P,ESigil::Eye);
        Eye->MaxHP=Eye->HP=5+FMath::Min(4,Eyes);
        Play("Crown",Here,.8f);
        Announce(TEXT("ОКО ЗАТМЕНИЯ     /     ЦЕЛЬСЯ В ЯДРО"),2.6f);
        return;
    }
    NextEye=Time+1;
}

void AWardMode::WinEye(FVector At)
{
    ++Eyes;
    Points+=500;
    NextEye=Time+45;
    Hero->Health=FMath::Min(100,Hero->Health+25);
    Hero->FrostCD=Hero->BlinkCD=0;
    Announce(TEXT("ОКО ПОВЕРЖЕНО     +500"),2.6f);
    Play("Crown",Hero->GetActorLocation(),.88f);
    AEclipse::Spawn(GetWorld(),At,ESigil::Collapse);
    Eye=nullptr;
}

#if !UE_BUILD_SHIPPING
#include "UnrealClient.h"
#include "Magic.h"
#include "GameFramework/PlayerController.h"
#include "Containers/Ticker.h"

// Deterministic encounter for visual regression tests. No changes to the saved high score.
void AWardMode::TestEclipse(float Dt)
{
    auto At=[&](float T){return TestClock<T&&TestClock+Dt>=T;};
    bool Shots=FParse::Param(FCommandLine::Get(),TEXT("WardShots"));
    if(Shots&&(At(.84f)||At(3.2f)||At(4.23f)||At(5.41f)||At(6.6f)||At(7.7f)))FScreenshotRequest::RequestScreenshot(false);
    if(At(.9f)){
        UE_LOG(LogTemp,Display,TEXT("PLUS title time=%.1f idle=%d"),Time,Horde[0]->State==EZedState::Idle);
        Hero->MenuKey(EKeys::Enter);
        NextEye=.35f;
        NextSpawn=99;
    }
    if(At(1.05f)){
        Hero->MenuKey(EKeys::P);
        UE_LOG(LogTemp,Display,TEXT("PLUS pause=%d"),UGameplayStatics::IsGamePaused(this));
        Hero->MenuKey(EKeys::P);
    }
    if(At(1.6f)){
        for(int I=0;I<3;I++){
            auto Z=Horde[I];
            Z->Impact(false,true,0);
            Z->Impact(true,false,100);
        }
        for(int I=-1;I<=1;++I)SpawnZed({180.,I*215.,96});
        UE_LOG(LogTemp,Display,TEXT("PLUS chain=%d charge=%d points=%d"),Chain,Charge,Points);
    }
    if(At(4.39f)){
        FVector Before=Hero->GetActorLocation();
        Hero->Blink();
        Hero->Blink();
        UE_LOG(LogTemp,Display,TEXT("PLUS blink=%.1f warning=%.2f"),FVector::Dist2D(Before,Hero->GetActorLocation()),Eye?Eye->Warning:-1.f);
    }
    if(At(4.69f)) Hero->CallStorm();
    if(At(5.65f)){
        UE_LOG(LogTemp,Display,TEXT("PLUS after storm hp=%d boss=%d charge=%d kills=%d"),Hero->Health,Eye?Eye->HP:-1,Charge,Kills);
    }
    if(At(5.8f)||At(6.65f)||At(7.5f)){
        if(IsValid(Eye)){
            FVector P=Hero->GetActorLocation()+FVector(0,0,45);
            AWardEffect::Create(GetWorld(),P,false,SplashRadius,(Eye->GetActorLocation()-P).GetSafeNormal());
        }
    }
    if(At(8.4f)){
        UE_LOG(LogTemp,Display,TEXT("PLUS defeated=%d points=%d"),Eyes,Points);
        Time=29.999f;
        FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateWeakLambda(this,[this,Shots](float){
            UE_LOG(LogTemp,Display,TEXT("PLUS choosing=%d wave=%d"),bChoosing,Wave);
            if(Shots)FScreenshotRequest::RequestScreenshot(false);
            FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateWeakLambda(this,[this](float){
                Hero->MenuKey(EKeys::Two);
                UE_LOG(LogTemp,Display,TEXT("PLUS resumed=%d frost=%.2f radius=%.1f"),Playing(),FrostDelay(),FrostRadius);
                return false;
            }),.4f);
            return false;
        }),.25f);
    }
    if(At(8.7f)){
        const FVector Before=FVector(2810,100,88.15);
        Hero->SetActorLocation(Before);
        Hero->BlinkCD=0;
        Hero->Blink();
        UE_LOG(LogTemp,Display,TEXT("PLUS wall stop=%.1f"),Hero->GetActorLocation().X);
    }
    if(At(9.3f)){
        UE_LOG(LogTemp,Display,TEXT("PLUS FINISH eyes=%d perk=%d"),Eyes,Blessings[1]);
        FPlatformMisc::RequestExit(false);
    }
    TestClock+=Dt;
}
#endif
