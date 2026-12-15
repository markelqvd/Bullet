#include "MiHUD.h"
#include "PartidaSubsystem.h"
#include "PersonajeShooter.h"
#include "Proyectil.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "GameFramework/PlayerController.h"

void AMiHUD::DrawHUD()
{
	Super::DrawHUD();

	if (!Canvas) return;

	UPartidaSubsystem* Partida = GetWorld() ? GetWorld()->GetSubsystem<UPartidaSubsystem>() : nullptr;
	const bool bHayPartida = Partida && Partida->GetEstado() != EEstadoPartida::Inactiva;

	// Pantalla final o pausa: el widget lo tapa todo
	if (bHayPartida && (Partida->EstaEnPausa() ||
		(Partida->GetEstado() != EEstadoPartida::Jugando && !bModoRedireccion)))
	{
		if (!Partida->HayPantallaAbierta())
		{
			const bool bVictoria = Partida->GetEstado() == EEstadoPartida::Victoria;
			DibujarTexto(bVictoria ? TEXT("ULTIMO ENEMIGO ELIMINADO") : TEXT("FALLO"),
				Canvas->ClipX * 0.5f, Canvas->ClipY * 0.22f,
				bVictoria ? FLinearColor(1.0f, 0.78f, 0.2f) : FLinearColor(1.0f, 0.25f, 0.2f),
				GEngine->GetLargeFont(), 2.0f, true);
		}
		return;
	}

	if (bEstaApuntando)
	{
		DibujarMira();
	}
	else if (bModoRedireccion)
	{
		DibujarRedireccion();
	}

	if (bHayPartida)
	{
		DibujarMarcadoresEnemigos(Partida);
		DibujarInfoPartida(Partida);
	}
}

void AMiHUD::DibujarTexto(const FString& Texto, float X, float Y, const FLinearColor& Color,
	UFont* Fuente, float Escala, bool bCentrado)
{
	if (!Fuente) Fuente = GEngine->GetMediumFont();

	if (bCentrado)
	{
		float Ancho = 0.0f, Alto = 0.0f;
		GetTextSize(Texto, Ancho, Alto, Fuente, Escala);
		X -= Ancho * 0.5f;
	}

	DrawText(Texto, FLinearColor(0.0f, 0.0f, 0.0f, 0.85f), X + 2.0f, Y + 2.0f, Fuente, Escala);
	DrawText(Texto, Color, X, Y, Fuente, Escala);
}

void AMiHUD::DibujarInfoPartida(UPartidaSubsystem* Partida)
{
	const float W = Canvas->ClipX;
	const float H = Canvas->ClipY;
	UFont* Grande = GEngine->GetLargeFont();
	UFont* Mediana = GEngine->GetMediumFont();

	// Arriba a la izquierda: enemigos y tiempo
	DibujarTexto(FString::Printf(TEXT("ENEMIGOS: %d / %d"),
		Partida->GetEnemigosVivos(), Partida->GetEnemigosTotales()),
		30.0f, 25.0f, FLinearColor(1.0f, 0.35f, 0.3f), Grande, 1.5f);

	DibujarTexto(FString::Printf(TEXT("TIEMPO: %s"),
		*UPartidaSubsystem::FormatearTiempo(Partida->GetTiempoPartida())),
		30.0f, 75.0f, FLinearColor::White, Grande, 1.5f);

	DibujarTexto(FString::Printf(TEXT("INTENTO: %d"), Partida->GetIntentoActual()),
		30.0f, 125.0f, FLinearColor(1.0f, 0.85f, 0.4f), Grande, 1.5f);

	if (const APersonajeShooter* Personaje = Cast<APersonajeShooter>(GetOwningPawn()))
	{
		DibujarTexto(FString::Printf(TEXT("BALA: %s"), *Personaje->GetNombreBalaActual()),
			30.0f, 175.0f, FLinearColor(0.5f, 0.85f, 1.0f), Grande, 1.5f);
	}

	// Mensaje de inicio
	if (Partida->GetTiempoPartida() < 5.0f && !bEstaApuntando)
	{
		const float Alfa = FMath::Clamp(5.0f - Partida->GetTiempoPartida(), 0.0f, 1.0f);
		DibujarTexto(FString::Printf(TEXT("Elimina a los %d enemigos con una sola bala"), Partida->GetEnemigosTotales()),
			W * 0.5f, H * 0.18f, FLinearColor(1.0f, 1.0f, 1.0f, Alfa), Grande, 2.2f, true);
	}

	// Abajo: controles segun el momento
	FString Ayuda;
	if (bModoRedireccion)
	{
		Ayuda = TEXT("Raton: elegir siguiente objetivo   |   Clic izquierdo: disparar");
	}
	else if (bEstaApuntando)
	{
		Ayuda = TEXT("Clic izquierdo: disparar   |   Suelta clic derecho: cancelar");
	}
	else if (const APlayerController* PC = GetOwningPlayerController())
	{
		if (const AProyectil* Bala = Cast<AProyectil>(PC->GetViewTarget()))
		{
			Ayuda = TEXT("Raton: mirar alrededor   |   R: reiniciar");
			const FString Extra = Bala->GetAyudaExtra();
			if (!Extra.IsEmpty())
			{
				Ayuda += TEXT("   |   ") + Extra;
			}
		}
		else
		{
			Ayuda = TEXT("WASD: moverse por el anillo   |   Clic derecho: apuntar   |   1/2/3: tipo de bala   |   R: reiniciar   |   P: pausa");
		}
	}

	DibujarTexto(Ayuda, W * 0.5f, H - 60.0f, FLinearColor(1.0f, 1.0f, 1.0f, 0.9f), Mediana, 1.4f, true);
}

