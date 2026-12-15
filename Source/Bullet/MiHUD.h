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

private:
	void DibujarTexto(const FString& Texto, float X, float Y, const FLinearColor& Color,
		UFont* Fuente, float Escala = 1.0f, bool bCentrado = false);
	void DibujarInfoPartida(class UPartidaSubsystem* Partida);
	void DibujarMarcadoresEnemigos(class UPartidaSubsystem* Partida);
	void DibujarMira();
	void DibujarRedireccion();
};