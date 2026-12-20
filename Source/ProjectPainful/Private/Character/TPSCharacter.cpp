// Fill out your copyright notice in the Description page of Project Settings.


#include "Character/TPSCharacter.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Kismet/GameplayStatics.h"

// Sets default values
ATPSCharacter::ATPSCharacter()
{
 	// Set this character to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;

	// 1. TPS 조준 방식 설정 (카메라의 좌우 회전(Yaw)을 캐릭터가 즉시 따라감)
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = true;
	bUseControllerRotationRoll = false;

	// 이동 방향으로 캐릭터가 돌아보지 않도록 꺼둠 (Strafe 및 뒷걸음질 유지)
	GetCharacterMovement()->bOrientRotationToMovement = false;
	GetCharacterMovement()->RotationRate = FRotator(0.0f, 500.0f, 0.0f);

	// 2. 카메라 붐(SpringArm) 생성 및 오버더숄더 오프셋 설정
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 250.0f; // 카메라 거리
	CameraBoom->SocketOffset = FVector(0.0f, 55.0f, 65.0f); // 오른쪽 어깨 너머(Over-the-shoulder) 시점
	CameraBoom->bUsePawnControlRotation = true; // 컨트롤러 회전에 따라 암 회전

	// 3. 팔로우 카메라 생성
	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false; // 암이 회전하므로 카메라는 고정
}

// Called when the game starts or when spawned
void ATPSCharacter::BeginPlay()
{
	Super::BeginPlay();
	
	// 로컬 플레이어 컨트롤러에 Input Mapping Context 등록
	if (APlayerController* PlayerController = Cast<APlayerController>(Controller))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PlayerController->GetLocalPlayer()))
		{
			if (DefaultMappingContext)
			{
				Subsystem->AddMappingContext(DefaultMappingContext, 0);
			}
		}
	}
}

// Called every frame
void ATPSCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

// Called to bind functionality to input
void ATPSCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ATPSCharacter::Move);
		EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &ATPSCharacter::Look);
		// Slowmotion Action
		EnhancedInputComponent->BindAction(SlowAction, ETriggerEvent::Started, this, &ATPSCharacter::ToggleSlowMotion);

	}
}

void ATPSCharacter::Move(const FInputActionValue& Value)
{
	FVector2D MovementVector = Value.Get<FVector2D>();

	if (Controller != nullptr)
	{
		// 컨트롤러의 Yaw(수평 회전) 기준으로 전방/우측 벡터 계산
		const FRotator Rotation = Controller->GetControlRotation();
		const FRotator YawRotation(0, Rotation.Yaw, 0);

		const FVector ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);
		const FVector RightDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

		AddMovementInput(ForwardDirection, MovementVector.Y);
		AddMovementInput(RightDirection, MovementVector.X);
	}
}

void ATPSCharacter::Look(const FInputActionValue & Value)
{
	FVector2D LookAxisVector = Value.Get<FVector2D>();

	if (Controller != nullptr)
	{
		AddControllerYawInput(LookAxisVector.X);
		AddControllerPitchInput(LookAxisVector.Y);
	}
}

void ATPSCharacter::ToggleSlowMotion()
{
	if (bIsSlowMotionActive)
	{
		StopSlowMotion();
	}
	else
	{
		// if SlowMotion gauge is more than 10& activate it.
		if (CurrentSlowMotionGauge > 10.0f)
		{
			StartSlowMotion();
		}
	}
}

void ATPSCharacter::StartSlowMotion()
{
	bIsSlowMotionActive = true;

	// 1. Entire world time get slow
	UGameplayStatics::SetGlobalTimeDilation(GetWorld(), WorldTimeScale);

	// 2. Except Player character is only more faster
	CustomTimeDilation = PlayerTimeCompensation; // This code is for PlayerCharacter : Speed when every world is slower...
}

void ATPSCharacter::StopSlowMotion()
{
	bIsSlowMotionActive = false;

	// Back to the default Time
	UGameplayStatics::SetGlobalTimeDilation(GetWorld(), 1.0f);
	CustomTimeDilation = 1.0f;
}

float ATPSCharacter::GetCurrentCameraFOV() const
{
	return FollowCamera ? FollowCamera->FieldOfView : 0.0f;
}

void ATPSCharacter::UpdateSlowMotion(float DeltaTime)
{
	// Tick의 DeltaTime은 GlobalTimeDilation과 CustomTimeDilation이 모두 곱해진 값이므로,
	// 실제 현실 시간(Unscaled DeltaTime)을 구하려면 두 값을 나누어 주어야 함.
	float TotalDilation = UGameplayStatics::GetGlobalTimeDilation(GetWorld()) * CustomTimeDilation;
	float RealDeltaTime = (TotalDilation > 0.0f) ? (DeltaTime / TotalDilation) : DeltaTime;

	// WBP에서 읽을 수 있도록 멤버 변수에 저장
	LastRealDeltaTime = RealDeltaTime;

	if (bIsSlowMotionActive)
	{
		CurrentSlowMotionGauge -= SlowMotionDrainRate * RealDeltaTime;

		if (CurrentSlowMotionGauge <= 0.0f)
		{
			CurrentSlowMotionGauge = 0.0f;
			StopSlowMotion();
		}
	}
	else
	{
		if (CurrentSlowMotionGauge < MaxSlowMotionGauge)
		{
			CurrentSlowMotionGauge = FMath::Min(MaxSlowMotionGauge, CurrentSlowMotionGauge + SlowMotionRegenRate * RealDeltaTime);
		}
	}

	// 카메라 FOV(시야각) 부드러운 줌인/줌아웃 연출 (기본 90 -> 불릿 타임 75)
	if (FollowCamera)
	{
		float TargetFOV = bIsSlowMotionActive ? 75.0f : 90.0f;
		float NewFOV = FMath::FInterpTo(FollowCamera->FieldOfView, TargetFOV, RealDeltaTime, 10.0f);
		FollowCamera->SetFieldOfView(NewFOV);
	}
}

