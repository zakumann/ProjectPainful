// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "TPSCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UInputMappingContext;
class UInputAction;
struct FInputActionValue;

UCLASS()
class PROJECTPAINFUL_API ATPSCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	// Sets default values for this character's properties
	ATPSCharacter();

	// Called every frame
	virtual void Tick(float DeltaTime) override;

	// Called to bind functionality to input
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

	/** WBP_TestHUD에서 호출할 디버그 정보 조회 함수 */
	UFUNCTION(BlueprintPure, Category = "SlowMotion|Debug")
	float GetCurrentCameraFOV() const;

	UFUNCTION(BlueprintPure, Category = "SlowMotion|Debug")
	float GetRealDeltaTime() const { return LastRealDeltaTime; }

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

	/** 카메라 붐 (캐릭터 뒤쪽 거리 및 충돌 처리) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<USpringArmComponent> CameraBoom;

	/** 팔로우 카메라 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<UCameraComponent> FollowCamera;

	/** 입력 매핑 컨텍스트 (IMC) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputMappingContext> DefaultMappingContext;

	/** 이동 입력 액션 (IA_Move - Axis2D) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> MoveAction;

	/** 시점 회전 입력 액션 (IA_Look - Axis2D) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> LookAction;
	// SlowMotion Action
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> SlowAction;

	/** 이동 처리 함수 */
	void Move(const FInputActionValue& Value);

	/** 시점 회전 처리 함수 */
	void Look(const FInputActionValue& Value);

	/** 슬로우 모션 관련 설정 및 상태 */
	UPROPERTY(BlueprintReadOnly, Category = "SlowMotion")
	bool bIsSlowMotionActive = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SlowMotion")
	float MaxSlowMotionGauge = 100.0f;

	UPROPERTY(BlueprintReadOnly, Category = "SlowMotion")
	float CurrentSlowMotionGauge = 100.0f;

	/** 초당 게이지 소모량 (현실 시간 기준) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SlowMotion")
	float SlowMotionDrainRate = 20.0f;

	/** 초당 게이지 자동 회복량 (현실 시간 기준) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SlowMotion")
	float SlowMotionRegenRate = 10.0f;

	/** 월드 시간 배율 (0.25 = 25% 속도) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SlowMotion", meta = (ClampMin = "0.05", ClampMax = "1.0"))
	float WorldTimeScale = 0.25f;

	/** 플레이어 개별 시간 보정치 (WorldTimeScale * PlayerTimeCompensation = 실제 플레이어 체감 속도) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SlowMotion")
	float PlayerTimeCompensation = 2.5f;

	/** 슬로우모션 중 마우스 에임 감도 배율 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SlowMotion")
	float SlowMotionLookMultiplier = 2.0f;

	/** 슬로우모션 토글 및 제어 함수 */
	void ToggleSlowMotion ();
	void StartSlowMotion();
	void StopSlowMotion();
	void UpdateSlowMotion(float DeltaTime);

private:
	/** Tick에서 계산된 RealDeltaTime 저장용 */
	float LastRealDeltaTime = 0.0f;
};
