// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "PlayerInputHandlerComponent.generated.h"

struct FInputActionValue;
class UInputAction;
class UEnhancedInputComponent;

//移动输入
DECLARE_MULTICAST_DELEGATE_OneParam(FMoveInputTriggeredSignature, const FVector2D&);
DECLARE_MULTICAST_DELEGATE(FMoveInputCompletedSignature);

//弹簧臂
DECLARE_MULTICAST_DELEGATE_OneParam(FZoomInputTriggeredSignature, float);

UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class CARTISIA_API UPlayerInputHandlerComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	// Sets default values for this component's properties
	UPlayerInputHandlerComponent();
	
	void BindMovementInput(UEnhancedInputComponent* EnhancedInputComponent,UInputAction* MoveAction);
	
	FMoveInputTriggeredSignature OnMoveInputTriggered;
	FMoveInputCompletedSignature OnMoveInputCompleted;
	
	void BindPerspectiveInput(
	UEnhancedInputComponent* EnhancedInputComponent,
	UInputAction* PerspectiveAction);

	void BindZoomInput(
		UEnhancedInputComponent* EnhancedInputComponent,
		UInputAction* ZoomAction);

	FZoomInputTriggeredSignature OnZoomInputTriggered;
	
protected:
	// Called when the game starts
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
private:
	void HandleMoveInput(const FInputActionValue& InputEvent);
	void HandleMoveCompleted(const FInputActionValue& InputEvent);
	
	void HandlePerspectiveInput(const FInputActionValue& InputEvent);
	void HandleZoomInput(const FInputActionValue& InputEvent);
};
