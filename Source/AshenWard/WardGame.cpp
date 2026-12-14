#include "WardGame.h"
#include "Magic.h"
#include "Eclipse.h"
#include "Temple.h"
#include "Engine/World.h"
#include "Engine/OverlapResult.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "Components/CapsuleComponent.h"
#include "Components/AudioComponent.h"
#include "Misc/ConfigCacheIni.h"
#include "UnrealClient.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "WardAnim.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/SkeletalMeshComponent.h"

AWardMode::AWardMode()
{
    DefaultPawnClass=AMage::StaticClass();
    HUDClass=AWardHUD::StaticClass();
    PrimaryActorTick.bCanEverTick=true;
    PrimaryActorTick.bStartWithTickEnabled=true;
}

void AWardMode::BeginPlay()
{
    Super::BeginPlay();
    Hero=Cast<AMage>(UGameplayStatics::GetPlayerPawn(this,0));
    if(!Hero) return;
    if(!TActorIterator<ATemple>(GetWorld())) GetWorld()->SpawnActor<ATemple>();
    Hero->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
    GConfig->GetInt(TEXT("AshenWard"),TEXT("Score"),Record,GGameUserSettingsIni);
    GConfig->GetFloat(TEXT("AshenWard"),TEXT("BestTime"),BestTime,GGameUserSettingsIni);
    for(const FString Name: TArray<FString>{"Roar","Cast","Burst","Ice","Hurt","Night","Bell","Veil","Blink","Thunder","Omen","Chime","Crown"}){
        auto Sound=LoadObject<USoundBase>(nullptr,*("/Game/Audio/"+Name+"."+Name));
        if(Sound) Audio.Add(FName(*Name),Sound);
    }
    UGameplayStatics::SpawnSound2D(this,Audio.FindRef("Night"),.31f);
    Music=UGameplayStatics::SpawnSound2D(this,Audio.FindRef("Veil"),.32f);
    AEclipse::Spawn(GetWorld(),FVector::ZeroVector,ESigil::Cinders);
    GConfig->GetBool(TEXT("AshenWard"),TEXT("Music"),bMusic,GGameUserSettingsIni);
    if(Music) Music->SetVolumeMultiplier(bMusic?.32f:0.f);
#if !UE_BUILD_SHIPPING
    bExtraTest=FParse::Param(FCommandLine::Get(),TEXT("WardPlus"));
    if(FParse::Param(FCommandLine::Get(),TEXT("WardTest"))&&!bExtraTest)BeginRound();
#endif
    if(UGameplayStatics::HasOption(OptionsString,TEXT("Retry")))BeginRound();
    for(const FVector At:TArray<FVector>{{610,65,96},{825,-177,96},{940,295,96},{-370,-1430,96},
        {-630,1660,96},{1630,-1030,96},{-2520,445,96},{1890,1850,96},{-1980,-1750,96}}) SpawnZed(At);
    UE_LOG(LogTemp,Display,TEXT("Sanctum ready. Mage %s, zombies %d, sounds %d"),*Hero->GetActorLocation().ToString(),Horde.Num(),Audio.Num());
}

void AWardMode::Play(FName Name,FVector Point,float Volume)
{
    if(!Hero) return;
    float D=FVector::Dist2D(Hero->GetActorLocation(),Point);
    UGameplayStatics::PlaySoundAtLocation(this,Audio.FindRef(Name),Point,Volume*FMath::Clamp(1.2f-D/2400,.16f,1.f),FMath::FRandRange(.91f,1.08f));
}

AZed* AWardMode::SpawnZed(FVector At)
{
    FActorSpawnParameters Params;
    Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::DontSpawnIfColliding;
    FRotator Facing=(Hero->GetActorLocation()-At).GetSafeNormal2D().Rotation();
    auto* Z=GetWorld()->SpawnActor<AZed>(AZed::StaticClass(),At,Facing,Params);
    if(Z) Horde.Add(Z);
    return Z;
}

