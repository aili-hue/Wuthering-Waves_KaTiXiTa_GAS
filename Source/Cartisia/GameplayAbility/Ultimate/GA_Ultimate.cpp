// Fill out your copyright notice in the Description page of Project Settings.


#include "GA_Ultimate.h"

#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Cartisia/Camera/UltimateCameraReturnModifier.h"
#include "LevelSequenceActor.h"
#include "LevelSequencePlayer.h"
#include "MovieSceneSequencePlaybackSettings.h"
#include "Cartisia/Character/PlayerCharacter/KaTiXiYa.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "AbilitySystemComponent.h"
UGA_Ultimate::UGA_Ultimate()
{
	InstancingPolicy=EGameplayAbilityInstancingPolicy::InstancedPerActor;
}

void UGA_Ultimate::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
                                   const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
	
	AKaTiXiYa* Hero = Cast<AKaTiXiYa>(GetAvatarActorFromActorInfo());
	if (!Hero)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	// 上一次大招的交还过渡还没完又开了新大招：先停掉旧过渡，别让它把新大招的演出镜头拉偏
	if (CameraReturnModifier)
	{
		CameraReturnModifier->CancelBlend();
	}

	/*if (USpringArmComponent* SpringArm = Hero->SpringArmComponent)
	{
		SpringArm->SetRelativeLocation();
	}*/

	// 变身形态下再放大招：先把身上的武器藏起来（不论序列是否成功播放，结束/打断时都会还原）
	bHideWeaponDuringUltimate = false;
	if (UAbilitySystemComponent* ASC = GetAbilitySystemComponentFromActorInfo())
	{
		bHideWeaponDuringUltimate = ASC->HasMatchingGameplayTag(
			FGameplayTag::RequestGameplayTag(FName("State.Form.Ultimate"), false));
	}
	if (bHideWeaponDuringUltimate)
	{
		Hero->SetWeaponHidden(true);
	}

	if (USkeletalMeshComponent* MeshComp = Hero->GetMesh())
	{
		if (UltimateMesh)
		{
			MeshComp->SetSkeletalMesh(UltimateMesh);
		}
		if (UltimateAnimBP)
		{
			MeshComp->SetAnimInstanceClass(UltimateAnimBP);
		}
	}

	if (!UltimateSequence)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	// 1. 设置播放参数
	FMovieSceneSequencePlaybackSettings Settings;
	// 关闭移动/视角输入：ULevelSequencePlayer 播放时内部会调用 PlayerController->SetCinematicMode，
	// 结束时（Stop）会自动还回来，所以不需要自己再 DisableInput / EnableInput。
	// 手动那套做法在能力被打断、或序列没创建成功时会把输入永久关掉。
	Settings.bDisableMovementInput = true;
	Settings.bDisableLookAtInput = true;
	Settings.bHidePlayer = false; // 确保不隐藏真实角色
	// 关键：播到最后一帧先“暂停”，不要自动 Stop。
	// 暂停时序列还没有 Restore 它改过的属性，我们才能读到“动画结尾”的角色 Transform。
	Settings.bPauseAtEnd = true;

	// 2. 创建播放器
	SequencePlayer = ULevelSequencePlayer::CreateLevelSequencePlayer(
		GetWorld(),
		UltimateSequence,
		Settings,
		SequenceActor // 这是一个 ALevelSequenceActor* 指针
	);

	if (!SequencePlayer || !SequenceActor)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	// ALevelSequenceActor 也是一个 Actor。由于你在编辑器里 K 的帧通常是基于 (0,0,0) 的相对坐标，
	// 那么你只需要把这个 Actor 的世界位置挪到玩家目前所在的脚下
	SequenceActor->SetActorTransform(Hero->GetActorTransform());

	// 3. 动态绑定角色到占位符
	SequenceActor->SetBindingByTag(FName("HeroPlaceholder"), TArray<AActor*>{ Hero });

	// 4. 监听结束并开始播放
	SequencePlayer->OnFinished.AddDynamic(this, &UGA_Ultimate::OnSequenceFinished);

	// 5. 物理模式保护：消除重力干扰，防止由于镜头旋转导致的位移偏差
	if (UCharacterMovementComponent* MoveComp = Hero->GetCharacterMovement())
	{
		SavedMovementMode = MoveComp->MovementMode;
		bMovementPausedByAbility = true;
		MoveComp->DisableMovement();
		MoveComp->StopMovementImmediately();
	}

	SequencePlayer->Play();
}

