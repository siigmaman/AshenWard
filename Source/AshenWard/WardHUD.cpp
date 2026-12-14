#include "WardGame.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "GameFramework/PlayerController.h"

namespace
{
FString Elapsed(float Seconds)
{
    return FString::Printf(TEXT("%02d:%02d"),int(Seconds)/60,int(Seconds)%60);
}
}

void AWardHUD::DrawHUD()
{
    Super::DrawHUD();
    auto G=GetWorld()->GetAuthGameMode<AWardMode>();
    if(!Canvas||!G||!G->Hero)return;
    auto* Hero=G->Hero.Get();
    const float S=FMath::Min(Canvas->SizeX/1280.f,Canvas->SizeY/720.f);
    if(S<=0)return;
    float W=Canvas->SizeX/S,H=Canvas->SizeY/S,X=W*.5f,Y=H*.5f;
    FLinearColor Ink(.006,.011,.029,.87),White(.98,.94,.83),Gold(1,.70,.32),Ice(.21,.82,1),Fire(1,.31,.08),Muted(.56,.68,.77);
    auto Box=[&](float A,float B,float L,float D,FLinearColor C){DrawRect(C,A*S,B*S,L*S,D*S);};
    auto Line=[&](float A,float B,float C,float D,FLinearColor Col,float Width=2){DrawLine(A*S,B*S,C*S,D*S,Col,Width*S);};
    auto Text=[&](FString Label,float A,float B,float Height,FLinearColor C,float Align=0){
        auto Font=GEngine->GetLargeFont();
        float TW,TH;
        GetTextSize(Label,TW,TH,Font,1);
        float Scale=Height*S/FMath::Max(TH,1.f);
        DrawText(Label,Ink,A*S-TW*Scale*Align+S,(B+1.6f)*S,Font,Scale);
        DrawText(Label,C,A*S-TW*Scale*Align,B*S,Font,Scale);
    };
    auto Diamond=[&](float A,float B,float R,FLinearColor Color){
        Line(A-R,B,A,B-R,Color);Line(A,B-R,A+R,B,Color);
        Line(A+R,B,A,B+R,Color);Line(A,B+R,A-R,B,Color);
    };
    if(Hero->Wound>0)Box(0,0,W,H,{.8,.01,.015,Hero->Wound*.32f});
    if(!Hero->Health && G->EndAge>2.1f){
        Box(0,0,W,H,{.002,.004,.014,.67});
        Diamond(X,Y-139,17,Gold);
        Diamond(X,Y-139,8,Fire);
        Text(TEXT("СВЯТИЛИЩЕ ПАЛО"),X,Y-101,46,White,.5);
        Text(FString::Printf(TEXT("Волна %d     /     %s     /     Убито %d"),G->Wave,*Elapsed(G->Time),G->Kills),X,Y-36,24,Muted,.5);
        Text(FString::Printf(TEXT("%d очков"),G->Points),X,Y+7,35,Gold,.5);
        Text(FString::Printf(TEXT("Рекорды     %d очков     /     %s"),G->Record,*Elapsed(G->BestTime)),X,Y+60,19,White,.5);
        Text(TEXT("[ R ]     ИГРАТЬ СНОВА"),X,Y+129,23,Ice,.5);
        return;
    }
    Box(30,26,250,59,Ink);
    Text(TEXT("ЗДОРОВЬЕ"),46,35,17,White);
    Text(FString::FromInt(Hero->Health),264,33,20,White,1);
    for(int I=0;I<5;I++){
        Box(46+44*I,62,41,8,{.15,.095,.13});
        Box(46+44*I,62,41*FMath::Clamp((Hero->Health-20*I)/20.f,0.f,1.f),8,{.9,.13,.115});
    }
    Box(W-244,26,214,59,Ink);
    Text(TEXT("ОЧКИ"),W-227,36,15,Muted);
    Text(FString::FromInt(G->Points),W-227,50,24,Gold);
    Text(TEXT("УБИТО"),W-48,36,15,Muted,1);
    Text(FString::FromInt(G->Kills),W-48,50,24,White,1);
    Text(Elapsed(G->Time),X,25,30,White,.5);
    Text(FString::Printf(TEXT("ВОЛНА  %02d"),G->Wave),X,56,16,Gold,.5);
    if(!Hero->Health)return;
    FLinearColor Sight=G->HitFlash>0?Fire:White;
    Diamond(X,Y,G->HitFlash>0?12:7,Sight);
    Box(X-1.5,Y-1.5,3,3,Sight);
    auto Spell=[&](float A,bool Cold,float CD,float Max){
        FLinearColor C=Cold?Ice:Fire;
        Box(A,H-89,215,58,Ink);
        Box(A,H-33,215*(1-CD/Max),3,C);
        Diamond(A+28,H-60,15,C);
        if(Cold){
            Line(A+28,H-68,A+28,H-52,C);
            Line(A+20,H-60,A+36,H-60,C);
        }else Diamond(A+28,H-60,6,C);
        Text(Cold?TEXT("ПКМ"):TEXT("ЛКМ"),A+54,H-82,15,C);
        Text(Cold?TEXT("Ледяная волна"):TEXT("Огненный шар"),A+54,H-65,17,White);
        if(CD>0)Text(FString::Printf(TEXT("%.1f"),CD),A+202,H-75,19,Muted,1);
    };
    Spell(W-476,false,Hero->FireCD,.74f);
    Spell(W-246,true,Hero->FrostCD,6);
    if(G->Time<8&&!G->bRadii){
        Text(TEXT("WASD    Движение"),36,H-85,17,White);
        Text(TEXT("Shift    Шаг       H    Радиусы"),36,H-60,17,White);
    }
    if(G->Wave>1&&FMath::Fmod(G->Time,30.f)<2.2f)Text(TEXT("Новая волна     +15 здоровья"),X,100,21,Gold,.5);
    for(auto Z:G->Horde){
        if(!IsValid(Z)||!Z->HP)continue;
        FVector P=Z->GetActorLocation();
        FVector Screen=Project(P+FVector(0,0,124));
        if(Screen.Z<=0||!G->Clear(Hero->GetActorLocation(),P))continue;
        float A=Screen.X/S,B=Screen.Y/S;
        if(Z->State==EZedState::Frozen||Z->State==EZedState::Slow)Diamond(A,B,7,Ice);
        if(Z->State==EZedState::Roar||Z->State==EZedState::Strike)Text(TEXT("!"),A,B-15,28,Fire,.5);
        if(Z->HP<100){
            Box(A-20,B+13,40,4,Ink);Box(A-20,B+13,.4*Z->HP,4,Fire);
        }
    }
    if(G->bRadii){
        auto Ring=[&](float Radius,FLinearColor Color){
            FVector Last;
            for(int I=0;I<=144;I++){
                FVector P=Hero->GetActorLocation()+FRotator(0,2.5*I,0).Vector()*Radius-FVector(0,0,82);
                FVector Now=Project(P);
                if(I>0 && Last.Z>0 && Now.Z>0)DrawLine(Last.X,Last.Y,Now.X,Now.Y,Color,2*S);
                Last=Now;
            }
        };
        Ring(G->WakeRadius,Gold);Ring(G->RoarRadius,Fire);Ring(G->FrostRadius,Ice);
        Text(FString::Printf(TEXT("Обнаружение   %.1f м"),G->WakeRadius/100),36,H-113,18,Gold);
        Text(FString::Printf(TEXT("Рёв   %.1f м"),G->RoarRadius/100),36,H-88,18,Fire);
        Text(FString::Printf(TEXT("Лёд   %.1f м"),G->FrostRadius/100),36,H-63,18,Ice);
    }
}
