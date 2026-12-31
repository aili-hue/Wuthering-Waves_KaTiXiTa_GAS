#include "Cartisia/Character/GeneralFunctionComponents/HealthBar/EnemyHealthBarComponent.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemInterface.h"
#include "AttributeSet.h"
#include "Cartisia/AttributeSet/PlayerAttributes.h"
#include "Cartisia/UI/EnemyHealthBarWidget.h"
#include "GameFramework/Actor.h"

UEnemyHealthBarComponent::UEnemyHealthBarComponent()
{
	SetWidgetSpace(EWidgetSpace::Screen);
	SetWidgetClass(UEnemyHealthBarWidget::StaticClass());
	SetDrawSize(FVector2D(170.f, 22.f));
	SetDrawAtDesiredSize(false);
	SetPivot(FVector2D(0.5f, 1.f));
	SetTwoSided(true);
	SetBackgroundColor(FLinearColor::Transparent);
	SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetGenerateOverlapEvents(false);
	SetRelativeLocation(FVector(0.f, 0.f, 120.f));
}

void UEnemyHealthBarComponent::InitializeHealthBar()
{
	if (BoundAbilitySystemComponent)
	{
		RefreshHealthBar();
		return;
	}

	AActor* Owner = GetOwner();
	if (!Owner)
	{
		return;
	}

	IAbilitySystemInterface* AbilitySystemInterface = Cast<IAbilitySystemInterface>(Owner);
	UAbilitySystemComponent* AbilitySystemComponent = AbilitySystemInterface
		? AbilitySystemInterface->GetAbilitySystemComponent()
		: nullptr;
	if (!AbilitySystemComponent)
	{
		return;
	}

	BoundAbilitySystemComponent = AbilitySystemComponent;

	// 同时监听当前 HP 和 MaxHP：前者用于扣血，后者用于以后可能出现加最大生命的 Buff。
	HealthChangedHandle = AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(
		UPlayerAttributes::GetHPAttribute()).AddUObject(this, &UEnemyHealthBarComponent::HandleAttributeChanged);
	MaxHealthChangedHandle = AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(
		UPlayerAttributes::GetMaxHPAttribute()).AddUObject(this, &UEnemyHealthBarComponent::HandleAttributeChanged);

	RefreshHealthBar();
}

void UEnemyHealthBarComponent::RefreshHealthBar()
{
	UAbilitySystemComponent* AbilitySystemComponent = BoundAbilitySystemComponent.Get();
	if (!AbilitySystemComponent)
	{
		return;
	}

	const UPlayerAttributes* Attributes = AbilitySystemComponent->GetSet<UPlayerAttributes>();
	if (!Attributes)
	{
		return;
	}

	UEnemyHealthBarWidget* HealthBarWidget = Cast<UEnemyHealthBarWidget>(GetWidget());
	if (!HealthBarWidget && GetWorld())
	{
		HealthBarWidget = CreateWidget<UEnemyHealthBarWidget>(GetWorld(), UEnemyHealthBarWidget::StaticClass());
		if (HealthBarWidget)
		{
			SetWidget(HealthBarWidget);
		}
	}
	if (!HealthBarWidget)
	{
		return;
	}

	HealthBarWidget->SetHealth(Attributes->GetHP(), Attributes->GetMaxHP());
}

void UEnemyHealthBarComponent::HandleAttributeChanged(const FOnAttributeChangeData& Data)
{
	RefreshHealthBar();
}

void UEnemyHealthBarComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	UnbindAttributes();
	Super::EndPlay(EndPlayReason);
}

void UEnemyHealthBarComponent::UnbindAttributes()
{
	UAbilitySystemComponent* AbilitySystemComponent = BoundAbilitySystemComponent.Get();
	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(
			UPlayerAttributes::GetHPAttribute()).Remove(HealthChangedHandle);
		AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(
			UPlayerAttributes::GetMaxHPAttribute()).Remove(MaxHealthChangedHandle);
	}
	BoundAbilitySystemComponent = nullptr;
	HealthChangedHandle.Reset();
	MaxHealthChangedHandle.Reset();
}
