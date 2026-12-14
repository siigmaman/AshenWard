#pragma once
#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "WardAnim.generated.h"

UCLASS()
class ASHENWARD_API UWardAnim : public UAnimInstance
{
    GENERATED_BODY()
public:
    UPROPERTY(BlueprintReadOnly, Category="Combat")
    int32 PoseIndex = 0;
};