void AWardMode::Reinforce()
{
    for(int I=0;I<32;I++){
        FVector At=Hero->GetActorLocation()+FRotator(0,FMath::FRandRange(-180.f,180.f),0).Vector()*FMath::FRandRange(1230.f,1750.f);
        At.Z=96;
        if(FMath::Max(FMath::Abs(At.X),FMath::Abs(At.Y))>2860) continue;
        if(ATemple::Piers().ContainsByPredicate([&](FVector P){return FVector::Dist2D(P,At)<218;})) continue;
        if(SpawnZed(At))break;
    }
}

void AWardMode::Tick(float Dt)
{
    Super::Tick(Dt);
    if(!IsValid(Hero)) return;
    Horde.RemoveAll([](AZed* Z){return !IsValid(Z)||Z->HP<=0;});
#if !UE_BUILD_SHIPPING
    if(bExtraTest) TestEclipse(Dt);
    else if(FParse::Param(FCommandLine::Get(),TEXT("WardTest")))CheckRun(Dt);
#endif
    if(Hero->Health<=0){EndAge+=Dt;return;}
    if(!bStarted||bChoosing)return;
    Time+=Dt;
    BannerTime=FMath::Max(0.f,BannerTime-Dt);
    for(auto& Popup:Popups)Popup.Life-=Dt;
    Popups.RemoveAll([](const FScorePopup& P){return P.Life<=0;});
    if((ChainTime-=Dt)<=0)Chain=0;
    if(Time>=NextEye&&!IsValid(Eye))SummonEye();
    HitFlash=FMath::Max(0.f,HitFlash-Dt);
    int32 Current=1+int32(Time/30);
    if(Current!=Wave){
        Wave=Current;
        Play("Bell",Hero->GetActorLocation());
        Hero->Health=FMath::Min(100,Hero->Health+15);
        bChoosing=UGameplayStatics::SetGamePaused(this,true);
        if(bChoosing)return;
    }
    if(Time>=NextSpawn){
        NextSpawn=Time+FMath::Max(1.25f,4.7f-.44f*Wave);
        for(int I=0;I<FMath::Min(3,1+Wave/3)&&Horde.Num()<MaxLiving;++I) Reinforce();
    }
}

bool AWardMode::Clear(FVector From,FVector To) const
{
    return !GetWorld()->LineTraceTestByObjectType(From,To,FCollisionObjectQueryParams(ECC_WorldStatic));
}

void AWardMode::Area(FVector Point,bool bFrost)
{
    float Radius=bFrost?FrostRadius:SplashRadius;
    TArray<FOverlapResult> Hits;
    GetWorld()->OverlapMultiByObjectType(Hits,Point,FQuat::Identity,FCollisionObjectQueryParams(ECC_Pawn),FCollisionShape::MakeSphere(Radius));
    TSet<AZed*> Seen;
    for(auto& Hit:Hits){
        auto* Z=Cast<AZed>(Hit.GetActor());
        if(!Z||Z->HP<=0||Seen.Contains(Z))continue;
        Seen.Add(Z);
        float Distance=FVector::Dist(Point,Z->GetActorLocation());
        if(Distance>Radius||!Clear(Point,Z->GetActorLocation())) continue;
        Z->Impact(false,bFrost,80.f*(1.f-Distance/Radius));
        if(!bFrost){Points+=10; HitFlash=.12f;}
    }
    Play(bFrost?"Ice":"Burst",Point);
}

