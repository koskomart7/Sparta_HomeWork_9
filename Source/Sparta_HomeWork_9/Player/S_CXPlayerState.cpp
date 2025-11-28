// Fill out your copyright notice in the Description page of Project Settings.


#include "Player/S_CXPlayerState.h"
#include "Net/UnrealNetwork.h"
#include "Sparta_HomeWork_9.h"

AS_CXPlayerState::AS_CXPlayerState()
	: PlayerNameString(TEXT("None"))
	,	CurrentGuessCount(0)
	,	MaxGuessCount(3)
	,	RemainingTurnTime(0.f)
	,	bTurnActive(false)
	,	bDidPlayInthisTurn(false)
{
	bReplicates = true;
}

void AS_CXPlayerState::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ThisClass, PlayerNameString);
	// ReplicatedUsing을 사용하므로, 변경 시 OnRep_CurrentGuessCount 호출됨
	DOREPLIFETIME(ThisClass, CurrentGuessCount);
	DOREPLIFETIME(ThisClass, MaxGuessCount);

	// ===== 도전 기능 1: 턴 타이머 레플리케이션 =====
	DOREPLIFETIME(ThisClass, RemainingTurnTime);
	DOREPLIFETIME(ThisClass, bTurnActive);

	// ===== 도전 기능 2: 턴 내 플레이 여부 레플리케이션 =====
	DOREPLIFETIME(ThisClass, bDidPlayInthisTurn)
}

// 시도 횟수가 변경될 때 자동으로 호출되는 함수
void AS_CXPlayerState::OnRep_CurrentGuessCount()
{
	// 화면에 시도 횟수 동기화 상태 표시
	FString SyncMessage = FString::Printf(TEXT("[동기화] %s 의 시도 횟수: %d / %d"),
		*PlayerNameString, CurrentGuessCount, MaxGuessCount);

	if (IsValid(this))
	{
		SpartaChattingFunctionLibrary::MyPrintString(this, SyncMessage, 5.f, FColor::Yellow);
	}
}

FString AS_CXPlayerState::GetPlayerInfoString()
{
	FString PlayerInfoString = PlayerNameString + TEXT("(") + 
		FString::FromInt(CurrentGuessCount) + TEXT("/")
		+ FString::FromInt(MaxGuessCount) + TEXT(")");
	return PlayerInfoString;
}

void AS_CXPlayerState::OnRep_RemainingTurnTime()
{
	FString TimeMessage = FString::Printf(TEXT("[%s] 남은시간 : %.0f 초"), *PlayerNameString, RemainingTurnTime);
	if (IsValid(this))
	{
		SpartaChattingFunctionLibrary::MyPrintString(this, TimeMessage, 1.f, FColor::Cyan);
	}
}
