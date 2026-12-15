
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Blueprint/UserWidget.h"
#include "MenuPrincipal.generated.h"

class UButton;
class USlider;
class UTextBlock;
class UWidgetSwitcher;

// WIDGET DEL MENU

UCLASS(Blueprintable)
class BULLET_API UMenuPrincipalWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    void Configurar(const FString& Carpeta, int32 Maximo, const FString& NivelJugar);

protected:
    virtual void NativeOnInitialized() override;

    // PANTALLAS

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UWidgetSwitcher> Pantallas;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UWidget> PaginaPrincipal;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UWidget> PaginaAjustes;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UWidget> PaginaNiveles;

    // MENU PRINCIPAL

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UButton> BTN_Jugar;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UButton> BTN_Ajustes;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UButton> BTN_Salir;

    // AJUSTES

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<USlider> SLD_Volumen;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> TXT_Volumen;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> TXT_Resolucion;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UTextBlock> TXT_PantallaCompleta;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UButton> BTN_Resolucion;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UButton> BTN_PantallaCompleta;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UButton> BTN_Aplicar;

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UButton> BTN_VolverAjustes;

    // SELECTOR DE NIVELES

    UPROPERTY(meta = (BindWidget))
    TObjectPtr<UButton> BTN_VolverNiveles;

    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UButton> BTN_Nivel1;

    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UButton> BTN_Nivel2;

    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UButton> BTN_Nivel3;

    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UButton> BTN_Nivel4;

    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UButton> BTN_Nivel5;

    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UButton> BTN_Nivel6;

    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UButton> BTN_Nivel7;

    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UButton> BTN_Nivel8;

    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UButton> BTN_Nivel9;

    UPROPERTY(meta = (BindWidgetOptional))
    TObjectPtr<UButton> BTN_Nivel10;

private:

    FString CarpetaNiveles = TEXT("/Game/Scenes");
    int32 MaxNiveles = 10;
    FString RutaJugar;

    float Volumen = 1.0f;
    bool bPantallaCompleta = false;
    int32 IndiceResolucion = 2;

    TArray<FIntPoint> Resoluciones = {
        FIntPoint(1280, 720),
        FIntPoint(1600, 900),
        FIntPoint(1920, 1080),
        FIntPoint(2560, 1440)
    };

    void CargarAjustes();
    void ActualizarTextos();
    void ActualizarNiveles();
    void AbrirNivel(int32 Nivel);
    void AbrirRuta(const FString& Ruta);

    UFUNCTION()
    void Jugar();

    UFUNCTION()
    void MostrarPrincipal();

    UFUNCTION()
    void MostrarAjustes();

    UFUNCTION()
    void MostrarNiveles();

    UFUNCTION()
    void Salir();

    UFUNCTION()
    void CambiarVolumen(float Nuevo);

    UFUNCTION()
    void CambiarResolucion();

    UFUNCTION()
    void CambiarPantallaCompleta();

    UFUNCTION()
    void AplicarAjustes();

    UFUNCTION()
    void Nivel1();

    UFUNCTION()
    void Nivel2();

    UFUNCTION()
    void Nivel3();

    UFUNCTION()
    void Nivel4();

    UFUNCTION()
    void Nivel5();

    UFUNCTION()
    void Nivel6();

    UFUNCTION()
    void Nivel7();

    UFUNCTION()
    void Nivel8();

    UFUNCTION()
    void Nivel9();

    UFUNCTION()
    void Nivel10();
};

// ACTOR QUE CREA EL MENU

UCLASS()
class BULLET_API AMenuPrincipal : public AActor
{
    GENERATED_BODY()

public:
    AMenuPrincipal();

protected:

    virtual void BeginPlay() override;

    virtual void EndPlay(
        const EEndPlayReason::Type EndPlayReason
    ) override;

    UPROPERTY(EditAnywhere, Category = "Menu")
    TSubclassOf<UMenuPrincipalWidget> ClaseMenu;

    UPROPERTY(EditAnywhere, Category = "Menu")
    FString CarpetaNiveles = TEXT("/Game/Scenes");

    UPROPERTY(EditAnywhere, Category = "Menu",
        meta = (ClampMin = "1", ClampMax = "10"))
    int32 MaxNiveles = 10;

    // Nivel que abre directamente el boton JUGAR.
    // Si se deja vacio, JUGAR muestra el selector de niveles.
    UPROPERTY(EditAnywhere, Category = "Menu")
    FString NivelJugar = TEXT("/Game/Scenes/Level2");

private:

    UPROPERTY()
    TObjectPtr<UMenuPrincipalWidget> MenuWidget;
};
