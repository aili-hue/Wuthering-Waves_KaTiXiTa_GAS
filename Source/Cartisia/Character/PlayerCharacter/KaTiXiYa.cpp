#include "KaTiXiYa.h"
#include "EnhancedInputComponent.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Cartisia/AttributeSet/PlayerAttributes.h"
#include "AbilitySystemComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Cartisia/Character/GeneralFunctionComponents/PlayerAbilityRuntimeComponent/PlayerAbilityRuntimeComponent.h"
#include "Cartisia/Character/GeneralFunctionComponents/PlayerInputHandlerComponent/PlayerInputHandlerComponent.h"
#include "Cartisia/Character/GeneralFunctionComponents/CharacterEquipmentComponent/CharacterEquipmentComponent.h"
#include "Cartisia/Character/GeneralFunctionComponents/CharacterCameraComponent/CharacterCameraComponent.h"
#include "Cartisia/DataAsset/AbilitySet/DA_AbilitySet.h"
#include "Cartisia/UI/GraphicsSettingsWidget.h"
#include "Cartisia/AbilitySystem/CartisiaGameplayTags.h"

using namespace CartisiaGameplayTags;

// Sets default values
AKaTiXiYa::AKaTiXiYa()
{
	PrimaryActorTick.bCanEverTick = true;
	
	PlayerInputHandler= CreateDefaultSubobject<UPlayerInputHandlerComponent>(FName("PlayerInputHandler"));
	
	PlayerAbilityRuntime=CreateDefaultSubobject<UPlayerAbilityRuntimeComponent>(FName("PlayerAbilityRuntimeComponent"));
	
	SpringArmComponent=CreateDefaultSubobject<USpringArmComponent>(FName("SpringArmComponent"));
	SpringArmComponent->SetupAttachment(RootComponent);
	
	CameraComponent=CreateDefaultSubobject<UCameraComponent>(FName("CameraComponent"));
	CameraComponent->SetupAttachment(SpringArmComponent);
	
	CameraController=CreateDefaultSubobject<UCharacterCameraComponent>(FName("CameraController"));
	if (CameraController)
	{
		CameraController->SetupCamera(SpringArmComponent);
	}
	
	AbilitySystemComponent=CreateDefaultSubobject<UAbilitySystemComponent>(FName("AbilitySystemComponent"));
	PlayerAttributes=CreateDefaultSubobject<UPlayerAttributes>(TEXT("PlayerAttributes"));
	
	DollMesh= CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("DollMesh"));
	if (DollMesh)
	{
		DollMesh->SetupAttachment(GetMesh(),DollMeshSocket);
	}
	
	SkeletalMesh= CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("SkeletalMesh"));
	
	if (SkeletalMesh)
	{
		SkeletalMesh->SetupAttachment(GetMesh(),SkeletalMeshSocket);
		SkeletalMesh->SetVisibility(false);
		//给"武器隐藏"动画通知用: 通知按这个 Tag 找武器网格
		SkeletalMesh->ComponentTags.AddUnique(TEXT("Weapon"));
	}
	
	EquipmentComponent=CreateDefaultSubobject<UCharacterEquipmentComponent>(FName("EquipmentComponent"));
	if (EquipmentComponent)
	{
		EquipmentComponent->SetupEquipment(GetMesh(), SkeletalMesh, DollMesh);
	}
}

