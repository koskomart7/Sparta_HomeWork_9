// Fill out your copyright notice in the Description page of Project Settings.


#include "Game/S_CXGameModeBase.h"
#include "S_CXGameStateBase.h"
#include "Player/S_CXPlayerController.h"
#include "EngineUtils.h"
#include "Player/S_CXPlayerState.h"
#include "Sparta_HomeWork_9.h"
#include "TimerManager.h"
#include "Engine/World.h"

void AS_CXGameModeBase::BeginPlay()
{
	Super::BeginPlay();

	// 게임 시작 시 한 번만 난수 생성기 초기화
	FMath::RandInit(FDateTime::Now().GetTicks());

	SecretNumberString = GenerateSecretNumber();
	UE_LOG(LogTemp, Error, TEXT("%s"), *SecretNumberString);

	// ===== 도전 기능 1: 게임 시작 시 첫 번째 플레이어 턴 시작 =====
	TurnDurationSeconds = 30.0f;	// 각 플레이어에게 30초씩 부여

	CurrentTurnPlayerIndex = 0;
	// 첫 번째 플레이어 턴 시작 (모든 플레이어가 로그인한 후 시작되어야 함)

	// 일단 BeginPlay에서 시작하고, 모든 플레이어가 로그인하면 수동으로 시작
}

void AS_CXGameModeBase::OnPostLogin(AController* NewPlayer)
{
	Super::OnPostLogin(NewPlayer);

	//// 두번째 접속한 클라부터 로직 발동
	//AS_CXGameStateBase* S_CXGameStateBase = GetGameState<AS_CXGameStateBase>();
	//if (IsValid(S_CXGameStateBase) == true)
	//{
	//	S_CXGameStateBase->MulticastRPCBroadcastLoginMessage(TEXT("XXXXXXX"));
	//}

	AS_CXPlayerController* S_CXPlayerController = Cast<AS_CXPlayerController>(NewPlayer);
	if (IsValid(S_CXPlayerController) == true)
	{
		S_CXPlayerController->NotificationText = FText::FromString(TEXT(" 게임 서버에 연결되었습니다. "));
		AllPlayerControllers.Add(S_CXPlayerController);

		AS_CXPlayerState* S_CXPS = S_CXPlayerController->GetPlayerState<AS_CXPlayerState>();
		if (IsValid(S_CXPS) == true)
		{
			// S_CXPS 개체는 서버에 존재 -> 서버의 객체의 특정 속성을 변경하고 있기에 레플리케이션된다
			S_CXPS->PlayerNameString = TEXT("Player") + FString::FromInt(AllPlayerControllers.Num());
			S_CXPS->CurrentGuessCount = 0;  // BUG FIX 2: 초기값 명시적 설정
			S_CXPS->MaxGuessCount = 3;

			// ===== 도전 기능 1: 초기화 =====
			S_CXPS->RemainingTurnTime = 0.0f;
			S_CXPS->bTurnActive = false;

			// ===== 도전 기능 2: 초기화 =====
			S_CXPS->bDidPlayInthisTurn = false;
		}

		AS_CXGameStateBase* S_CXGameStateBase = GetGameState<AS_CXGameStateBase>();
		if (IsValid(S_CXGameStateBase) == true)
		{
			S_CXGameStateBase->MulticastRPCBroadcastLoginMessage(S_CXPS->PlayerNameString);
		}

		// ===== 도전 기능 1: 모든 플레이어가 로그인했으면 게임 시작 =====
		if (AllPlayerControllers.Num() >= 2)
		{
			StartPlayerTurn(0);
		}
	}
}

