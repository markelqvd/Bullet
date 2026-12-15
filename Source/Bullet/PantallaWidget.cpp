#include "PantallaWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/ButtonSlot.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/Spacer.h"

void UPantallaWidget::Configurar(const FString& InTitulo, const FLinearColor& InColorTitulo,
	const TArray<FString>& InLineas, const TArray<FString>& InBotones)
{
	Titulo = InTitulo;
	ColorTitulo = InColorTitulo;
	Lineas = InLineas;
	TextosBotones = InBotones;
}

TSharedRef<SWidget> UPantallaWidget::RebuildWidget()
{
	if (!WidgetTree)
	{
		WidgetTree = NewObject<UWidgetTree>(this, TEXT("WidgetTree"), RF_Transient);
	}

	if (!WidgetTree->RootWidget)
	{
		Construir();
	}

	return Super::RebuildWidget();
}

static UTextBlock* CrearTexto(UWidgetTree* Arbol, const FString& Texto, int32 Tamano, const FLinearColor& Color)
{
	UTextBlock* Bloque = Arbol->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	Bloque->SetText(FText::FromString(Texto));

	FSlateFontInfo Fuente = Bloque->GetFont();
	Fuente.Size = Tamano;
	Bloque->SetFont(Fuente);

	Bloque->SetColorAndOpacity(FSlateColor(Color));
	Bloque->SetJustification(ETextJustify::Center);
	Bloque->SetShadowOffset(FVector2D(2.0f, 2.0f));
	Bloque->SetShadowColorAndOpacity(FLinearColor(0.0f, 0.0f, 0.0f, 0.8f));
	return Bloque;
}

void UPantallaWidget::Construir()
{
	// Fondo oscuro a pantalla completa con el contenido centrado
	UBorder* Fondo = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Fondo"));
	Fondo->SetBrushColor(FLinearColor(0.0f, 0.0f, 0.0f, 0.78f));
	Fondo->SetHorizontalAlignment(HAlign_Center);
	Fondo->SetVerticalAlignment(VAlign_Center);
	WidgetTree->RootWidget = Fondo;

	UVerticalBox* Caja = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("Caja"));
	Fondo->SetContent(Caja);

	auto Anadir = [Caja](UWidget* W, float Arriba, float Abajo)
	{
		if (UVerticalBoxSlot* Hueco = Caja->AddChildToVerticalBox(W))
		{
			Hueco->SetHorizontalAlignment(HAlign_Center);
			Hueco->SetPadding(FMargin(0.0f, Arriba, 0.0f, Abajo));
		}
	};

	Anadir(CrearTexto(WidgetTree, Titulo, 56, ColorTitulo), 0.0f, 24.0f);

	for (const FString& Linea : Lineas)
	{
		Anadir(CrearTexto(WidgetTree, Linea, 24, FLinearColor(0.92f, 0.92f, 0.92f)), 4.0f, 4.0f);
	}

	Botones.Reset();

	for (int32 i = 0; i < TextosBotones.Num() && i < 4; ++i)
	{
		UButton* Boton = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
		Boton->SetBackgroundColor(FLinearColor(0.85f, 0.85f, 0.85f, 1.0f));

		UTextBlock* Texto = CrearTexto(WidgetTree, TextosBotones[i], 22, FLinearColor(0.05f, 0.05f, 0.05f));
		Texto->SetShadowColorAndOpacity(FLinearColor::Transparent);

		if (UButtonSlot* HuecoBoton = Cast<UButtonSlot>(Boton->AddChild(Texto)))
		{
			HuecoBoton->SetPadding(FMargin(48.0f, 10.0f));
		}

		switch (i)
		{
		case 0: Boton->OnClicked.AddDynamic(this, &UPantallaWidget::Pulsado0); break;
		case 1: Boton->OnClicked.AddDynamic(this, &UPantallaWidget::Pulsado1); break;
		case 2: Boton->OnClicked.AddDynamic(this, &UPantallaWidget::Pulsado2); break;
		default: Boton->OnClicked.AddDynamic(this, &UPantallaWidget::Pulsado3); break;
		}

		Anadir(Boton, i == 0 ? 36.0f : 8.0f, 8.0f);
		Botones.Add(Boton);
	}
}

void UPantallaWidget::Pulsar(int32 Indice)
{
	if (AlPulsarBoton)
	{
		// Copia por si el callback elimina este widget
		TFunction<void(int32)> Callback = AlPulsarBoton;
		Callback(Indice);
	}
}

void UPantallaWidget::Pulsado0() { Pulsar(0); }
void UPantallaWidget::Pulsado1() { Pulsar(1); }
void UPantallaWidget::Pulsado2() { Pulsar(2); }
void UPantallaWidget::Pulsado3() { Pulsar(3); }
