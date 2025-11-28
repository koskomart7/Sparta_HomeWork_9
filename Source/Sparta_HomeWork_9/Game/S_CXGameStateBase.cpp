// Fill out your copyright notice in the Description page of Project Settings.

#include "Kismet/GameplayStatics.h"
#include "Player/S_CXPlayerController.h"
#include "Game/S_CXGameStateBase.h"

void AS_CXGameStateBase::MulticastRPCBroadcastLoginMessage_Implementation(const FString& InNameString)
{
	//서버가 아닌 클라라면
	if (HasAuthority() == false)
	{
		// 0번은 LocalPlayer를 의미 | 여기서 PC는 LocalController를 의미
		APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), 0);
		if (IsValid(PC) == true)
		{
			AS_CXPlayerController* S_CXPC = Cast<AS_CXPlayerController>(PC);
			if (IsValid(S_CXPC) == true)
			{
				FString NotificationString = InNameString + TEXT(" has joined the game. ");
				S_CXPC->PrintChatMessageString(NotificationString);
			}
		}
	}
}
