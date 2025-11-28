// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "S_CXGameModeBase.generated.h"


class AS_CXPlayerController;
/**
 * 
 */
UCLASS()
class SPARTA_HOMEWORK_9_API AS_CXGameModeBase : public AGameModeBase
{
	GENERATED_BODY()
	
public:

	virtual void BeginPlay() override;

	virtual void OnPostLogin(AController* NewPlayer)override;

	void PrintChatMessageString(AS_CXPlayerController* InChattingPlayerController, const FString& InChatMessageString);

	void IncreaseGuessCount(AS_CXPlayerController* InChattingPlayerController);

	void ResetGame();

	void JudgeGame(AS_CXPlayerController* InChattingPlayerController, int InStrikeCount);

	// 중복되지 않는 비밀 숫자 생성
	FString GenerateSecretNumber();

	bool IsGuessNumberString(const FString& InNumberString);

	// SecretNumber와 GuessNumber의 비슷한 정도를 판단
	FString JudgeResult(const FString& InSecretNumberString, const FString& InGuessNumberString);

	// ===== 도전 기능 1: 턴 타이머 관리 =====

	// 각 플레이어에게 주어지는 턴 시간 (초)
	UPROPERTY(EditDefaultsOnly, Category = "Turn Timer")
	float TurnDurationSeconds;

	// 현재 턴을 진행 중인 플레이어의 인덱스
	int32 CurrentTurnPlayerIndex;

	// 턴 타이머 핸들
	FTimerHandle TurnTimerHandle;

	// 턴 시작 함수
	void StartPlayerTurn(int32 PlayerIndex);

	// 턴 업데이트 함수 ( 매프레임 호출 )
	void UpdateTurnTimer();

	// 턴 종료 함수
	void EndPlayerTurn();

	// ===== 도전 기능 2: 숫자 야구 플레이 표시 =====

	// 플레이어가 숫자 야구를 했을 때 호출
	void MarkPlayerDidPlay(AS_CXPlayerController* InChattingPlayerController);

protected:
	FString SecretNumberString;

	// 참가자들 저장 - 참가자들의 정보는 OnPostLogin 함수에서 얻어온다
	TArray<TObjectPtr<AS_CXPlayerController>> AllPlayerControllers;
};
