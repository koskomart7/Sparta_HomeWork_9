// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "S_CXPlayerController.generated.h"


class US_CXChatInput;
class UUserWidget;
/**
 * 
 */
UCLASS()
class SPARTA_HOMEWORK_9_API AS_CXPlayerController : public APlayerController
{
	GENERATED_BODY()
	
public:
	AS_CXPlayerController();

	virtual void BeginPlay() override;

	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;

	// 채팅 메세지 관리
	void SetChatMessageString(const FString& InChatMessageString);
	// 메세지 출력 
	void PrintChatMessageString(const FString& InChatMessageString);

	UFUNCTION(Client, Reliable)
	void ClientRPCPrintChatMessageString(const FString& InChatMessageString);
	UFUNCTION(Server, Reliable)
	void ServerRPCPrintChatMessageString(const FString& InChatMessageString);

	// ===== 도전 기능 1: 타이머 UI 위젯 =====

	// 남은 시간을 표시하는 위젯 클래스
	UPROPERTY(EditDefaultsOnly, Category = "Timer UI")
	TSubclassOf<UUserWidget> RemainingTimeWidgetClass;

	// 남은 시간 위젯 인스턴스
	UPROPERTY()
	TObjectPtr<UUserWidget> RemainingTimeWidgetInstance;

protected:
	UPROPERTY(EditDefaultsOnly)
	TSubclassOf<US_CXChatInput> ChatInputWidgetClass;

	UPROPERTY()
	TObjectPtr<US_CXChatInput> ChatInputWidgetInstance;

	FString ChatMessageString;

	UPROPERTY(EditDefaultsOnly)
	TSubclassOf<UUserWidget> NotificationTextWidgetClass;
	UPROPERTY()
	TObjectPtr<UUserWidget> NotificationTextWidgetInstance;

public:
	UPROPERTY(Replicated, BlueprintReadOnly)
	FText NotificationText;

};
