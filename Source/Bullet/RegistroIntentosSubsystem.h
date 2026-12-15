#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "RegistroIntentosSubsystem.generated.h"

UCLASS()
class BULLET_API URegistroIntentosSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	int32 SumarIntento(const FString& Nivel);
	int32 GetIntentos(const FString& Nivel) const;
	void ReiniciarIntentos(const FString& Nivel);

private:
	TMap<FString, int32> IntentosPorNivel;
};