// 클라에서 ServerRPC를 이용해서 해당 함수를 호출  
void AS_CXGameModeBase::PrintChatMessageString(AS_CXPlayerController* InChattingPlayerController, const FString& InChatMessageString)
{
	// 게임 목적의 메세지라면 조건 검증
	// 메세지 파싱 
	int Index = InChatMessageString.Len() - 3;
	FString GuessNumberString = InChatMessageString.RightChop(Index);	// Index 위치부터 끝까지 잘라냄
	// 숫자 검증
	if (IsGuessNumberString(GuessNumberString) == true)
	{
		// ===== 도전 기능 1: 플레이어의 턴이 종료되었으면 게임 불가 =====
		AS_CXPlayerState* S_CXPS = InChattingPlayerController->GetPlayerState<AS_CXPlayerState>();
		if (!IsValid(S_CXPS))
			return;

		if (S_CXPS->bTurnActive == false)
		{
			// 이 플레이어의 턴이 아니거나 시간이 종료됨 -> 각 클라에 메세지 전송
			FString ErrorMessage = TEXT("[ 게임불가 ]") + S_CXPS->PlayerNameString + TEXT(" 의 턴이 아니거나 시간이 종료됨");
			for (TActorIterator<AS_CXPlayerController> It(GetWorld()); It; ++It)
			{
				AS_CXPlayerController* S_CXPlayerController = *It;
				if (IsValid(S_CXPlayerController) == true)
				{
					S_CXPlayerController->ClientRPCPrintChatMessageString(ErrorMessage);
				}
			}
			return;
		}

		// ===== 도전 기능 2: 플레이어가 숫자 야구를 했다고 표시 =====
		MarkPlayerDidPlay(InChattingPlayerController);
		
		// 판정
		FString JudgeResultString = JudgeResult(SecretNumberString, GuessNumberString);

		// 증가 전 상태 저장
		FString BeforeInfo = S_CXPS->GetPlayerInfoString();

		// 시도횟수 증가 (중요: 이 함수에서 CurrentGuessCount가 증가됨)
		IncreaseGuessCount(InChattingPlayerController);

		//  증가 후 상태 = 정확한 현재 상태
		FString AfterInfo = S_CXPS->GetPlayerInfoString();
		UE_LOG(LogTemp, Warning, TEXT("[GameMode] 전: %s → 후: %s"), *BeforeInfo, *AfterInfo);

		// 모든 플레이어에게 정확한 정보와 함께 브로드캐스트
		// 특정 타입 T의 모든 액터를 순회 ( TActorIterator )
		for (TActorIterator<AS_CXPlayerController> It(GetWorld()); It; ++It)
		{
			AS_CXPlayerController* S_CXPlayerController = *It;	// *It -> 1. 포인터 주소얻기 / 2. 값에 접근
			if (IsValid(S_CXPlayerController) == true)
			{
				//// 채팅 메세지와 결과를 결합하여 Client RPC 호출 -> 각 클라에게 메세지를 전송 
				//FString CombinedMessageString = InChatMessageString + TEXT(" -> ") + JudgeResultString;
				//S_CXPlayerController->ClientRPCPrintChatMessageString(CombinedMessageString);

				 // 증가 후 상태 + 입력값 + 판정 결과
				FString FinalMessage = AfterInfo + TEXT(" : ") + GuessNumberString + TEXT(" -> ") + JudgeResultString;
				S_CXPlayerController->ClientRPCPrintChatMessageString(FinalMessage);

				int32 StrikeCount = FCString::Atoi(*JudgeResultString.Left(1));
				JudgeGame(InChattingPlayerController, StrikeCount);
			}
		}
	}
	else
	{
		// 게임 목적의 메세지가 아니라면 메세지 그대로 출력 
		for (TActorIterator<AS_CXPlayerController> It(GetWorld()); It; ++It)
		{
			AS_CXPlayerController* S_CXPlayerController = *It;
			if (IsValid(S_CXPlayerController) == true)
			{
				S_CXPlayerController->ClientRPCPrintChatMessageString(InChatMessageString);
			}
		}
	}
}

void AS_CXGameModeBase::IncreaseGuessCount(AS_CXPlayerController* InChattingPlayerController)
{
	AS_CXPlayerState* S_CXPS = InChattingPlayerController->GetPlayerState<AS_CXPlayerState>();
	if (IsValid(S_CXPS) == true)
	{
		S_CXPS->CurrentGuessCount++;

		//  BUG FIX 2: 시도 횟수 증가 후 명시적 로그 출력
		UE_LOG(LogTemp, Warning, TEXT("%s 의 현재 시도 횟수: %d/%d"),
			*S_CXPS->PlayerNameString, S_CXPS->CurrentGuessCount, S_CXPS->MaxGuessCount);

	}
}

