
#include "MenuPrincipal.h"

#include "Components/Button.h"
#include "Components/Slider.h"
#include "Components/TextBlock.h"
#include "Components/WidgetSwitcher.h"

#include "Engine/Engine.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/GameUserSettings.h"

#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"

#include "Misc/App.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/PackageName.h"

// ======================================
// ACTOR DEL MENU
// ======================================

AMenuPrincipal::AMenuPrincipal()
{
    PrimaryActorTick.bCanEverTick = false;
}

void AMenuPrincipal::BeginPlay()
{
    Super::BeginPlay();

    APlayerController* PC =
        GetWorld()->GetFirstPlayerController();

    if (!PC || !ClaseMenu)
    {
        UE_LOG(LogTemp, Warning,
            TEXT("MenuPrincipal: falta asignar ClaseMenu o PlayerController"));

        return;
    }

    MenuWidget = CreateWidget<UMenuPrincipalWidget>(
        PC, ClaseMenu
    );

    if (!MenuWidget)
    {
        return;
    }

    MenuWidget->Configurar(
        CarpetaNiveles,
        MaxNiveles,
        NivelJugar
    );

    MenuWidget->AddToViewport(100);

    PC->SetInputMode(FInputModeUIOnly());
    PC->bShowMouseCursor = true;
}

void AMenuPrincipal::EndPlay(
    const EEndPlayReason::Type EndPlayReason)
{
    if (IsValid(MenuWidget))
    {
        MenuWidget->RemoveFromParent();
        MenuWidget = nullptr;
    }

    Super::EndPlay(EndPlayReason);
}

// ======================================
// CONECTAR BOTONES DEL WIDGET
// ======================================

void UMenuPrincipalWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();

    BTN_Jugar->OnClicked.AddDynamic(
        this, &UMenuPrincipalWidget::Jugar);

    BTN_Ajustes->OnClicked.AddDynamic(
        this, &UMenuPrincipalWidget::MostrarAjustes);

    BTN_Salir->OnClicked.AddDynamic(
        this, &UMenuPrincipalWidget::Salir);

    BTN_VolverAjustes->OnClicked.AddDynamic(
        this, &UMenuPrincipalWidget::MostrarPrincipal);

    BTN_VolverNiveles->OnClicked.AddDynamic(
        this, &UMenuPrincipalWidget::MostrarPrincipal);

    BTN_Resolucion->OnClicked.AddDynamic(
        this, &UMenuPrincipalWidget::CambiarResolucion);

    BTN_PantallaCompleta->OnClicked.AddDynamic(
        this, &UMenuPrincipalWidget::CambiarPantallaCompleta);

    BTN_Aplicar->OnClicked.AddDynamic(
        this, &UMenuPrincipalWidget::AplicarAjustes);

    SLD_Volumen->OnValueChanged.AddDynamic(
        this, &UMenuPrincipalWidget::CambiarVolumen);

    // Conectar botones de niveles existentes

    if (BTN_Nivel1)
        BTN_Nivel1->OnClicked.AddDynamic(
            this, &UMenuPrincipalWidget::Nivel1);

    if (BTN_Nivel2)
        BTN_Nivel2->OnClicked.AddDynamic(
            this, &UMenuPrincipalWidget::Nivel2);

    if (BTN_Nivel3)
        BTN_Nivel3->OnClicked.AddDynamic(
            this, &UMenuPrincipalWidget::Nivel3);

    if (BTN_Nivel4)
        BTN_Nivel4->OnClicked.AddDynamic(
            this, &UMenuPrincipalWidget::Nivel4);

    if (BTN_Nivel5)
        BTN_Nivel5->OnClicked.AddDynamic(
            this, &UMenuPrincipalWidget::Nivel5);

    if (BTN_Nivel6)
        BTN_Nivel6->OnClicked.AddDynamic(
            this, &UMenuPrincipalWidget::Nivel6);

    if (BTN_Nivel7)
        BTN_Nivel7->OnClicked.AddDynamic(
            this, &UMenuPrincipalWidget::Nivel7);

    if (BTN_Nivel8)
        BTN_Nivel8->OnClicked.AddDynamic(
            this, &UMenuPrincipalWidget::Nivel8);

    if (BTN_Nivel9)
        BTN_Nivel9->OnClicked.AddDynamic(
            this, &UMenuPrincipalWidget::Nivel9);

    if (BTN_Nivel10)
        BTN_Nivel10->OnClicked.AddDynamic(
            this, &UMenuPrincipalWidget::Nivel10);
}

