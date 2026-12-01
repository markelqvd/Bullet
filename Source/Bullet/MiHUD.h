#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "MiHUD.generated.h"

UCLASS()
class BULLET_API AMiHUD : public AHUD
{
	GENERATED_BODY()

public:
	bool bEstaApuntando = false;
	bool bModoRedireccion = false;
	float TiempoRestanteNorm = 1.0f;

	virtual void DrawHUD() override;
};