void AS_CXGameModeBase::ResetGame()
{
	SecretNumberString = GenerateSecretNumber();
	UE_LOG(LogTemp, Error, TEXT("리셋후 새로운 비밀 숫자 : %s"), *SecretNumberString);

	for (const auto& S_CXPlayerController : AllPlayerControllers)
	{
		AS_CXPlayerState* S_CXPS = S_CXPlayerController->GetPlayerState<AS_CXPlayerState>();
		if (IsValid(S_CXPS) == true)
		{
			S_CXPS->CurrentGuessCount = 0;

			// ===== 도전 기능 2: 게임 리셋 시 플레이 여부 초기화 =====
			S_CXPS->bDidPlayInthisTurn = false;
		}
	}
	// 첫 번째 플레이어부터 다시시작
	StartPlayerTurn(0);
}

void AS_CXGameModeBase::JudgeGame(AS_CXPlayerController* InChattingPlayerController, int InStrikeCount)
{
	if (3 == InStrikeCount)
	{
		AS_CXPlayerState* S_CXPS = InChattingPlayerController->GetPlayerState<AS_CXPlayerState>();
		for (const auto& S_CXPlayerController : AllPlayerControllers)
		{
			if (IsValid(S_CXPS) == true)
			{
				FString CombinedMessageString = S_CXPS->PlayerNameString + TEXT(" 가 게임의 승자! ");
				S_CXPlayerController->NotificationText = FText::FromString(CombinedMessageString);

				// ===== 도전 기능 1: 게임 리셋 전 타이머 정리 =====
				GetWorldTimerManager().ClearTimer(TurnTimerHandle);

				ResetGame();
			}
		}
	}
	else
	{
		// 무승무 로직
		bool bIsDraw = true;
		for (const auto& S_CXPlayerController : AllPlayerControllers)
		{
			AS_CXPlayerState* S_CXPS = S_CXPlayerController->GetPlayerState<AS_CXPlayerState>();
			if (IsValid(S_CXPS) == true)
			{
				if (S_CXPS->CurrentGuessCount < S_CXPS->MaxGuessCount)
				{
					bIsDraw = false;
					break;
				}
			}
		}

		if (true == bIsDraw)
		{
			for (const auto& S_CXPlayerController : AllPlayerControllers)
			{
				S_CXPlayerController->NotificationText = FText::FromString(TEXT(" 무승부... "));

				// ===== 도전 기능 1: 게임 리셋 전 타이머 정리 =====
				GetWorldTimerManager().ClearTimer(TurnTimerHandle);
				
				ResetGame();
			}
		}
	}
}

FString AS_CXGameModeBase::GenerateSecretNumber()
{
	// 배열 초기화
	TArray<int32> Numbers;
	for (int32 i = 1; i <= 9; ++i)
	{
		Numbers.Add(i);
	}

	// 난수 생성기 초기화
	// FMath::RandInit(FDateTime::Now().GetTicks());
	Numbers = Numbers.FilterByPredicate([](int32 Num) { return Num > 0; }); //FilterByPredicate : 조건을 만족하는 요소만 남기는 함수

	// 반복문으로 3개 숫자 선택
	FString Result;
	for (int32 i = 0; i < 3; ++i)
	{
		int32 Index = FMath::RandRange(0, Numbers.Num() - 1);	// Numbers.Num() = 배열의 크기
		Result.Append(FString::FromInt(Numbers[Index]));	// 문자열 뒤에 추가	/ 정수를 FString으로 변환
		Numbers.RemoveAt(Index);	// 사용한 요소 삭제 (중복방지)
	}

	return Result;
}