// ======================================
// CONFIGURACION INICIAL
// ======================================

void UMenuPrincipalWidget::Configurar(
    const FString& Carpeta,
    int32 Maximo,
    const FString& NivelJugar)
{
    CarpetaNiveles = Carpeta;
    RutaJugar = NivelJugar;
    MaxNiveles = FMath::Clamp(Maximo, 1, 10);

    CargarAjustes();
    ActualizarTextos();
    ActualizarNiveles();
    MostrarPrincipal();
}

// ======================================
// CAMBIAR PANTALLAS
// ======================================

void UMenuPrincipalWidget::MostrarPrincipal()
{
    Pantallas->SetActiveWidget(PaginaPrincipal);
}

void UMenuPrincipalWidget::MostrarAjustes()
{
    Pantallas->SetActiveWidget(PaginaAjustes);
}

void UMenuPrincipalWidget::MostrarNiveles()
{
    ActualizarNiveles();
    Pantallas->SetActiveWidget(PaginaNiveles);
}

void UMenuPrincipalWidget::Salir()
{
    UKismetSystemLibrary::QuitGame(
        this,
        GetOwningPlayer(),
        EQuitPreference::Quit,
        false
    );
}

// ======================================
// CARGAR AJUSTES GUARDADOS
// ======================================

void UMenuPrincipalWidget::CargarAjustes()
{
    if (GConfig)
    {
        GConfig->GetFloat(
            TEXT("Bullet.Ajustes"),
            TEXT("Volumen"),
            Volumen,
            GGameUserSettingsIni
        );
    }

    Volumen = FMath::Clamp(Volumen, 0.0f, 1.0f);

    FApp::SetVolumeMultiplier(Volumen);

    SLD_Volumen->SetValue(Volumen);

    if (GEngine)
    {
        UGameUserSettings* Config =
            GEngine->GetGameUserSettings();

        if (Config)
        {
            bPantallaCompleta =
                Config->GetFullscreenMode()
                != EWindowMode::Windowed;

            FIntPoint Actual =
                Config->GetScreenResolution();

            int32 Encontrado =
                Resoluciones.IndexOfByKey(Actual);

            if (Encontrado == INDEX_NONE &&
                Actual.X > 0 && Actual.Y > 0)
            {
                Encontrado = Resoluciones.Add(Actual);
            }

            if (Encontrado != INDEX_NONE)
            {
                IndiceResolucion = Encontrado;
            }
        }
    }
}

// ======================================
// ACTUALIZAR TEXTOS DE AJUSTES
// ======================================

void UMenuPrincipalWidget::ActualizarTextos()
{
    TXT_Volumen->SetText(
        FText::FromString(
            FString::Printf(
                TEXT("VOLUMEN GENERAL: %d%%"),
                FMath::RoundToInt(Volumen * 100.0f)
            )
        )
    );

    FIntPoint R = Resoluciones[IndiceResolucion];

    TXT_Resolucion->SetText(
        FText::FromString(
            FString::Printf(
                TEXT("RESOLUCION: %d x %d"),
                R.X, R.Y
            )
        )
    );

    TXT_PantallaCompleta->SetText(
        FText::FromString(
            bPantallaCompleta
            ? TEXT("PANTALLA COMPLETA: SI")
            : TEXT("PANTALLA COMPLETA: NO")
        )
    );
}

// ======================================
// CAMBIAR AJUSTES
// ======================================

void UMenuPrincipalWidget::CambiarVolumen(float Nuevo)
{
    Volumen = FMath::Clamp(Nuevo, 0.0f, 1.0f);

    FApp::SetVolumeMultiplier(Volumen);

    if (GConfig)
    {
        GConfig->SetFloat(
            TEXT("Bullet.Ajustes"),
            TEXT("Volumen"),
            Volumen,
            GGameUserSettingsIni
        );

        GConfig->Flush(
            false,
            GGameUserSettingsIni
        );
    }

    ActualizarTextos();
}