// Called when the game starts or when spawned
// 作用: 初始化输入映射、重生后授予落地Buff、按默认武器生成并挂载武器Actor,
// 把技能组数据交给运行时组件；该组件负责监听形态标签并切换技能组，角色只适配外观表现。
void AKaTiXiYa::BeginPlay()
{
	Super::BeginPlay();

	InitInputMappingContext();
	Data_LandedEvent();
	if (EquipmentComponent)
	{
		EquipmentComponent->SpawnAttachmentActor(WeaponMesh, WeaponSocket);
	}
	
	if (PlayerAbilityRuntime)
	{
		PlayerAbilityRuntime->SetInterruptAbilityTags(AbilityTag);
		PlayerAbilityRuntime->SetHeavyAttackThreshold(HeavyAttackThreshold);
		PlayerAbilityRuntime->SetAbilitySets(BaseAbilitySet, UltimateAbilitySet);
		PlayerAbilityRuntime->OnDollActiveChanged.AddUObject(this, &AKaTiXiYa::HandleDollActiveChanged);
		PlayerAbilityRuntime->OnUltimateFormChanged.AddUObject(this, &AKaTiXiYa::HandleUltimateVisualChanged);
	}
	
	if (PlayerInputHandler)
	{
		PlayerInputHandler->OnMoveInputTriggered.AddUObject(this, &AKaTiXiYa::MoveInputEvent);
		PlayerInputHandler->OnMoveInputCompleted.AddUObject(this, &AKaTiXiYa::EndMoveInputEvent);
		PlayerInputHandler->OnZoomInputTriggered.AddUObject(this, &AKaTiXiYa::MouseWheelEvent);
	}
	
	//移动视角
	if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
	{
		bUseControllerRotationYaw = false;          // 控制器不再拽角色
		MoveComp->bOrientRotationToMovement = true; // 平时朝移动方向
		MoveComp->RotationRate = FRotator(0.f, 720.f, 0.f); //控制旋转的速度
	}
	
	// DLSS 画质切换面板：只给本地控制的玩家创建，直接叠在视口左上角
	if (IsLocallyControlled())
	{
		if (APlayerController* PC = Cast<APlayerController>(GetController()))
		{
			UGraphicsSettingsWidget::ShowForPlayer(PC);
		}
	}
}

// 作用: 运行时组件监听 State.Visual.Doll 后广播的结果——标签存在时显示娃娃模型，消失时恢复武器显示。
void AKaTiXiYa::HandleDollActiveChanged(bool bDollActive)
{
	if (!WeaponMesh)return;
	
	if (EquipmentComponent)
	{
		EquipmentComponent->SetDollActive(bDollActive);
	}
}


