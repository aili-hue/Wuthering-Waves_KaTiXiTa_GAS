#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "EnemyHealthBarWidget.generated.h"

class UProgressBar;
class UTextBlock;

/** 纯 C++ 构建的敌人血量条，数值由 UEnemyHealthBarComponent 推送。 */
UCLASS()
class CARTISIA_API UEnemyHealthBarWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "UI|EnemyHealthBar")
	void SetHealth(float CurrentHealth, float MaxHealth);

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	void BuildWidget();

private:
	UPROPERTY(Transient)
	TObjectPtr<UProgressBar> HealthProgressBar;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> HealthValueText;
};
