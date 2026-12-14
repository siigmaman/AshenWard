#include "WardGame.h"
#include "Eclipse.h"
#include "Engine/Font.h"
#include "Kismet/GameplayStatics.h"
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
    auto MakeFont=[&](int32 Size,FName Weight){
        auto Font=NewObject<UFont>(this);
        Font->FontCacheType=EFontCacheType::Runtime;
        Font->RuntimeFontSource=ERuntimeFontSource::CoreStyleDefault;
        Font->LegacyFontSize=Size;
        Font->LegacyFontName=Weight;
        return Font;
    };
    if(!Headline)Headline=MakeFont(68,"Bold");
    if(!BodyFont)BodyFont=MakeFont(19,"Regular");
    const FLinearColor Violet(.76,.48,1),Night(.008,.012,.034,.95);
    auto Text=[&](FString Label,float A,float B,float Height,FLinearColor C,float Align=0){
        auto Font=Height>=28?Headline.Get():BodyFont.Get();
        float TW,TH;
        GetTextSize(Label,TW,TH,Font,1);
        float Scale=Height*S/FMath::Max(TH,1.f);
        if(C.R>.05f)DrawText(Label,Ink,A*S-TW*Scale*Align+S,(B+1.6f)*S,Font,Scale);
        DrawText(Label,C,A*S-TW*Scale*Align,B*S,Font,Scale);
    };
    auto Diamond=[&](float A,float B,float R,FLinearColor Color){
        Line(A-R,B,A,B-R,Color);Line(A,B-R,A+R,B,Color);
        Line(A+R,B,A,B+R,Color);Line(A,B+R,A-R,B,Color);
    };
    auto Crest=[&](float A,float B,float R,FLinearColor Color){
        Diamond(A,B,R,Color); Diamond(A,B,R*.48f,Color);
        Line(A-R*1.52,B,A-R*.48,B,Color);Line(A+R*.48,B,A+R*1.52,B,Color);
        Line(A,B-R*1.36,A,B-R*.8,Color);Line(A,B+R*.8,A,B+R*1.36,Color);
    };
    if(!G->bStarted){
        for(int I=0;I<128;I++){
            float U=I/128.f;
            Box(I*5,0,5.f,H,{.004,.008,.024,FMath::Clamp(1.05f-U*U*1.2f,0.f,.97f)});
        }
        Box(0,0,W,7,Ink);Box(0,H-7,W,7,Ink);
        float L=64;
        Crest(L+24,Y-251,16,Gold);
        Text(TEXT("ХРОНИКИ ЗАТМЕНИЯ"),L+65,Y-264,23,Gold);
        Text(TEXT("ASHEN"),L-5,Y-211,103,White);
        Text(TEXT("WARD"),L-5,Y-127,103,White);
        Line(L,Y+3,L+340,Y+3,Gold,1);
        Text(TEXT("Маг против зомби"),L,Y+22,30,White);
        Text(TEXT("Сдержи орду. Уничтожь Око затмения."),L,Y+66,21,Muted);
        Text(TEXT("Три убийства заряжают гром."),L,Y+95,21,Muted);
        Box(L,Y+164,324,53,Gold);
        Text(TEXT("ENTER      НАЧАТЬ БОЙ"),L+162,Y+178,22,Night,.5);
        Text(FString::Printf(TEXT("Рекорд    %d       /       %s"),G->Record,*Elapsed(G->BestTime)),L,Y+245,19,White);
        Text(G->bMusic?TEXT("M    Музыка включена"):TEXT("M    Музыка выключена"),W-38,H-54,18,White,1);
        return;
    }
    if(G->bChoosing){
        Box(0,0,W,H,{.002,.004,.014,.79});
        Crest(X,Y-211,19,Gold);
        Text(FString::Printf(TEXT("ВОЛНА  %02d"),G->Wave),X,Y-171,19,Gold,.5);
        Text(TEXT("Выбери благословение"),X,Y-142,42,White,.5);
        Text(TEXT("Бой приостановлен. Нажми 1, 2 или 3."),X,Y-81,19,Muted,.5);
        const TCHAR* Names[]={TEXT("Пламя"),TEXT("Стужа"),TEXT("Ветер")};
        const TCHAR* Details[]={TEXT("Перезарядка −0,066 с"),TEXT("+0,75 м и перезарядка −0,8 с"),TEXT("Перезарядка −0,42 с")};
        FLinearColor Tints[]={Fire,Ice,Violet};
        for(int I=0;I<3;I++){
            float C=X+(I-1)*314;
            Box(C-147,Y-22,294,196,Night);
            Box(C-147,Y-22,294,3,Tints[I]);
            Diamond(C,Y+17,19,Tints[I]);
            Text(FString::FromInt(I+1),C,Y+7,20,White,.5);
            Text(Names[I],C,Y+49,30,Tints[I],.5);
            auto Count=G->Blessings[I];
            Text(Count<3?Details[I]:TEXT("+30 здоровья и 250 очков"),C,Y+95,18,White,.5);
            for(int J=0;J<3;J++)Box(C-47+J*33,Y+138,28,4,J<Count?Tints[I]:FLinearColor(.16,.18,.24));
        }
        Text(TEXT("После выбора у тебя будет секунда неуязвимости."),X,Y+215,19,White,.5);
        return;
    }
    if(UGameplayStatics::IsGamePaused(this)){
        Box(0,0,W,H,{.002,.004,.014,.77});
        Crest(X,Y-199,20,Gold);
        Text(TEXT("ПАУЗА"),X,Y-152,49,White,.5);
        const TCHAR* Keys[]={TEXT("WASD   /   Shift"),TEXT("ЛКМ   /   ПКМ"),TEXT("Пробел"),TEXT("Q"),TEXT("H   /   M")};
        const TCHAR* Labels[]={TEXT("Бег и шаг"),TEXT("Огненный шар и ледяная волна"),TEXT("Рывок по направлению движения"),TEXT("Гром после трёх убийств"),TEXT("Радиусы и музыка")};
        for(int I=0;I<5;I++){
            Text(Keys[I],X-228,Y-64+I*38,21,Gold);
            Text(Labels[I],X-54,Y-64+I*38,21,White);
        }
        Text(TEXT("[ P ]     ПРОДОЛЖИТЬ"),X,Y+158,24,Ice,.5);
        return;
    }
    if(Hero->Wound>0)Box(0,0,W,H,{.8,.01,.015,Hero->Wound*.32f});
    if(!Hero->Health && G->EndAge>2.1f){
        Box(0,0,W,H,{.002,.004,.014,.67});
        Diamond(X,Y-139,17,Gold);
        Diamond(X,Y-139,8,Fire);
        Text(TEXT("СВЯТИЛИЩЕ ПАЛО"),X,Y-101,46,White,.5);
        Text(FString::Printf(TEXT("Волна %d     /     %s     /     Убито %d"),G->Wave,*Elapsed(G->Time),G->Kills),X,Y-36,24,Muted,.5);
        Text(FString::Printf(TEXT("%d очков"),G->Points),X,Y+7,35,Gold,.5);
        Text(FString::Printf(TEXT("Рекорды     %d очков     /     %s"),G->Record,*Elapsed(G->BestTime)),X,Y+60,19,White,.5);
        Text(FString::Printf(TEXT("Лучшая серия   %d       /       Побед над Оком   %d"),G->MaxChain,G->Eyes),X,Y+90,18,Muted,.5);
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
    Spell(W-476,false,Hero->FireCD,G->FireDelay());
    Spell(W-246,true,Hero->FrostCD,G->FrostDelay());
    Box(30,H-89,174,58,Ink);
    Diamond(54,H-60,12,Ice);
    Text(TEXT("ПРОБЕЛ"),78,H-82,15,Ice);
    Text(TEXT("Рывок"),78,H-65,18,White);
    if(Hero->BlinkCD>0)Text(FString::Printf(TEXT("%.1f"),Hero->BlinkCD),190,H-74,18,White,1);
    Box(30,H-33,174*(1-Hero->BlinkCD/G->DashDelay()),3,Ice);
    Box(218,H-89,177,58,Ink);
    Crest(245,H-60,12,Violet);
    Text(TEXT("Q     Гром"),275,H-80,20,G->Charge==3?White:Muted);
    for(int I=0;I<3;I++)Box(276+I*34,H-48,28,5,I<G->Charge?Violet:FLinearColor(.14,.14,.21));
    if(G->Charge==3)Box(218,H-33,177,3,Violet);
    if(G->Time<10&&!G->bRadii&&!IsValid(G->Eye)){
        Text(TEXT("WASD   Бег       Shift   Шаг       H   Радиусы       P   Пауза"),X,H-120,18,White,.5);
    }
    if(G->Chain>1){
        Text(FString::Printf(TEXT("СЕРИЯ   ×%d"),G->Chain),W-47,99,23,Gold,1);
        Box(W-47-134*G->ChainTime/4.5,129,134*G->ChainTime/4.5,3,Gold);
    }
    for(const auto& P:G->Popups){
        FVector B=Project(P.Point+FVector(0,0,98*(1-P.Life)));
        if(B.Z>0)Text(FString::Printf(TEXT("+%d"),P.Amount),B.X/S,B.Y/S,22,Gold,.5);
    }
    auto Threat=[&](FVector Point,FLinearColor Col,float Radius){
        FVector D=Hero->GetActorRotation().UnrotateVector(Point-Hero->GetActorLocation()).GetSafeNormal2D();
        float A=X+D.Y*Radius,B=Y-D.X*Radius;
        Line(A,B,A-D.Y*13+D.X*6,B+D.X*13+D.Y*6,Col,3);
        Line(A,B,A-D.Y*13-D.X*6,B+D.X*13-D.Y*6,Col,3);
    };
    if(IsValid(G->Eye)){
        auto Eye=G->Eye.Get();
        Box(X-165,81,330,43,Ink);
        Text(TEXT("ОКО ЗАТМЕНИЯ"),X,85,17,White,.5);
        for(int I=0;I<Eye->MaxHP;I++){
            float Step=300.f/Eye->MaxHP;
            Box(X-150+I*Step,109,Step-4,6,I<Eye->HP?Fire:FLinearColor(.19,.07,.07));
        }
        FVector A=Project(Eye->GetActorLocation());
        if(A.Z<=0||A.X<0||A.X>Canvas->SizeX||A.Y<0||A.Y>Canvas->SizeY)Threat(Eye->GetActorLocation(),Gold,143);
        if(Eye->Warning>0 && FVector::Dist2D(Eye->Target,Hero->GetActorLocation())<AEclipse::Hazard){
            Box(X-169,Y+92,338,36,Ink);
            Text(FString::Printf(TEXT("ВЫЙДИ ИЗ КРУГА     %.1f с"),Eye->Warning),X,Y+99,21,Fire,.5);
        }
    }
    if(G->BannerTime>0)Text(G->Banner,X,IsValid(G->Eye)?138:98,22,Gold,.5);
    for(auto Z:G->Horde){
        if(!IsValid(Z)||!Z->HP)continue;
        FVector P=Z->GetActorLocation();
        FVector Local=Hero->GetActorRotation().UnrotateVector(P-Hero->GetActorLocation());
        if(Local.Size2D()<610 && Local.X<.52*Local.Size2D() && Z->State!=EZedState::Frozen)
            Threat(P,Z->State==EZedState::Strike?Fire:Gold,109);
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
        Text(FString::Printf(TEXT("Обнаружение   %.1f м"),G->WakeRadius/100),36,H-184,18,Gold);
        Text(FString::Printf(TEXT("Рёв   %.1f м"),G->RoarRadius/100),36,H-159,18,Fire);
        Text(FString::Printf(TEXT("Лёд   %.1f м"),G->FrostRadius/100),36,H-134,18,Ice);
    }
}
