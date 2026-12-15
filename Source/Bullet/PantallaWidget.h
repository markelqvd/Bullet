#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "PantallaWidget.generated.h"

class UButton;

/**
 * Pantalla sencilla (titulo + lineas de texto + botones) construida entera en C++.
 * Se usa para la pantalla de victoria, la de derrota y el menu de pausa,
 * asi no hace falta crear ningun Widget Blueprint.
 *
 * Uso: CreateWidget -> Configurar(...) -> asignar AlPulsarBoton -> AddToViewport.
 */
UCLASS()
class BULLET_API UPantallaWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void Configurar(const FString& InTitulo, const FLinearColor& InColorTitulo,
		const TArray<FString>& InLineas, const TArray<FString>& InBotones);

	// Se llama con el indice del boton pulsado (0, 1, 2...)
	TFunction<void(int32)> AlPulsarBoton;

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	void Construir();
	void Pulsar(int32 Indice);

	UFUNCTION() void Pulsado0();
	UFUNCTION() void Pulsado1();
	UFUNCTION() void Pulsado2();
	UFUNCTION() void Pulsado3();

	FString Titulo;
	FLinearColor ColorTitulo = FLinearColor::White;
	TArray<FString> Lineas;
	TArray<FString> TextosBotones;

	UPROPERTY()
	TArray<TObjectPtr<UButton>> Botones;
};