void AWardMode::EndRun()
{
    Record=FMath::Max(Record,Points);
    BestTime=FMath::Max(BestTime,Time);
    if(IsValid(Eye))Eye->Destroy();
    for(TActorIterator<AWardEffect> It(GetWorld());It;++It) It->Destroy();
    Play("Bell",Hero->GetActorLocation(),.75);
#if !UE_BUILD_SHIPPING
    if(bExtraTest||FParse::Param(FCommandLine::Get(),TEXT("WardTest")))return;
#endif
    GConfig->SetInt(TEXT("AshenWard"),TEXT("Score"),Record,GGameUserSettingsIni);
    GConfig->SetFloat(TEXT("AshenWard"),TEXT("BestTime"),BestTime,GGameUserSettingsIni);
    GConfig->Flush(false,GGameUserSettingsIni);
}

#if !UE_BUILD_SHIPPING
void AWardMode::CheckRun(float Dt)
{
    auto Crossed=[&](float At){return TestClock<At && TestClock+Dt>=At;};
    if(FParse::Param(FCommandLine::Get(),TEXT("WardMove"))){
        const FKey Keys[]={EKeys::W,EKeys::D,EKeys::S,EKeys::A};
        auto PC=GetWorld()->GetFirstPlayerController();
        auto Send=[PC](FKey Key,EInputEvent Action){
            PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),Key,Action,FPlatformTime::Cycles64()));
        };
        for(int I=0;I<4;I++){
            float Start=.3f+I*.84f;
            if(Crossed(Start))Send(Keys[I],IE_Pressed);
            if(Crossed(Start+.45f)){
                auto Anim=Cast<UWardAnim>(Hero->GetMesh()->GetAnimInstance());
                UE_LOG(LogTemp,Display,TEXT("MOVEMENT %s %s pose=%d mode=%s velocity=%s down=%d input=%s"),*Keys[I].ToString(),*Hero->GetActorLocation().ToString(),Anim?Anim->PoseIndex:-1,*Hero->GetCharacterMovement()->GetMovementName(),*Hero->GetVelocity().ToString(),PC->IsInputKeyDown(Keys[I]),*Hero->GetLastMovementInputVector().ToString());
            }
            if(Crossed(Start+.58f))Send(Keys[I],IE_Released);
        }
        TestClock+=Dt;
        if(TestClock>4.f)FPlatformMisc::RequestExit(false);
        return;
    }
    if(Crossed(.85f))Hero->Fire();
    if(Crossed(.5f)||Crossed(1.165f)||Crossed(4.99f)||Crossed(Time+2.35f)){
        const FVector Palm=Hero->GetMesh()->GetSocketLocation("RightHand");
        if(auto Anim=Cast<UWardAnim>(Hero->GetMesh()->GetAnimInstance())){
            UE_LOG(LogTemp,Display,TEXT("WARD ANIM %d hand %s"),Anim->PoseIndex,*(Palm-Hero->GetActorLocation()).ToString());
        }
    }
    if(Crossed(2.4f))bRadii=true;
    if(Crossed(3.2f))bRadii=false;
    if(Crossed(4.4f))Hero->Ice();
    if(int(TestClock*4)!=int((TestClock+Dt)*4)){
        FString States;
        for(auto Z:Horde){
            States+=FString::Printf(TEXT(" [%d %.0f %.0f]"),int(Z->State),FVector::Dist2D(Hero->GetActorLocation(),Z->GetActorLocation()),Z->HP);
        }
        UE_LOG(LogTemp,Display,TEXT("WARD %.2f HP=%d Z=%.0f K=%d S=%d %s"),TestClock,Hero->Health,Hero->GetActorLocation().Z,Kills,Points,*States);
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("WardShots")) && (Crossed(.73f)||Crossed(1.34f)||Crossed(2.8f)||Crossed(4.15f)||Crossed(5.25f)||Crossed(EndAge>2.2f?Time+2.6f:100.f))){
        FScreenshotRequest::RequestScreenshot(false);
    }
    TestClock+=Dt;
    if(EndAge>3.f||TestClock>25.f){
        UE_LOG(LogTemp,Display,TEXT("WARD FINISH kills=%d points=%d hp=%d"),Kills,Points,Hero->Health);
        FPlatformMisc::RequestExit(false);
    }
}
#endif
