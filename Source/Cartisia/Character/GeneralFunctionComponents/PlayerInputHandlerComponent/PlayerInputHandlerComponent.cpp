// Fill out your copyright notice in the Description page of Project Settings.


#include "PlayerInputHandlerComponent.h"
#include "EnhancedInputComponent.h"

// Sets default values for this component's properties
UPlayerInputHandlerComponent::UPlayerInputHandlerComponent()
{
	// Set this component to be initialized when the game starts, and to be ticked every frame.  You can turn these features
	// off to improve performance if you don't need them.
	PrimaryComponentTick.bCanEverTick = false;
}

void UPlayerInputHandlerComponent::BindMovementInput(UEnhancedInputComponent* EnhancedInputComponent,
	UInputAction* MoveAction)
{
	if (!EnhancedInputComponent ||!MoveAction)return;
	EnhancedInputComponent->BindAction(MoveAction,ETriggerEvent::Triggered,this, &ThisClass::HandleMoveInput);
	EnhancedInputComponent->BindAction(MoveAction,ETriggerEvent::Completed,this, &ThisClass::HandleMoveCompleted);
}

void UPlayerInputHandlerComponent::BindPerspectiveInput(UEnhancedInputComponent* EnhancedInputComponent,
	UInputAction* PerspectiveAction)
{
	if (!EnhancedInputComponent ||!PerspectiveAction)return;
	EnhancedInputComponent->BindAction(PerspectiveAction,ETriggerEvent::Triggered,this, &ThisClass::HandlePerspectiveInput);
}

void UPlayerInputHandlerComponent::BindZoomInput(UEnhancedInputComponent* EnhancedInputComponent,
	UInputAction* ZoomAction)
{
	if (!EnhancedInputComponent ||!ZoomAction)return;
	EnhancedInputComponent->BindAction(ZoomAction,ETriggerEvent::Started,this, &ThisClass::HandleZoomInput);
}


// Called when the game starts
void UPlayerInputHandlerComponent::BeginPlay()
{
	Super::BeginPlay();
}

// Called every frame
void UPlayerInputHandlerComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
}

void UPlayerInputHandlerComponent::HandleMoveInput(const FInputActionValue& InputEvent)
{
	const FVector2D Axis = InputEvent.Get<FVector2D>();
	OnMoveInputTriggered.Broadcast(Axis);
	
	if (APawn* Pawn = Cast<APawn>(GetOwner()))
	{
		if (AController* Controller = Pawn->GetController())
		{
			const FRotationMatrix YawMatrix(FRotator(0.f, Controller->GetControlRotation().Yaw, 0.f));
			const FVector Forward = YawMatrix.GetUnitAxis(EAxis::X);
			const FVector Right = YawMatrix.GetUnitAxis(EAxis::Y);
			
			Pawn->AddMovementInput(Forward,Axis.X);
			Pawn->AddMovementInput(Right,Axis.Y);
		}
	}
}

void UPlayerInputHandlerComponent::HandleMoveCompleted(const FInputActionValue& InputEvent)
{
	OnMoveInputCompleted.Broadcast();
}

void UPlayerInputHandlerComponent::HandlePerspectiveInput(const FInputActionValue& InputEvent)
{
	const FVector2D Axis = InputEvent.Get<FVector2D>();
	if (APawn* Pawn = Cast<APawn>(GetOwner()))
	{
		Pawn->AddControllerPitchInput(Axis.Y);
		Pawn->AddControllerYawInput(Axis.X);
	}
}

void UPlayerInputHandlerComponent::HandleZoomInput(const FInputActionValue& InputEvent)
{
	OnZoomInputTriggered.Broadcast(InputEvent.Get<float>());
}