bool AS_CXGameModeBase::IsGuessNumberString(const FString& InNumberString)
{
	bool bCanPlay = false;

	do {
		// 길이 확인 
		if (InNumberString.Len() != 3)\
		{
			break;
		}
		// 숫자 여부 + '0' 제외
		bool bIsUnique = true;
		TSet<TCHAR> UniqueDigits;	// Set 자료구조로 중복 자동제거 , 숫자를 하나씩 Set에 추가하면서 고유성 확인, 최종적으로 UniqueDigits의 크기 확인 
		for (TCHAR C : InNumberString)
		{
			// FChar::IsDigit(C)-> 숫자 인가? 숫자가 아니고 || 0 포함이면 bIsUnique 거짓, 종료
			if (FChar::IsDigit(C) == false || C == '0')		
			{
				bIsUnique = false;
				break;
			}
			UniqueDigits.Add(C);
		}
		if (bIsUnique == false)
		{
			break;
		}

		bCanPlay = true;

	} while (false);	// 조기 탈출 제공, 조건 위반시 break로 루프 탈출

	return bCanPlay;
}


FString AS_CXGameModeBase::JudgeResult(const FString& InSecretNumberString, const FString& InGuessNumberString)
{
	// 변수 초기화
	int32 StrikeCount = 0;
	int32 BallCount = 0;
	
	// 1. 스트라이크 계산 ( 자리와 숫자가 같은 경우 )
	// 위치별 비교 루프 
	for (int32 i = 0; i < 3; ++i)
	{
		// 입력숫자와 비밀숫자가 같으면 StrikeCount 추가 
		if (InSecretNumberString[i] == InGuessNumberString[i])
		{
			StrikeCount++;
		}
		else
		{
			// 2. 볼 계산 ( 숫자는 같지만 자리가 다른 경우 )
			// 입력숫자의 0~2 인덱스별 숫자를 비밀숫자에 포함 되어있는지 비교 - true면 BallCount 추가  
			FString PlayerGuessChar = FString::Printf(TEXT("%c"), InGuessNumberString[i]);	// 단일 문자를 FString으로 변환
			if (InSecretNumberString.Contains(PlayerGuessChar))
			{
				BallCount++;
			}
		}
	}
	
	if (StrikeCount == 0 && BallCount == 0)
	{
		return TEXT("OUT");
	}

	return FString::Printf(TEXT("%dS%dB"), StrikeCount, BallCount);
}

// ===== 도전 기능 1: 턴 타이머 함수 구현 =====
void AS_CXGameModeBase::StartPlayerTurn(int32 PlayerIndex)
{
	if (PlayerIndex < 0 || PlayerIndex >= AllPlayerControllers.Num()) 
		return;

	CurrentTurnPlayerIndex = PlayerIndex;

	AS_CXPlayerController* CurrentPlayer = AllPlayerControllers[PlayerIndex];
	AS_CXPlayerState* CurrentPlayerState = CurrentPlayer->GetPlayerState<AS_CXPlayerState>();

	if (IsValid(CurrentPlayerState))
	{
		// 턴 활성화
		CurrentPlayerState->bTurnActive = true;
		CurrentPlayerState->RemainingTurnTime = TurnDurationSeconds;
		CurrentPlayerState->bDidPlayInthisTurn = false;	// 도전기능 2 추가
		
		// ===== 추가 기능 1: 모든 플레이어에게 차례 알림 =====
		FString TurnStartMessage = FString::Printf(TEXT("[ 턴 시작 ] %s의 턴입니다! (%.0f 초)"),
			*CurrentPlayerState->PlayerNameString, TurnDurationSeconds);
		SpartaChattingFunctionLibrary::MyPrintString(CurrentPlayer, TurnStartMessage, 3.f, FColor::Green);
		
		for (const auto& PC : AllPlayerControllers)
		{
			PC->ClientRPCPrintChatMessageString(TurnStartMessage);
		}

		// 타이머 설정 (0.1초 마다 UpdateTurnTimer 호출)
		GetWorldTimerManager().SetTimer(
			TurnTimerHandle,
			this,
			&AS_CXGameModeBase::UpdateTurnTimer,
			0.1f,
			true
		);
	}
}

