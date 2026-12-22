#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "MenuArte.generated.h"

class UButton;
class UCanvasPanel;
class UImage;
class USlider;
class UTextBlock;
class UVerticalBox;

UCLASS(Blueprintable)
class BULLET_API UMenuArteWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	UPROPERTY(Transient)
	TArray<TObjectPtr<UButton>> Botones;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UImage>> Textos;

	UPROPERTY(Transient)
	TObjectPtr<UVerticalBox> PanelOpciones;

	UPROPERTY(Transient)
	TObjectPtr<USlider> Deslizador;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> TextoVolumen;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> TextoResolucion;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> TextoPantalla;

	TArray<FVector2D> Desplazamientos;
	TArray<float> Opacidades;
	TArray<FIntPoint> Resoluciones;

	int32 IndiceResolucion = 0;
	float Volumen = 1.0f;
	bool bPantallaCompleta = false;
	bool bEnOpciones = false;

	void CrearOpciones(UCanvasPanel* Lienzo);
	UButton* CrearFila(const FString& Texto, UTextBlock*& OutTexto);
	void CargarAjustes();
	void ActualizarOpciones();
	void MostrarOpciones(bool bMostrar);

	UFUNCTION()
	void Jugar();

	UFUNCTION()
	void AbrirOpciones();

	UFUNCTION()
	void CerrarOpciones();

	UFUNCTION()
	void Salir();

	UFUNCTION()
	void CambiarVolumen(float Nuevo);

	UFUNCTION()
	void GuardarVolumen();

	UFUNCTION()
	void CambiarResolucion();

	UFUNCTION()
	void CambiarPantalla();

	UFUNCTION()
	void Aplicar();
};
