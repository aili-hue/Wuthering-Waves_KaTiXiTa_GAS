#pragma once

#include "CoreMinimal.h"
#include "Components/WidgetComponent.h"
#include "EnemyHealthBarComponent.generated.h"

class UAbilitySystemComponent;
class UPlayerAttributes;
struct FOnAttributeChangeData;

/**
 * 敌人头顶血条：以屏幕空间 WidgetComponent 显示，并监听 GAS 的 HP / MaxHP 属性变化。
 * 不轮询属性，也不修改 AttributeSet，只做显示层同步。
 */
UCLASS(ClassGroup = (Cartisia), meta = (BlueprintSpawnableComponent))
class CARTISIA_API UEnemyHealthBarComponent : public UWidgetComponent
{
	GENERATED_BODY()

public:
	UEnemyHealthBarComponent();

	/** 在敌人的 ASC InitAbilityActorInfo 之后调用；重复调用只会刷新一次显示。 */
	UFUNCTION(BlueprintCallable, Category = "UI|EnemyHealthBar")
	void InitializeHealthBar();

	UFUNCTION(BlueprintCallable, Category = "UI|EnemyHealthBar")
	void RefreshHealthBar();

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void HandleAttributeChanged(const FOnAttributeChangeData& Data);
	void UnbindAttributes();

	UPROPERTY(Transient)
	TObjectPtr<UAbilitySystemComponent> BoundAbilitySystemComponent;

	FDelegateHandle HealthChangedHandle;
	FDelegateHandle MaxHealthChangedHandle;
};
