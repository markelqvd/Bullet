#include "MenuArte.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/ButtonSlot.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/SizeBox.h"
#include "Components/Slider.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/Engine.h"
#include "GameFramework/GameUserSettings.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/App.h"
#include "Misc/ConfigCacheIni.h"
#include "Styling/SlateTypes.h"

namespace
{
	const FLinearColor ColorArte = FLinearColor(FColor(194, 118, 47));
	const FLinearColor ColorResaltado = FLinearColor(FColor(255, 205, 140));
	constexpr int32 BotonOpciones = 1;
}

void UMenuArteWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	const FName NombresBotones[] = { TEXT("NewGame"), TEXT("Options"), TEXT("Exit") };
	const TCHAR* NombresTexturas[] = { TEXT("newgame"), TEXT("options"), TEXT("exit") };

	for (int32 i = 0; i < 3; ++i)
	{
		UImage* Encontrada = nullptr;
		WidgetTree->ForEachWidget([&Encontrada, &NombresTexturas, i](UWidget* W)
		{
			UImage* Imagen = Cast<UImage>(W);
			const UObject* Recurso = Imagen ? Imagen->GetBrush().GetResourceObject() : nullptr;
			if (Recurso && Recurso->GetName().Equals(NombresTexturas[i], ESearchCase::IgnoreCase))
			{
				Encontrada = Imagen;
			}
		});

		Textos.Add(Encontrada);
		Botones.Add(Cast<UButton>(GetWidgetFromName(NombresBotones[i])));
		Desplazamientos.Add(FVector2D::ZeroVector);
		Opacidades.Add(1.0f);

		if (Botones[i])
		{
			Botones[i]->OnClicked.Clear();
		}
	}

	if (Botones[0]) Botones[0]->OnClicked.AddDynamic(this, &UMenuArteWidget::Jugar);
	if (Botones[1]) Botones[1]->OnClicked.AddDynamic(this, &UMenuArteWidget::AbrirOpciones);
	if (Botones[2]) Botones[2]->OnClicked.AddDynamic(this, &UMenuArteWidget::Salir);

	if (UCanvasPanel* Lienzo = Cast<UCanvasPanel>(GetRootWidget()))
	{
		CargarAjustes();
		CrearOpciones(Lienzo);
		ActualizarOpciones();
		MostrarOpciones(false);
	}
}

void UMenuArteWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (APlayerController* PC = GetOwningPlayer())
	{
		PC->SetInputMode(FInputModeUIOnly());
		PC->SetShowMouseCursor(true);
	}
}

void UMenuArteWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	int32 Resaltado = INDEX_NONE;
	for (int32 i = 0; i < Botones.Num() && !bEnOpciones; ++i)
	{
		if (Botones[i] && Botones[i]->IsHovered())
		{
			Resaltado = i;
		}
	}

	for (int32 i = 0; i < Textos.Num(); ++i)
	{
		if (!Textos[i])
		{
			continue;
		}

		FVector2D Destino = i == Resaltado ? FVector2D(22.0, 0.0) : FVector2D::ZeroVector;
		float Opacidad = Resaltado == INDEX_NONE || i == Resaltado ? 1.0f : 0.45f;

		if (bEnOpciones)
		{
			Destino = i == BotonOpciones ? FVector2D(0.0, -124.0) : FVector2D::ZeroVector;
			Opacidad = i == BotonOpciones ? 1.0f : 0.0f;
		}

		Desplazamientos[i] = FMath::Vector2DInterpTo(Desplazamientos[i], Destino, InDeltaTime, 14.0f);
		Opacidades[i] = FMath::FInterpTo(Opacidades[i], Opacidad, InDeltaTime, 14.0f);
		Textos[i]->SetRenderTranslation(Desplazamientos[i]);
		Textos[i]->SetRenderOpacity(Opacidades[i]);
	}
}