void UGA_Ultimate::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	AKaTiXiYa* Hero = ActorInfo ? Cast<AKaTiXiYa>(ActorInfo->AvatarActor.Get()) : nullptr;

	// 走到这里 SequencePlayer 还在，说明能力被外部打断了（正常播完的路径在 OnSequenceFinished 里已经收过尾）。
	// 打断也走同一套交还：先记下“打断瞬间屏幕上的画面”，再停序列，再按 CameraExitMode 把镜头交给玩家，
	// 否则镜头会从演出机位硬切回玩家相机。
	if (SequencePlayer)
	{
		FMinimalViewInfo InterruptedPOV;
		const bool bHasInterruptedPOV = CaptureCurrentViewPOV(InterruptedPOV);

		StopSequenceAndDestroyActor();

		if (bHasInterruptedPOV)
		{
			ApplyCameraExit(InterruptedPOV);
		}
	}
	else if (SequenceActor)
	{
		SequenceActor->Destroy();
		SequenceActor = nullptr;
	}

	// 被打断也要把移动模式还回去（以前这里漏了，角色会一直卡在 DisableMovement 后的 MOVE_None）
	RestoreHeroMovement();

	// 还原武器（变身形态下放大招时藏起来的）
	if (bHideWeaponDuringUltimate)
	{
		if (Hero)
		{
			Hero->SetWeaponHidden(false);
		}
		bHideWeaponDuringUltimate = false;
	}

	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

bool UGA_Ultimate::CaptureCurrentViewPOV(FMinimalViewInfo& OutPOV) const
{
	AKaTiXiYa* Hero = Cast<AKaTiXiYa>(GetAvatarActorFromActorInfo());
	APlayerController* PC = Hero ? Cast<APlayerController>(Hero->GetController()) : nullptr;
	APlayerCameraManager* CameraManager = PC ? PC->PlayerCameraManager : nullptr;
	if (!CameraManager)
	{
		return false;
	}

	// 相机缓存里就是上一帧实际渲染用的画面（演出镜头还是玩家镜头都成立）
	OutPOV = CameraManager->GetCameraCacheView();
	return true;
}

void UGA_Ultimate::ApplyCameraExit(const FMinimalViewInfo& FinalCinematicPOV)
{
	AKaTiXiYa* Hero = Cast<AKaTiXiYa>(GetAvatarActorFromActorInfo());
	APlayerController* PC = Hero ? Cast<APlayerController>(Hero->GetController()) : nullptr;
	APlayerCameraManager* CameraManager = PC ? PC->PlayerCameraManager : nullptr;
	if (!Hero || !PC || !CameraManager)
	{
		return;
	}

	USpringArmComponent* SpringArm = Hero->SpringArmComponent;

	// 支点先钉回角色身上的固定位置：大招动画期间可能被改过，继承机位要在正确的支点上算
	if (SpringArm)
	{
		SpringArm->SetRelativeLocation(RelativeLocation);
	}

	if (CameraExitMode == EUltimateCameraExitMode::InheritCinematicView)
	{
		// 继承演出最后一个镜头的视角方向（俯仰/偏航；滚转交给下面的短过渡收掉）
		const FRotator CinematicRotation = FinalCinematicPOV.Rotation;
		const FRotator InheritedRotation(CinematicRotation.Pitch, CinematicRotation.Yaw, 0.f);
		PC->SetControlRotation(InheritedRotation);

		if (SpringArm)
		{
			// 机位继承：玩家相机位置 = 支点 - 朝向 * ArmLength，
			// 取“支点→演出镜头”在镜头朝向上的投影作为臂长，就是演出镜头沿视线到支点的距离，
			// 于是弹簧臂落点和演出最后一帧机位一致（相机不在支点视线上时的横移由短过渡收掉）
			const FVector Forward = InheritedRotation.Vector();
			const FVector PivotLocation = SpringArm->GetComponentLocation();
			const float InheritedArmLength = FMath::Max(
				FVector::DotProduct(PivotLocation - FinalCinematicPOV.Location, Forward), 10.f);

			// 立刻同步，不等下一帧 SpringArm Tick，否则这一帧还停在演出机位/旧朝向
			SpringArm->SetWorldRotation(InheritedRotation);
			// 同步 TargetLength，避免角色 Tick 里的 FInterpTo 把臂长往回拉
			Hero->SetCameraArmLength(InheritedArmLength);
			SpringArm->TickComponent(0.f, LEVELTICK_All, nullptr);
		}
	}
	else
	{
		// 固定初始位置：不继承演出镜头，回到角色背后、初始臂长的默认第三人称机位
		const FRotator DefaultRotation(
			FMath::Clamp(ResetViewPitch, -80.f, 80.f), Hero->GetActorRotation().Yaw, 0.f);
		PC->SetControlRotation(DefaultRotation);

		if (SpringArm)
		{
			SpringArm->SetWorldRotation(DefaultRotation);
			Hero->SetCameraArmLength(FMath::Max(ResetViewArmLength, 10.f));
			SpringArm->TickComponent(0.f, LEVELTICK_All, nullptr);
		}
	}

	if (!CameraReturnModifier || CameraReturnModifier->GetOuter() != CameraManager)
	{
		// 相机管理器上只挂一个交还 Modifier，多次放大招时复用同一个实例，ModifierList 不会越加越长
		CameraReturnModifier = Cast<UUltimateCameraReturnModifier>(
			CameraManager->FindCameraModifierByClass(UUltimateCameraReturnModifier::StaticClass()));
		if (!CameraReturnModifier)
		{
			CameraReturnModifier = Cast<UUltimateCameraReturnModifier>(
				CameraManager->AddNewCameraModifier(UUltimateCameraReturnModifier::StaticClass()));
		}
	}

	// 残余差异（FOV / 滚转 / 横移）用很短的过渡收掉；目标每帧取已经继承好的玩家相机实时画面，
	// 不会再回到放大招前的老镜头位置
	if (CameraReturnModifier)
	{
		CameraReturnModifier->StartBlend(FinalCinematicPOV, CameraHandoffBlendTime);
	}
}

