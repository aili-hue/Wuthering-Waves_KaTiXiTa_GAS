// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "AbilitySystemInterface.h"
#include "GameplayTagContainer.h"
#include "KaTiXiYa.generated.h"

class UDA_AbilitySet;
class UGameplayEffect;
struct FGameplayTag;
class UPlayerAttributes;
class UGameplayAbility;
struct FInputActionValue;
class UCameraComponent;
class USpringArmComponent;
class UInputAction;
class UInputMappingContext;
class UAbilitySystemComponent;
class UPlayerInputHandlerComponent;
class UPlayerAbilityRuntimeComponent;
class UCharacterEquipmentComponent;
class UCharacterCameraComponent;
class UAttackFacingComponent;
class UAttackDetectionComponent;

UENUM(BlueprintType)
enum class ELandedEnum :uint8
{
	Land_Heavy UMETA(DisplayName="重着陆"),
	Land_Light UMETA(DisplayName="轻着陆地"),
	Land_Roll UMETA(DisplayName="着陆滚动")
};

UCLASS()
class CARTISIA_API AKaTiXiYa : public ACharacter , public IAbilitySystemInterface
{
	GENERATED_BODY()

public:
	// Sets default values for this character's properties
	AKaTiXiYa();
	
	UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="SpringArm")
	TObjectPtr<USpringArmComponent>SpringArmComponent;
	
	//基础移动组件
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UPlayerInputHandlerComponent> PlayerInputHandler;
	
	//外观与挂载装备组件
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UCharacterEquipmentComponent> EquipmentComponent;
	
	//第三人称相机控制组件
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UCharacterCameraComponent> CameraController;
	
	//能力注册组件
	UPROPERTY(VisibleAnywhere,BlueprintReadOnly, Category="PlayerAbilityRuntimeComponent")
	TObjectPtr<UPlayerAbilityRuntimeComponent> PlayerAbilityRuntime;
	
	//攻击转向组件
	UPROPERTY(VisibleAnywhere,BlueprintReadOnly, Category="UAttackFacingComponent")
	TObjectPtr<UAttackFacingComponent> AttackFacingComponent;
	
	//SpringArm
	UFUNCTION(BlueprintCallable,Category="Camera")
	void SetCameraArmLength(float NewArmLength);

	//攻击检测组件
	UPROPERTY(VisibleAnywhere,Category="AttackDetectionComponent")
	TObjectPtr<UAttackDetectionComponent>AttackDetectionComponent;
	
	//变身/大招期间隐藏或恢复身上的武器（挂载的武器 Actor + 自带的剑组件）
	UFUNCTION(BlueprintCallable,Category="Mesh")
	void SetWeaponHidden(bool bInHidden);

protected:
	
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;
	
	//Mesh
	
	UPROPERTY(EditAnywhere)
	TObjectPtr<USkeletalMeshComponent>SkeletalMesh;
	UPROPERTY(EditAnywhere)
	FName SkeletalMeshSocket= TEXT("sword");
	
	UPROPERTY(EditAnywhere)
	TSubclassOf<AActor>WeaponMesh;
	
	UPROPERTY(EditAnywhere)
	TSubclassOf<AActor>SwordMesh;
	
	UPROPERTY(EditAnywhere,Category="MeshName")
	FName WeaponSocket;
	
	UPROPERTY(EditAnywhere,Category="MeshName")
	FName SwordName;
	
	UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Mesh")
	TObjectPtr<USkeletalMeshComponent> DollMesh;
	UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Name")
	FName DollMeshSocket= TEXT("Bip001RHandDoll");
	//lens
	
	UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Camera")
	TObjectPtr<UCameraComponent> CameraComponent;
	
	//Input
	UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="InputMappingContext")
	TObjectPtr<UInputMappingContext>IMC_Foundation;
	
	UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="InputAction")
	TObjectPtr<UInputAction> IA_Move;
	
	UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="InputAction")
	TObjectPtr<UInputAction> IA_Perspective;
	
	UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="InputAction")
	TObjectPtr<UInputAction> IA_Right_MouseButton;
	
	UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="InputAction")
	TObjectPtr<UInputAction> IA_Shift_L;
	
	UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="InputAction")
	TObjectPtr<UInputAction> IA_Shift_R;
	
	UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="InputAction")
	TObjectPtr<UInputAction> IA_Ctrl;
	
	UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="InputAction")
	TObjectPtr<UInputAction> IA_Mouse_Wheel;
	
	UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="InputAction")
	TObjectPtr<UInputAction> IA_Space;
	
	UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="InputAction")
	TObjectPtr<UInputAction> IA_Left_MouseButton;
	
	UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="InputAction")
	TObjectPtr<UInputAction> IA_E;
	
	UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="InputAction")
	TObjectPtr<UInputAction> IA_Q;
	
	//Init
	UFUNCTION()
	void InitInputMappingContext();
	
	//InputEvent
	
	UFUNCTION()
	void MoveInputEvent(const FVector2D& MousePosition2D);

	UFUNCTION()
	void EndMoveInputEvent();

	UFUNCTION()
	void MouseWheelEvent(float Direction);

	//Landed
	
	float LandedTime= 0.f;
	
	void LandedEvent();
	
	UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Landed")
	ELandedEnum LandedEnum= ELandedEnum::Land_Light;
	
	//GAS
	UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Gameplay")
	TObjectPtr<UAbilitySystemComponent>AbilitySystemComponent;
	
	//角色属性
	UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Attributes")
	TObjectPtr<UPlayerAttributes>PlayerAttributes;
	
	//InterruptAnimation
	
	UPROPERTY(EditAnywhere,Category="CancelSkill_AbilityTag")
	TArray<FGameplayTag> AbilityTag;
	
	//Stop_GE_Buff
	void SpeedSwitching();
	
	//用于打断当前GA
	UFUNCTION(BlueprintCallable,Category="Animation")
	void InterruptAnimation(FGameplayTag AbilityAnimationTag);
	
	//由角色本身产生的标签Buff状态，比如:Jumping,Moving 而产生的 buff
	UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="GameplayEffect")
	TMap<FGameplayTag,TSubclassOf<UGameplayEffect>> BuffEffect;
	
	//授予落地Buff(Data.Landed对应GE, 落地后生效的状态效果)
	void Data_LandedEvent();

	// 运行时标签事件的表现适配：只更新模型/武器外观。
	void HandleDollActiveChanged(bool bDollActive);
	void HandleUltimateVisualChanged(bool bUltimateForm);
	
	// Landing Time
	
	UPROPERTY(EditAnywhere,Category="LandingTime")
	float Land_RollTime= 1.3f;
	
	UPROPERTY(EditAnywhere,Category="LandingTime")
	float Land_LightTime= 1.f;

	//重击蓄力所需时间
	UPROPERTY(EditAnywhere,Category="Combat")
	float HeavyAttackThreshold = 0.3f;
	
	//技能组
	
	UPROPERTY(EditAnywhere,Category="AbilitySet")
	TObjectPtr<UDA_AbilitySet>BaseAbilitySet;
	
	UPROPERTY(EditDefaultsOnly, Category = "AbilitySet")
	TObjectPtr<UDA_AbilitySet> UltimateAbilitySet;

public:
	// Called to bind functionality to input
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

	virtual void PossessedBy(AController* NewController)override;
	
	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;
	
	virtual void OnMovementModeChanged(EMovementMode PreviousMovementMode, uint8 PreviousCustomMode = 0) override;
	
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
};