UButton* UMenuArteWidget::CrearFila(const FString& Texto, UTextBlock*& OutTexto)
{
	UButton* Boton = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());

	FSlateBrush Vacio;
	Vacio.DrawAs = ESlateBrushDrawType::NoDrawType;

	FButtonStyle Estilo;
	Estilo.SetNormal(Vacio);
	Estilo.SetHovered(Vacio);
	Estilo.SetPressed(Vacio);
	Estilo.SetDisabled(Vacio);
	Estilo.SetNormalForeground(ColorArte);
	Estilo.SetHoveredForeground(ColorResaltado);
	Estilo.SetPressedForeground(FLinearColor::White);
	Estilo.SetNormalPadding(FMargin(0.0f));
	Estilo.SetPressedPadding(FMargin(0.0f));
	Boton->SetStyle(Estilo);

	OutTexto = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	OutTexto->SetText(FText::FromString(Texto));
	FSlateFontInfo Fuente = OutTexto->GetFont();
	Fuente.Size = 28;
	OutTexto->SetFont(Fuente);
	OutTexto->SetColorAndOpacity(FSlateColor::UseForeground());

	if (UButtonSlot* Hueco = Cast<UButtonSlot>(Boton->AddChild(OutTexto)))
	{
		Hueco->SetPadding(FMargin(0.0f, 8.0f));
	}

	if (UVerticalBoxSlot* Fila = PanelOpciones->AddChildToVerticalBox(Boton))
	{
		Fila->SetHorizontalAlignment(HAlign_Left);
		Fila->SetPadding(FMargin(0.0f, 4.0f));
	}

	return Boton;
}

void UMenuArteWidget::CrearOpciones(UCanvasPanel* Lienzo)
{
	PanelOpciones = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());

	if (UCanvasPanelSlot* Hueco = Lienzo->AddChildToCanvas(PanelOpciones))
	{
		Hueco->SetPosition(FVector2D(92.0, 540.0));
		Hueco->SetAutoSize(true);
		Hueco->SetZOrder(10);
	}

	TextoVolumen = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	FSlateFontInfo Fuente = TextoVolumen->GetFont();
	Fuente.Size = 28;
	TextoVolumen->SetFont(Fuente);
	TextoVolumen->SetColorAndOpacity(FSlateColor(ColorArte));
	PanelOpciones->AddChildToVerticalBox(TextoVolumen);

	USizeBox* Caja = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	Caja->SetWidthOverride(460.0f);
	Caja->SetHeightOverride(36.0f);
	Deslizador = WidgetTree->ConstructWidget<USlider>(USlider::StaticClass());
	Deslizador->SetSliderBarColor(ColorArte);
	Deslizador->SetSliderHandleColor(ColorResaltado);
	Deslizador->SetValue(Volumen);
	Deslizador->OnValueChanged.AddDynamic(this, &UMenuArteWidget::CambiarVolumen);
	Deslizador->OnMouseCaptureEnd.AddDynamic(this, &UMenuArteWidget::GuardarVolumen);
	Caja->AddChild(Deslizador);

	if (UVerticalBoxSlot* Fila = PanelOpciones->AddChildToVerticalBox(Caja))
	{
		Fila->SetHorizontalAlignment(HAlign_Left);
		Fila->SetPadding(FMargin(0.0f, 4.0f, 0.0f, 10.0f));
	}

	UTextBlock* Texto = nullptr;
	CrearFila(FString(), Texto)->OnClicked.AddDynamic(this, &UMenuArteWidget::CambiarResolucion);
	TextoResolucion = Texto;
	CrearFila(FString(), Texto)->OnClicked.AddDynamic(this, &UMenuArteWidget::CambiarPantalla);
	TextoPantalla = Texto;
	CrearFila(TEXT("APLICAR"), Texto)->OnClicked.AddDynamic(this, &UMenuArteWidget::Aplicar);
	CrearFila(TEXT("VOLVER"), Texto)->OnClicked.AddDynamic(this, &UMenuArteWidget::CerrarOpciones);
}