void AMiHUD::DibujarMarcadoresEnemigos(UPartidaSubsystem* Partida)
{
	APlayerController* PC = GetOwningPlayerController();
	if (!PC) return;

	TArray<AActor*> Vivos;
	Partida->GetListaEnemigosVivos(Vivos);

	const FLinearColor Rojo(1.0f, 0.15f, 0.1f, 0.95f);

	for (AActor* Enemigo : Vivos)
	{
		FVector Origen, Extension;
		Enemigo->GetActorBounds(true, Origen, Extension);
		const FVector Punto = Origen + FVector(0.0f, 0.0f, Extension.Z + 40.0f);

		FVector2D Pantalla;
		if (!PC->ProjectWorldLocationToScreen(Punto, Pantalla, true)) continue;
		if (Pantalla.X < 0.0f || Pantalla.Y < 0.0f || Pantalla.X > Canvas->ClipX || Pantalla.Y > Canvas->ClipY) continue;

		// Triangulo apuntando hacia abajo
		const float T = 11.0f;
		const FVector2D A(Pantalla.X - T, Pantalla.Y - T * 1.4f);
		const FVector2D B(Pantalla.X + T, Pantalla.Y - T * 1.4f);
		const FVector2D C(Pantalla.X, Pantalla.Y);

		DrawLine(A.X, A.Y, B.X, B.Y, Rojo, 3.0f);
		DrawLine(B.X, B.Y, C.X, C.Y, Rojo, 3.0f);
		DrawLine(C.X, C.Y, A.X, A.Y, Rojo, 3.0f);
	}
}

