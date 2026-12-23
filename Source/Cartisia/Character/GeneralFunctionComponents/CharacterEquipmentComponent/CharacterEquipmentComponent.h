// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CharacterEquipmentComponent.generated.h"

class AActor;
class USkeletalMeshComponent;

/**
 * 角色外观与挂载装备。
 * 负责生成/挂载武器 Actor、显隐武器 Actor 与角色自带武器网格、切换娃娃模型外观。
 * 不处理 GameplayTag 或 GAS 事件；由角色监听标签后调用 SetDollActive。
 */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class CARTISIA_API UCharacterEquipmentComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCharacterEquipmentComponent();

	// 绑定角色原有的骨骼网格组件；这些组件仍由角色创建并保留蓝图序列化配置。
	void SetupEquipment(USkeletalMeshComponent* InCharacterMesh,
		USkeletalMeshComponent* InWeaponMesh,
		USkeletalMeshComponent* InDollMesh);

	// 生成并挂载外观 Actor；已有挂载物会先销毁。
	void SpawnAttachmentActor(TSubclassOf<AActor> ActorClass, FName SocketName);

	// 变身/大招期间隐藏武器：生成的武器 Actor + 角色自带的武器网格。
	// 多次隐藏不会覆盖最初的可见性快照。
	void SetWeaponHidden(bool bInHidden);

	// true: 显示手中娃娃并隐藏武器手臂；false: 恢复武器手臂并隐藏娃娃。
	void SetDollActive(bool bInDollActive);

	AActor* GetAttachmentActor() const { return AttachmentActor; }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UPROPERTY(Transient)
	TObjectPtr<USkeletalMeshComponent> CharacterMesh;

	UPROPERTY(Transient)
	TObjectPtr<USkeletalMeshComponent> WeaponMeshComponent;

	UPROPERTY(Transient)
	TObjectPtr<USkeletalMeshComponent> DollMeshComponent;

	UPROPERTY(Transient)
	TObjectPtr<AActor> AttachmentActor;

	bool bWeaponHiddenCacheValid = false;
	bool bWeaponMeshVisibleCache = false;
};
