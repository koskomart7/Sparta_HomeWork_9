// Fill out your copyright notice in the Description page of Project Settings.


#include "Player/S_CXPawn.h"
#include "Sparta_HomeWork_9.h"


// Called when the game starts or when spawned
void AS_CXPawn::BeginPlay()
{
	Super::BeginPlay();
	
	FString NetRoleString = SpartaChattingFunctionLibrary::GetRoleString(this);
	FString CombinedString = FString::Printf(TEXT("S_CXPawn::BeginPlay() %s [%s]"),
		*SpartaChattingFunctionLibrary::GetNetModeString(this), *NetRoleString);
	SpartaChattingFunctionLibrary::MyPrintString(this, CombinedString, 10.f);
}

void AS_CXPawn::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);

	// controller에 의해 빙의 되는 시점에 AutonomousProxy로 변환되며 OwnerShip으로 형성
	FString NetRoleString = SpartaChattingFunctionLibrary::GetRoleString(this);
	FString CombinedString = FString::Printf(TEXT("S_CXPawn::PossessedBy() %s [%s]"),
		*SpartaChattingFunctionLibrary::GetNetModeString(this), *NetRoleString);
	SpartaChattingFunctionLibrary::MyPrintString(this, CombinedString, 10.f);
}