void AS_CXGameModeBase::UpdateTurnTimer()
{
	if (CurrentTurnPlayerIndex < 0 || CurrentTurnPlayerIndex >= AllPlayerControllers.Num())
		return;

	AS_CXPlayerController* CurrentPlayer = AllPlayerControllers[CurrentTurnPlayerIndex];
	AS_CXPlayerState* CurrentPlayerState = CurrentPlayer->GetPlayerState<AS_CXPlayerState>();

	if (!IsValid(CurrentPlayerState))
		return;

	// 남은 시간 감소
	CurrentPlayerState->RemainingTurnTime -= 0.1f;

	// 시간이 종료되었는가?
	if (CurrentPlayerState->RemainingTurnTime <= 0.0f)
	{
		CurrentPlayerState->RemainingTurnTime = 0.0f;
		CurrentPlayerState->bTurnActive = false;

		// 타이머 종료
		GetWorldTimerManager().ClearTimer(TurnTimerHandle);

		// ===== 도전 기능 2: 턴 내에 숫자 야구를 하지 않으면 기회 소진 =====
		if (CurrentPlayerState->bDidPlayInthisTurn == false)
		{
			// 기회 소진
			IncreaseGuessCount(CurrentPlayer);

			FString NoPlayMessage = FString::Printf(TEXT("[ 기회소진 ] %s 가 턴 내에 숫자 야구를 하지 않았습니다 (시도횟수 +1)"),
				*CurrentPlayerState->PlayerNameString);

			for (TActorIterator<AS_CXPlayerController> It(GetWorld()); It; ++It)
			{
				AS_CXPlayerController* PlayerCtrl = *It;
				if (IsValid(PlayerCtrl))
				{
					PlayerCtrl->ClientRPCPrintChatMessageString(NoPlayMessage);
				}
			}

			// 무승부 체크
			bool bIsDraw = true;
			for (const auto& PC : AllPlayerControllers)
			{
				AS_CXPlayerState* S_CXPS = PC->GetPlayerState<AS_CXPlayerState>();
				if (IsValid(S_CXPS) && S_CXPS->CurrentGuessCount < S_CXPS->MaxGuessCount)
				{
					bIsDraw = false;
					break;
				}
			}

			if (bIsDraw)
			{
				for (const auto& PC : AllPlayerControllers)
				{
					PC->NotificationText = FText::FromString(TEXT(" 무승부... "));
				}
				// ===== 도전 기능 1: 게임 리셋 전 타이머 정리 =====
				GetWorldTimerManager().ClearTimer(TurnTimerHandle);

				ResetGame();
				return;
			}
		}

		// 다음 플레이어로 턴 변경
		int32 NextPlayerIndex = (CurrentTurnPlayerIndex + 1) % AllPlayerControllers.Num();
		StartPlayerTurn(NextPlayerIndex);
	}
}

void AS_CXGameModeBase::EndPlayerTurn()
{
	if (CurrentTurnPlayerIndex < 0 || CurrentTurnPlayerIndex >= AllPlayerControllers.Num())
		return;
	AS_CXPlayerController* CurrentPlayer = AllPlayerControllers[CurrentTurnPlayerIndex];
	AS_CXPlayerState* CurrentPlayerState = CurrentPlayer->GetPlayerState<AS_CXPlayerState>();
	
	if (!IsValid(CurrentPlayerState))
		return;

	CurrentPlayerState->bTurnActive = false;
	CurrentPlayerState->RemainingTurnTime = 0.0f;

	// 타이머 종료
	GetWorldTimerManager().ClearTimer(TurnTimerHandle);

	// 다음 플레이어로 턴 변경
	// 다음 플레이어로 턴 변경
	int32 NextPlayerIndex = (CurrentTurnPlayerIndex + 1) % AllPlayerControllers.Num();
	StartPlayerTurn(NextPlayerIndex);
}

// ===== 도전 기능 2: 플레이어가 숫자 야구를 했다고 표시 =====
void AS_CXGameModeBase::MarkPlayerDidPlay(AS_CXPlayerController* InChattingPlayerController)
{
	AS_CXPlayerState* S_CXPS = InChattingPlayerController->GetPlayerState<AS_CXPlayerState>();
	if (IsValid(S_CXPS))
	{
		S_CXPS->bDidPlayInthisTurn = true;

		// to do 
		// 표시 로직을 추후에 필요시 구현
	}
}
