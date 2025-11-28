// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "S_CXPlayerState.generated.h"

/**
 * 
 */
UCLASS()
class SPARTA_HOMEWORK_9_API AS_CXPlayerState : public APlayerState
{
	GENERATED_BODY()
	
public:
	AS_CXPlayerState();

	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;

	// 플레이어 이름
	UPROPERTY(Replicated)
	FString PlayerNameString; 

	// 현재 시도 횟수
	UPROPERTY(ReplicatedUsing = OnRep_CurrentGuessCount)
	int32 CurrentGuessCount;

	UPROPERTY(Replicated)
	int32 MaxGuessCount;

	// 시도 횟수 변경시 호출되는 콜백 함수
	UFUNCTION()
	void OnRep_CurrentGuessCount();

	// 플레이어 정보 문자열 반환
	FString GetPlayerInfoString();

	// ===== 도전 기능 1: 턴 타이머 관련 =====
	
	// 현재 턴의 남은 시간 (초)
	UPROPERTY(BlueprintReadOnly ,ReplicatedUsing = OnRep_RemainingTurnTime)
	float RemainingTurnTime;

	// 남은 시간 변경 시 호출되는 콜백함수
	UFUNCTION()
	void OnRep_RemainingTurnTime();

	// 현재 플레이어가 턴 중인지 여부
	UPROPERTY(Replicated)
	bool bTurnActive;

	// ===== 도전 기능 2: 턴 내 숫자 야구 플레이 여부 =====

	// 이 턴에 숫자 야구를 했는지 여부
	UPROPERTY(Replicated)
	bool bDidPlayInthisTurn;

};