void UMenuArteWidget::CargarAjustes()
{
	if (GConfig)
	{
		GConfig->GetFloat(TEXT("Bullet.Ajustes"), TEXT("Volumen"), Volumen, GGameUserSettingsIni);
	}
	Volumen = FMath::Clamp(Volumen, 0.0f, 1.0f);
	FApp::SetVolumeMultiplier(Volumen);

	Resoluciones = { FIntPoint(1280, 720), FIntPoint(1600, 900), FIntPoint(1920, 1080), FIntPoint(2560, 1440) };

	if (const UGameUserSettings* Config = GEngine ? GEngine->GetGameUserSettings() : nullptr)
	{
		bPantallaCompleta = Config->GetFullscreenMode() != EWindowMode::Windowed;

		const FIntPoint Actual = Config->GetScreenResolution();
		if (Actual.X > 0 && Actual.Y > 0)
		{
			IndiceResolucion = Resoluciones.AddUnique(Actual);
		}
	}
}

void UMenuArteWidget::ActualizarOpciones()
{
	const FIntPoint R = Resoluciones[IndiceResolucion];
	TextoVolumen->SetText(FText::FromString(FString::Printf(TEXT("VOLUMEN: %d%%"), FMath::RoundToInt(Volumen * 100.0f))));
	TextoResolucion->SetText(FText::FromString(FString::Printf(TEXT("RESOLUCION: %d x %d"), R.X, R.Y)));
	TextoPantalla->SetText(FText::FromString(bPantallaCompleta ? TEXT("PANTALLA COMPLETA: SI") : TEXT("PANTALLA COMPLETA: NO")));
}

void UMenuArteWidget::MostrarOpciones(bool bMostrar)
{
	bEnOpciones = bMostrar;
	PanelOpciones->SetVisibility(bMostrar ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);

	for (UButton* Boton : Botones)
	{
		if (Boton)
		{
			Boton->SetVisibility(bMostrar ? ESlateVisibility::Collapsed : ESlateVisibility::Visible);
		}
	}
}

void UMenuArteWidget::Jugar()
{
	if (APlayerController* PC = GetOwningPlayer())
	{
		PC->SetInputMode(FInputModeGameOnly());
		PC->SetShowMouseCursor(false);
	}
	UGameplayStatics::OpenLevel(this, TEXT("/Game/Scenes/Lvl_Selector"));
}

void UMenuArteWidget::AbrirOpciones()
{
	MostrarOpciones(true);
}

void UMenuArteWidget::CerrarOpciones()
{
	MostrarOpciones(false);
}

void UMenuArteWidget::Salir()
{
	UKismetSystemLibrary::QuitGame(this, GetOwningPlayer(), EQuitPreference::Quit, false);
}

void UMenuArteWidget::CambiarVolumen(float Nuevo)
{
	Volumen = FMath::Clamp(Nuevo, 0.0f, 1.0f);
	FApp::SetVolumeMultiplier(Volumen);
	ActualizarOpciones();
}

void UMenuArteWidget::GuardarVolumen()
{
	if (GConfig)
	{
		GConfig->SetFloat(TEXT("Bullet.Ajustes"), TEXT("Volumen"), Volumen, GGameUserSettingsIni);
		GConfig->Flush(false, GGameUserSettingsIni);
	}
}

void UMenuArteWidget::CambiarResolucion()
{
	IndiceResolucion = (IndiceResolucion + 1) % Resoluciones.Num();
	ActualizarOpciones();
}

void UMenuArteWidget::CambiarPantalla()
{
	bPantallaCompleta = !bPantallaCompleta;
	ActualizarOpciones();
}

void UMenuArteWidget::Aplicar()
{
	if (UGameUserSettings* Config = GEngine ? GEngine->GetGameUserSettings() : nullptr)
	{
		Config->SetScreenResolution(Resoluciones[IndiceResolucion]);
		Config->SetFullscreenMode(bPantallaCompleta ? EWindowMode::Fullscreen : EWindowMode::Windowed);
		Config->ApplySettings(false);
		Config->ConfirmVideoMode();
		Config->SaveSettings();
	}
}
