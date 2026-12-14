#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "WardGame.generated.h"

class USphereComponent;
class UPointLightComponent;
class AZed;
class AMage;

UCLASS(Config=Game)
class ASHENWARD_API AWardMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    AWardMode();
    virtual void BeginPlay() override;
    virtual void Tick(float Dt) override;
    UPROPERTY(Config, EditDefaultsOnly, Category="Enemies")
    float WakeRadius = 1800;
    UPROPERTY(Config, EditDefaultsOnly, Category="Enemies")
    float RoarRadius = 720;
    UPROPERTY(Config, EditDefaultsOnly, Category="Enemies")
    float WalkSpeed = 138;
    UPROPERTY(Config, EditDefaultsOnly, Category="Enemies")
    float SprintSpeed = 405;
    UPROPERTY(Config, EditDefaultsOnly, Category="Spells")
    float FrostRadius = 650;
    UPROPERTY(Config, EditDefaultsOnly, Category="Spells")
    float SplashRadius = 440;
    UPROPERTY(Config, EditDefaultsOnly, Category="Enemies")
    int32 MaxLiving = 24;
    UPROPERTY()
    TObjectPtr<AMage> Hero;
    UPROPERTY()
    TArray<TObjectPtr<AZed>> Horde;
    UPROPERTY()
    TMap<FName,TObjectPtr<class USoundBase>> Audio;
    float Time=0, NextSpawn=6, HitFlash=0, EndAge=0, BestTime=0;
    int32 Points=0,Kills=0,Wave=1,Record=0;
    bool bRadii=false;
    void Play(FName Sound,FVector Point,float Volume=1);
    void Area(FVector Point,bool bFrost);
    bool Clear(FVector From,FVector To) const;
    void EndRun();
    AZed* SpawnZed(FVector At);
private:
    void Reinforce();
#if !UE_BUILD_SHIPPING
    void CheckRun(float Dt);
    float TestClock=0;
#endif
};

UCLASS()
class ASHENWARD_API AMage : public ACharacter
{
    GENERATED_BODY()
public:
    AMage();
    virtual void SetupPlayerInputComponent(UInputComponent* IC) override;
    virtual void BeginPlay() override;
    virtual void Tick(float Dt) override;
    int32 Health=100;
    float FireCD=0,FrostCD=0,Wound=0;
    bool bCasting=false,bIce=false;
    void WoundPlayer();
    void Fire();
    void Ice();
    void Restart();
    void ToggleRadii();
private:
    void Forward(float V);
    void Strafe(float V);
    void Look(float V);
    void Turn(float V);
    void Release();
    float CastAge=0,Rest=0;
    bool bReleased=false;
    UPROPERTY()
    TObjectPtr<UPointLightComponent> Hand;
};

enum class EZedState : uint8 { Idle, Walk, Roar, Rush, Strike, Stagger, Frozen, Slow, Dead };

UCLASS()
class ASHENWARD_API AZed : public ACharacter
{
    GENERATED_BODY()
public:
    AZed();
    virtual void Tick(float Dt) override;
    void Impact(bool bDirect,bool bFrost,float Amount);
    EZedState State=EZedState::Idle;
    float HP=100,Age=0;
    UPROPERTY()
    TObjectPtr<USphereComponent> Claw;
private:
    void Change(EZedState NewState);
    void Pursue(AWardMode* G,FVector Target);
    void Strike(AWardMode* G);
    float SlowLeft=0,Recovery=0;
    bool bAlert=false,bHit=false,bEnraged=false;
    FVector LastHand=FVector::ZeroVector;
    int32 Pier=-1,Side=1;
};

UCLASS()
class ASHENWARD_API AWardHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
};