void UMenuPrincipalWidget::CambiarResolucion()
{
    IndiceResolucion =
        (IndiceResolucion + 1) % Resoluciones.Num();

    ActualizarTextos();
}

void UMenuPrincipalWidget::CambiarPantallaCompleta()
{
    bPantallaCompleta = !bPantallaCompleta;

    ActualizarTextos();
}

void UMenuPrincipalWidget::AplicarAjustes()
{
    if (!GEngine)
    {
        return;
    }

    UGameUserSettings* Config =
        GEngine->GetGameUserSettings();

    if (!Config)
    {
        return;
    }

    Config->SetScreenResolution(
        Resoluciones[IndiceResolucion]
    );

    Config->SetFullscreenMode(
        bPantallaCompleta
        ? EWindowMode::Fullscreen
        : EWindowMode::Windowed
    );

    Config->ApplySettings(false);
    Config->ConfirmVideoMode();
    Config->SaveSettings();
}

// ======================================
// DETECTAR NIVELES DISPONIBLES
// ======================================

void UMenuPrincipalWidget::ActualizarNiveles()
{
    UButton* Botones[] = {
        BTN_Nivel1,
        BTN_Nivel2,
        BTN_Nivel3,
        BTN_Nivel4,
        BTN_Nivel5,
        BTN_Nivel6,
        BTN_Nivel7,
        BTN_Nivel8,
        BTN_Nivel9,
        BTN_Nivel10
    };

    for (int32 i = 0; i < 10; ++i)
    {
        if (!Botones[i])
        {
            continue;
        }

        FString RutaNivel = FString::Printf(
            TEXT("%s/Level%d"),
            *CarpetaNiveles,
            i + 1
        );

        bool bDisponible =
            (i + 1 <= MaxNiveles) &&
            FPackageName::DoesPackageExist(RutaNivel);

        Botones[i]->SetVisibility(
            bDisponible
            ? ESlateVisibility::Visible
            : ESlateVisibility::Collapsed
        );
    }
}

// ======================================
// ABRIR NIVEL
// ======================================

void UMenuPrincipalWidget::AbrirNivel(int32 Nivel)
{
    if (Nivel < 1 || Nivel > MaxNiveles)
    {
        return;
    }

    FString RutaNivel = FString::Printf(
        TEXT("%s/Level%d"),
        *CarpetaNiveles,
        Nivel
    );

    AbrirRuta(RutaNivel);
}

void UMenuPrincipalWidget::AbrirRuta(const FString& Ruta)
{
    if (!FPackageName::DoesPackageExist(Ruta))
    {
        UE_LOG(LogTemp, Warning, TEXT("MenuPrincipal: no existe el nivel %s"), *Ruta);
        return;
    }

    if (APlayerController* PC = GetOwningPlayer())
    {
        PC->SetInputMode(FInputModeGameOnly());
        PC->bShowMouseCursor = false;
    }

    UGameplayStatics::OpenLevel(
        this,
        FName(*Ruta)
    );
}

// JUGAR: entra directamente al nivel jugable (o al selector si no hay ninguno configurado)
void UMenuPrincipalWidget::Jugar()
{
    if (!RutaJugar.IsEmpty() && FPackageName::DoesPackageExist(RutaJugar))
    {
        AbrirRuta(RutaJugar);
    }
    else
    {
        MostrarNiveles();
    }
}

void UMenuPrincipalWidget::Nivel1() { AbrirNivel(1); }
void UMenuPrincipalWidget::Nivel2() { AbrirNivel(2); }
void UMenuPrincipalWidget::Nivel3() { AbrirNivel(3); }
void UMenuPrincipalWidget::Nivel4() { AbrirNivel(4); }
void UMenuPrincipalWidget::Nivel5() { AbrirNivel(5); }
void UMenuPrincipalWidget::Nivel6() { AbrirNivel(6); }
void UMenuPrincipalWidget::Nivel7() { AbrirNivel(7); }
void UMenuPrincipalWidget::Nivel8() { AbrirNivel(8); }
void UMenuPrincipalWidget::Nivel9() { AbrirNivel(9); }
void UMenuPrincipalWidget::Nivel10() { AbrirNivel(10); }