// 作用: 向本地玩家注册基础输入映射上下文(IMC_Foundation), 使角色默认输入(移动/攻击/技能等)生效。
void AKaTiXiYa::InitInputMappingContext()
{
	if (AController* InputController = Cast<AController>(GetController()))
	{
		if (APlayerController* PlayerController = Cast<APlayerController>(InputController))
		{
			if (ULocalPlayer* LocalPlayer = PlayerController->GetLocalPlayer())
			{
				if (UEnhancedInputLocalPlayerSubsystem* LocalPlayerSubsystem = LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
				{
					if (IMC_Foundation)
					{
						LocalPlayerSubsystem->AddMappingContext(IMC_Foundation,0);
					}
				}
			}
		}
	}
}

// 作用: 移动输入(IA_Move)触发时——先通过InterruptAnimation打断可打断的技能, 再在非移动状态下施加移动Buff,
// 最后将输入方向换算成基于控制器朝向的前/右向量, 调用AddMovementInput驱动角色移动(相对摄像机方向移动)。
void AKaTiXiYa::MoveInputEvent(const FVector2D& MousePosition2D)
{                              
	for (const FGameplayTag& Tag: AbilityTag)
	{
		InterruptAnimation(Tag);
	}
	
	if (PlayerAbilityRuntime)
	{
		if (const TSubclassOf<UGameplayEffect>* Effect = BuffEffect.Find(Data_Moving))
		{
			if (!PlayerAbilityRuntime->HasTag(Data_Moving))
			{
				PlayerAbilityRuntime->ApplyTrackedEffect(Data_Moving, *Effect);
			}
		}
	}
}

// 作用: 移动输入结束(IA_Move Completed)时——移除移动Buff; 若不在坠落状态则发出 Ability.StopWalking 事件(急停/调整数值),
// 再调用SpeedSwitching施加停止类Buff。注释说明: 因跳跃会阻止急停动画GA, 故把"数值修改"与"调整"拆成两个GA处理。
void AKaTiXiYa::EndMoveInputEvent()
{
	
	if (!PlayerAbilityRuntime)
	{
		return;
	}

	if (PlayerAbilityRuntime->HasTag(Data_Moving))
	{
		PlayerAbilityRuntime->RemoveTrackedEffect(Data_Moving);
	}

	//因为跳跃会阻止急停动画Ability，所以我将他的修改数值和数值调整分为了两个GA
	if (!PlayerAbilityRuntime->HasTag(Data_Falling))
	{
		PlayerAbilityRuntime->SendAbilityEvent(Ability_StopWalking);
	}

	SpeedSwitching();
}

// 作用: 鼠标滚轮输入触发时——按滚轮方向以步长30调整相机弹簧臂目标长度(TargetLength), 限制在[60, MaxTargetLength]区间, 由Tick负责插值平滑。
void AKaTiXiYa::MouseWheelEvent(float Direction)
{
	if (CameraController)
	{
		CameraController->Zoom(Direction);
	}
}

// 作用: 外部(如终极技能结尾)设置相机弹簧臂长度——同步更新TargetLength与SpringArmComponent, 防止Tick插值把长度拉回滚轮缩放值。
void AKaTiXiYa::SetCameraArmLength(float NewArmLength)
{
	if (CameraController)
	{
		CameraController->SetCameraArmLength(NewArmLength);
	}
}

// 作用: 变身/大招期间隐藏或恢复身上的武器（挂载的武器 Actor + 角色自带的剑组件），恢复时按隐藏前的可见性还回去。
void AKaTiXiYa::SetWeaponHidden(bool bInHidden)
{
	if (EquipmentComponent)
	{
		EquipmentComponent->SetWeaponHidden(bInHidden);
	}
}
// 作用: 落地事件(由OnMovementModeChanged在坠落→行走/寻路时调用)——
//   ①发出 Event.EndAbilityJump 结束跳跃GA;
//   ②依据腾空时长(距上次进入坠落的时间)判定落地形态(滚动/重着陆/轻着陆)并记录到LandedEnum, 达到滚动阈值时发出 Ability.Landed 事件;
//   ③清除坠落Buff(Data.Airborne.Falling)与飞行Buff(Data.Airborne.Flying)以结束相关状态。
void AKaTiXiYa::LandedEvent()
{
	
	float Time=GetWorld()->TimeSeconds-LandedTime;
	
	if (AbilitySystemComponent)
	{
		
		FGameplayEventData Data;
		Data.Instigator=this;
		Data.EventTag=Event_EndAbilityJump;
		AbilitySystemComponent->HandleGameplayEvent(Event_EndAbilityJump,&Data);
		
		if (Time >= Land_RollTime)
		{
			FGameplayEventData TimeData;
			TimeData.Instigator=this;
			TimeData.EventTag=Ability_Landed;
			
			AbilitySystemComponent->HandleGameplayEvent(Ability_Landed,&TimeData);
			LandedEnum=ELandedEnum::Land_Roll;
		}
		else if (Time<= Land_RollTime && Time > Land_LightTime)
		{
			LandedEnum=ELandedEnum::Land_Heavy;
		}
		else
		{
			LandedEnum=ELandedEnum::Land_Light;
		}
		
		LandedTime= 0.f;
		
		if (PlayerAbilityRuntime && PlayerAbilityRuntime->HasTag(Data_Falling))
		{
			PlayerAbilityRuntime->RemoveTrackedEffect(Data_Falling);
		}
		if (PlayerAbilityRuntime && PlayerAbilityRuntime->HasTag(Data_Flying))
		{
			PlayerAbilityRuntime->RemoveTrackedEffect(Data_Flying);
		}
	}
	
}

// 作用: 急停Buff切换(移动停止时调用)——当角色不在移动状态时, 向自身施加"停止(Data.Stop)"Buff用于调整移动相关数值(如速度曲线), 供StopWalking GA拆分工序使用。
void AKaTiXiYa::SpeedSwitching()
{
	if (!PlayerAbilityRuntime)
	{
		return;
	}

	if (const TSubclassOf<UGameplayEffect>* Effect = BuffEffect.Find(Data_Stop))
	{
		PlayerAbilityRuntime->ApplyGameplayEffect(*Effect, 1.f);
	}
}


// 作用: 打断动画GA——当角色持有"可打断"标签(State.Interruptible)时, 取消指定的技能Ability(供移动/跳跃等输入事件在发起前打断当前动画技能)。
void AKaTiXiYa::InterruptAnimation(FGameplayTag AbilityAnimationTag)
{
	if (PlayerAbilityRuntime)
	{
		PlayerAbilityRuntime->InterruptAbility(AbilityAnimationTag);
	}
}


// 作用: 落地Buff授予——若BuffEffect表配置了Data.Landed对应buff, 则向自身施加"着陆(Data.Landed)"Buff(落地后短时间内生效的状态效果, 如落地硬直/滚动)。
void AKaTiXiYa::Data_LandedEvent()
{
	if (!PlayerAbilityRuntime)
	{
		return;
	}

	if (const TSubclassOf<UGameplayEffect>* Effect = BuffEffect.Find(Data_Landed))
	{
		PlayerAbilityRuntime->ApplyTrackedEffect(Data_Landed, *Effect);
	}
}

// 作用: 运行时组件监听 State.Form.Ultimate 后广播的结果——只负责终极形态/基础形态的武器外观。
// 技能组的清除、授予和切换由 UPlayerAbilityRuntimeComponent 自己完成。
void AKaTiXiYa::HandleUltimateVisualChanged(bool bUltimateForm)
{
	if (!EquipmentComponent)
	{
		return;
	}

	if (bUltimateForm)
	{
		EquipmentComponent->SpawnAttachmentActor(SwordMesh, SwordName);
	}
	else
	{
		EquipmentComponent->SpawnAttachmentActor(WeaponMesh, WeaponSocket);
	}
}

FVector AKaTiXiYa::GetAttackDirection() const
{
	//  索敌目标优先:有锁就打锁的那个
	/*if (AActor* Target = GetLockOnTarget())
	{
		FVector ToTarget = Target->GetActorLocation() - GetActorLocation();
		ToTarget.Z = 0.f;                      
		if (!ToTarget.IsNearlyZero(1.f))
		{
			return ToTarget.GetSafeNormal();
		}
	}*/

	//玩家按了方向就以输入为准
	FVector InputDir = GetLastMovementInputVector();
	InputDir.Z= 0.f;
	if (!InputDir.IsNearlyZero(0.1f))
	{
		return InputDir.GetSafeNormal();
	}
	
	//什么都没按，就保持现在的朝向
	return GetActorForwardVector().GetSafeNormal2D();
}

void AKaTiXiYa::FaceAttackDirection(bool bInstant)
{
	const FVector Dir = GetAttackDirection();
	if (Dir.IsNearlyZero())
	{
		return;  // 方向算不出来就别转，避免转成 0,0,0
	}

	const FRotator TargetRot(0.f, Dir.Rotation().Yaw, 0.f);   // 获取Input朝向

	if (bInstant)
	{
		SetActorRotation(TargetRot);
	}
	else
	{
		SetActorRotation(FMath::RInterpConstantTo(
			GetActorRotation(), TargetRot, GetWorld()->GetDeltaSeconds(), 720.f));
	}
}

// Called to bind functionality to input
// 作用: 绑定增强输入——将各InputAction(移动/视角/冲刺/行走/滚轮/跳跃/攻击/技能/终极)按事件类型(Triggered/Started/Completed)绑到对应处理函数。
void AKaTiXiYa::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	
	if (UEnhancedInputComponent* EnhancedInputComponent=Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		if (PlayerInputHandler && IA_Move && IA_Perspective && IA_Mouse_Wheel)
		{
			PlayerInputHandler->BindMovementInput(EnhancedInputComponent,IA_Move);
			PlayerInputHandler->BindPerspectiveInput(EnhancedInputComponent, IA_Perspective);
			PlayerInputHandler->BindZoomInput(EnhancedInputComponent, IA_Mouse_Wheel);
		}
		
		if (PlayerAbilityRuntime)
		{
			// 右键、左 Shift、右 Shift 都触发冲刺
			PlayerAbilityRuntime->BindSprintInput(EnhancedInputComponent, IA_Right_MouseButton);
			PlayerAbilityRuntime->BindSprintInput(EnhancedInputComponent, IA_Shift_L);
			PlayerAbilityRuntime->BindSprintInput(EnhancedInputComponent, IA_Shift_R);

			PlayerAbilityRuntime->BindWalkInput(EnhancedInputComponent, IA_Ctrl);
			PlayerAbilityRuntime->BindJumpInput(EnhancedInputComponent, IA_Space);
			PlayerAbilityRuntime->BindAttackInput(EnhancedInputComponent, IA_Left_MouseButton);
			PlayerAbilityRuntime->BindSkillInput(EnhancedInputComponent, IA_E);
			PlayerAbilityRuntime->BindUltimateInput(EnhancedInputComponent, IA_Q);
		}
	}
}