void AMiHUD::DibujarMira()
{
	float W = Canvas->ClipX;
	float H = Canvas->ClipY;
	FVector2D Centro(W * 0.5f, H * 0.5f);

	float Radio = 170.0f;

	DrawRect(FLinearColor::Black, 0.0f, 0.0f, W, Centro.Y - Radio);
	DrawRect(FLinearColor::Black, 0.0f, Centro.Y + Radio, W, H - (Centro.Y + Radio));
	DrawRect(FLinearColor::Black, 0.0f, Centro.Y - Radio, Centro.X - Radio, Radio * 2.0f);
	DrawRect(FLinearColor::Black, Centro.X + Radio, Centro.Y - Radio, W - (Centro.X + Radio), Radio * 2.0f);

	int32 Segmentos = 360;
	float PasoAngulo = 6.2831853f / Segmentos;
	float RadioEsquina = Radio * 1.45f;

	for (int32 i = 0; i < Segmentos; ++i)
	{
		float Angulo = i * PasoAngulo;
		float CosA = FMath::Cos(Angulo);
		float SinA = FMath::Sin(Angulo);

		FVector2D Inicio(Centro.X + CosA * Radio, Centro.Y + SinA * Radio);
		FVector2D Fin(Centro.X + CosA * RadioEsquina, Centro.Y + SinA * RadioEsquina);

		DrawLine(Inicio.X, Inicio.Y, Fin.X, Fin.Y, FLinearColor::Black, 10.0f);
	}

	for (int32 i = 0; i < Segmentos; ++i)
	{
		float Angulo1 = i * PasoAngulo;
		float Angulo2 = (i + 1) * PasoAngulo;

		FVector2D P1(Centro.X + FMath::Cos(Angulo1) * Radio, Centro.Y + FMath::Sin(Angulo1) * Radio);
		FVector2D P2(Centro.X + FMath::Cos(Angulo2) * Radio, Centro.Y + FMath::Sin(Angulo2) * Radio);

		DrawLine(P1.X, P1.Y, P2.X, P2.Y, FLinearColor::Black, 4.0f);
	}

	DrawLine(Centro.X - 20.0f, Centro.Y, Centro.X + 20.0f, Centro.Y, FLinearColor::Red, 2.0f);
	DrawLine(Centro.X, Centro.Y - 20.0f, Centro.X, Centro.Y + 20.0f, FLinearColor::Red, 2.0f);
}

void AMiHUD::DibujarRedireccion()
{
	float W = Canvas->ClipX;
	float H = Canvas->ClipY;
	FVector2D Centro(W * 0.5f, H * 0.5f);

	float RadioCirculo = 55.0f;
	int32 SegmentosTotales = 120;
	int32 SegmentosActivos = FMath::Clamp(FMath::RoundToInt(SegmentosTotales * TiempoRestanteNorm), 0, SegmentosTotales);
	float PasoAngulo = 6.2831853f / SegmentosTotales;
	float DesfaseInicio = -1.5707963f;

	for (int32 i = 0; i < SegmentosTotales; ++i)
	{
		float A1 = DesfaseInicio + i * PasoAngulo;
		float A2 = DesfaseInicio + (i + 1) * PasoAngulo;

		FVector2D P1(Centro.X + FMath::Cos(A1) * RadioCirculo, Centro.Y + FMath::Sin(A1) * RadioCirculo);
		FVector2D P2(Centro.X + FMath::Cos(A2) * RadioCirculo, Centro.Y + FMath::Sin(A2) * RadioCirculo);

		DrawLine(P1.X, P1.Y, P2.X, P2.Y, FLinearColor(0.0f, 0.0f, 0.0f, 0.35f), 4.0f);
	}

	for (int32 i = 0; i < SegmentosActivos; ++i)
	{
		float A1 = DesfaseInicio + i * PasoAngulo;
		float A2 = DesfaseInicio + (i + 1) * PasoAngulo;

		FVector2D P1(Centro.X + FMath::Cos(A1) * RadioCirculo, Centro.Y + FMath::Sin(A1) * RadioCirculo);
		FVector2D P2(Centro.X + FMath::Cos(A2) * RadioCirculo, Centro.Y + FMath::Sin(A2) * RadioCirculo);

		DrawLine(P1.X, P1.Y, P2.X, P2.Y, FLinearColor(1.0f, 0.2f, 0.1f, 1.0f), 4.0f);
	}

	DrawLine(Centro.X - 14.0f, Centro.Y, Centro.X - 4.0f, Centro.Y, FLinearColor::White, 2.0f);
	DrawLine(Centro.X + 4.0f, Centro.Y, Centro.X + 14.0f, Centro.Y, FLinearColor::White, 2.0f);
	DrawLine(Centro.X, Centro.Y - 14.0f, Centro.X, Centro.Y - 4.0f, FLinearColor::White, 2.0f);
	DrawLine(Centro.X, Centro.Y + 4.0f, Centro.X, Centro.Y + 14.0f, FLinearColor::White, 2.0f);
}