void UGA_Ultimate::StopSequenceAndDestroyActor()
{
	if (SequencePlayer)
	{
		SequencePlayer->OnFinished.RemoveDynamic(this, &UGA_Ultimate::OnSequenceFinished);
		// Stop 负责：还原被序列改过的属性 / 把 view target 还给玩家 / 退出 cinematic mode / 销毁临时相机
		SequencePlayer->Stop();
		SequencePlayer = nullptr;
	}
	if (SequenceActor)
	{
		SequenceActor->Destroy();
		SequenceActor = nullptr;
	}
}

void UGA_Ultimate::RestoreHeroMovement()
{
	if (!bMovementPausedByAbility)
	{
		return;
	}
	bMovementPausedByAbility = false;

	if (AKaTiXiYa* Hero = Cast<AKaTiXiYa>(GetAvatarActorFromActorInfo()))
	{
		if (UCharacterMovementComponent* MoveComp = Hero->GetCharacterMovement())
		{
			MoveComp->StopMovementImmediately();
			MoveComp->SetMovementMode(SavedMovementMode);
		}
	}
}

void UGA_Ultimate::OnSequenceFinished()
{
	
	if (UAbilitySystemComponent* ASC = GetAbilitySystemComponentFromActorInfo())
	{
		ASC->RemoveActiveEffectsWithGrantedTags(FGameplayTagContainer(RemoveTag));
	}
	
	AKaTiXiYa* Hero = Cast<AKaTiXiYa>(GetAvatarActorFromActorInfo());
	if (!Hero)
	{
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
		return;
	}

	// ---------- 1. 趁序列还停在最后一帧，先把“动画结尾的状态”抄下来 ----------
	// Sequencer 里每个 Section 默认是 When Finished = Restore State
	//（LevelSequence 的 DefaultCompletionMode 在 BaseEngine.ini 里就是 RestoreState），
	// 所以一旦 Stop，序列会把角色 Transform 还原成“播放前”的值。
	// 屏幕上最后一帧实际渲染的画面也要在 Stop 之前取：停完 view target 就回到玩家相机了。
	const FTransform FinalHeroTransform = Hero->GetActorTransform();

	FMinimalViewInfo LastCinematicPOV;
	const bool bHasLastCinematicPOV = CaptureCurrentViewPOV(LastCinematicPOV);

	// ---------- 2. 真正结束序列 ----------
	StopSequenceAndDestroyActor();

	// ---------- 3. 把角色放回“动画结尾”的位置 ----------
	Hero->SetActorTransform(FinalHeroTransform, false, nullptr, ETeleportType::TeleportPhysics);

	// 恢复移动（StopMovementImmediately + 还原大招前的移动模式）
	RestoreHeroMovement();

	// ---------- 4. 镜头交还 ----------
	// 不再“回到放大招前的位置”：玩家的弹簧臂相机直接继承演出最后一个镜头的朝向和机位
	// （CameraExitMode = InheritCinematicView，默认），或者按 ResetToDefaultView 回到固定的默认机位。
	// 之后用一个很短的 CameraModifier 过渡把残余差异（FOV / 滚转 / 横移）收掉，
	// 过渡期间玩家转视角 / 滚轮缩放都会实时生效，不会跳回旧镜头。
	if (bHasLastCinematicPOV)
	{
		ApplyCameraExit(LastCinematicPOV);
	}

	// ---------- 5. 变身效果 ----------
	if (UAbilitySystemComponent* AbilitySystemComponent = GetAbilitySystemComponentFromActorInfo())
	{
		if (UltimateEffect)
		{
			FGameplayEffectContextHandle ContextHandle = AbilitySystemComponent->MakeEffectContext();
			FGameplayEffectSpecHandle EffectSpecHandle = AbilitySystemComponent->MakeOutgoingSpec(UltimateEffect, 1.f, ContextHandle);
			if (EffectSpecHandle.IsValid())
			{
				AbilitySystemComponent->ApplyGameplayEffectSpecToSelf(*EffectSpecHandle.Data.Get());
			}
		}
	}

	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
}