// 作用: 被Controller接管时调用——初始化能力系统的Actor信息(Owner/Avatar均为自身), 并授予基础技能组。GAS 生命周期的关键入口。
void AKaTiXiYa::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);
	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->InitAbilityActorInfo(this,this);
		
		if (PlayerAbilityRuntime)
		{
			PlayerAbilityRuntime->SwitchAbilitySet(BaseAbilitySet);
		}
	}
	
}

// 作用: 实现IAbilitySystemInterface——向GAS系统暴露本角色的AbilitySystemComponent(供其它模块通过接口安全获取)。
UAbilitySystemComponent* AKaTiXiYa::GetAbilitySystemComponent() const
{
	if (AbilitySystemComponent)
	{
		return AbilitySystemComponent;
	}
	return nullptr;
}

// 作用: 移动模式变化(GAS 状态机核心驱动)时——
//   ①进入坠落(MOVE_Falling): 移除飞行Buff并授予坠落Buff(Data.Airborne.Falling)、记录坠落起始时间、移除着陆Buff;
//   ②从坠落→行走/寻路(落地): 打断二段跳GA、授予着陆Buff(Data.Landed)并调用LandedEvent结算落地;
//   ③进入飞行(MOVE_Flying): 授予飞行Buff(Data.Airborne.Flying)。
void AKaTiXiYa::OnMovementModeChanged(EMovementMode PreviousMovementMode, uint8 PreviousCustomMode)
{
	Super::OnMovementModeChanged(PreviousMovementMode, PreviousCustomMode);
	
	if (!AbilitySystemComponent)return;
	
	//坠落
	if (GetCharacterMovement()->MovementMode == MOVE_Falling)
	{
		//销毁Flying
		if (PlayerAbilityRuntime && PlayerAbilityRuntime->HasTag(Data_Flying))
		{
			PlayerAbilityRuntime->RemoveTrackedEffect(Data_Flying);
		}
		
		if (PlayerAbilityRuntime && !PlayerAbilityRuntime->HasTag(Data_Falling))
		{
			if (const TSubclassOf<UGameplayEffect>* Effect = BuffEffect.Find(Data_Falling))
			{
				PlayerAbilityRuntime->ApplyTrackedEffect(Data_Falling, *Effect);
			}
		}
		
		LandedTime = GetWorld()->GetTimeSeconds();
		
		if (PlayerAbilityRuntime && PlayerAbilityRuntime->HasTag(Data_Landed))
		{
			PlayerAbilityRuntime->RemoveTrackedEffect(Data_Landed);
		}
		
	}
	
	//从掉落到落地
	if (PreviousMovementMode== MOVE_Falling && (GetCharacterMovement()->MovementMode == MOVE_Walking|| GetCharacterMovement()->MovementMode == MOVE_NavWalking))
	{
		InterruptAnimation(Ability_DoubleJump);
		Data_LandedEvent();
		LandedEvent();
	}
	
	//飞行模式
	if (GetCharacterMovement()->MovementMode == MOVE_Flying)
	{
		
		if (PlayerAbilityRuntime && !PlayerAbilityRuntime->HasTag(Data_Flying))
		{
			if (const TSubclassOf<UGameplayEffect>* Effect = BuffEffect.Find(Data_Flying))
			{
				PlayerAbilityRuntime->ApplyTrackedEffect(Data_Flying, *Effect);
			}
		}
	}
}

// 作用: 角色销毁/退出游玩时——解除对输入组件和运行时组件委托的绑定，防止回调悬垂。
void AKaTiXiYa::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (PlayerInputHandler)
	{
		PlayerInputHandler->OnMoveInputTriggered.RemoveAll(this);
		PlayerInputHandler->OnMoveInputCompleted.RemoveAll(this);
		PlayerInputHandler->OnZoomInputTriggered.RemoveAll(this);
	}
	
	if (PlayerAbilityRuntime)
	{
		PlayerAbilityRuntime->OnDollActiveChanged.RemoveAll(this);
		PlayerAbilityRuntime->OnUltimateFormChanged.RemoveAll(this);
	}
	Super::EndPlay(EndPlayReason);
}
