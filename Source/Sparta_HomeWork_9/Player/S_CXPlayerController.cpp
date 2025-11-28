// Fill out your copyright notice in the Description page of Project Settings.


#include "Player/S_CXPlayerController.h"
#include "UI/S_CXChatInput.h"
#include <Kismet/KismetSystemLibrary.h>
#include "EngineUtils.h"
#include <Kismet/GameplayStatics.h>
#include "Game/S_CXGameModeBase.h"
#include "S_CXPlayerState.h"
#include "Net/UnrealNetwork.h"
#include "Sparta_HomeWork_9.h"
#include "TimerManager.h"
#include "Engine/World.h"



AS_CXPlayerController::AS_CXPlayerController()
{
	bReplicates = true;
}

void AS_CXPlayerController::BeginPlay()
{
	Super::BeginPlay();

	if (IsLocalController() == false)
	{
		return;
	}
	// Owing Client 일때만 로직 수행 
	FInputModeUIOnly InputModeUIOnly;
	SetInputMode(InputModeUIOnly);

	if (IsValid(ChatInputWidgetClass) == true)
	{
		ChatInputWidgetInstance = CreateWidget<US_CXChatInput>(this, ChatInputWidgetClass);
		if (IsValid(ChatInputWidgetInstance) == true)
		{
			ChatInputWidgetInstance->AddToViewport();
		}
	}

	if (IsValid(NotificationTextWidgetClass) == true)
	{
		NotificationTextWidgetInstance = CreateWidget<UUserWidget>(this, NotificationTextWidgetClass);
		if (IsValid(NotificationTextWidgetInstance) == true)
		{
			NotificationTextWidgetInstance->AddToViewport();
		}
	}

	// ===== 도전 기능 1: 타이머 위젯 생성 =====
	if (IsValid(RemainingTimeWidgetClass) == true)
	{
		RemainingTimeWidgetInstance = CreateWidget(this, RemainingTimeWidgetClass);
		if (IsValid(RemainingTimeWidgetInstance) == true)
		{
			RemainingTimeWidgetInstance->AddToViewport();
		}
	}
}

void AS_CXPlayerController::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	
	DOREPLIFETIME(ThisClass, NotificationText);
}

void AS_CXPlayerController::SetChatMessageString(const FString& InChatMessageString)
{
	ChatMessageString = InChatMessageString;

	if (IsLocalController() == true)
	{
		//ServerRPCPrintChatMessageString(InChatMessageString);

		AS_CXPlayerState* S_CXPS = GetPlayerState<AS_CXPlayerState>();
		if (IsValid(S_CXPS) == true)
		{
			// 클라이언트 시점에서 입력 직전 상태 화면에 표시
			FString ClientInfo = S_CXPS->GetPlayerInfoString();
			FString ClientMessage = ClientInfo + TEXT(" : ") + InChatMessageString;
			
			//  클라이언트에서 즉시 화면에 표시 (임시 표시)
			SpartaChattingFunctionLibrary::MyPrintString(this, TEXT("[입력] ") + ClientMessage, 3.f, FColor::Cyan);
			
			//FString CombinedMessageString = S_CXPS->PlayerNameString + TEXT(" : ") + InChatMessageString;
			//FString CombinedMessageString = S_CXPS->GetPlayerInfoString() + TEXT(" : ") + InChatMessageString;
			// ↑ 이 순간 CurrentGuessCount가 제대로 업데이트되어 있는가?

			 // 서버로 전송 (서버에서 판정 후 정확한 결과 반환)
			ServerRPCPrintChatMessageString(ClientMessage);
		}
	}
}

void AS_CXPlayerController::PrintChatMessageString(const FString& InChatMessageString)
{
	//UKismetSystemLibrary::PrintString(this, ChatMessageString, true, true, FLinearColor::Red, 5.0f);

	//FString NetModeString = SpartaChattingFunctionLibrary::GetNetModeString(this);
	//FString CombinedMessageString = FString::Printf(TEXT("%s: %s"), *NetModeString, *InChatMessageString);
	//SpartaChattingFunctionLibrary::MyPrintString(this, CombinedMessageString, 10.f);
	//// 문제 상황이 생기면, 위와 같은 로깅 함수로 다양한 변수의 값들과 함수이름을 확인해서 
	//	// 문제의 원인을 적극적으로 찾아보세요!

	SpartaChattingFunctionLibrary::MyPrintString(this, InChatMessageString, 10.f, FColor::Green);
}

void AS_CXPlayerController::ServerRPCPrintChatMessageString_Implementation(const FString& InChatMessageString)
{
	// #include "EngineUtils.h" 에 TActorIterator가 존재 
	//S_CXGameModeBase에서 해당 코드 기능을 수행
	/*for (TActorIterator<AS_CXPlayerController> It(GetWorld()); It; ++It)
	{
		AS_CXPlayerController* S_CXPlayerController = *It;
		if (IsValid(S_CXPlayerController) == true)
		{
			S_CXPlayerController->ClientRPCPrintChatMessageString(InChatMessageString);
		}
	}*/

	AGameModeBase* GM = UGameplayStatics::GetGameMode(this);
	if (IsValid(GM) == true)
	{
		AS_CXGameModeBase* S_CXGM = Cast<AS_CXGameModeBase>(GM);
		if (IsValid(S_CXGM) == true)
		{
			S_CXGM->PrintChatMessageString(this, InChatMessageString);
		}
	}
}


void AS_CXPlayerController::ClientRPCPrintChatMessageString_Implementation(const FString& InChatMessageString)
{
	// 핵심: 서버에서 처리된 정확한 정보를 화면에 표시
	// 이 시점에서 InChatMessageString에는 이미 증가된 시도 횟수가 포함됨

	PrintChatMessageString(InChatMessageString);

}
