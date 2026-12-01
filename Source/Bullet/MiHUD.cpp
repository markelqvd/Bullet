#include "MiHUD.h"
#include "Engine/Canvas.h"

void AMiHUD::DrawHUD()
{
	Super::DrawHUD();

	if (!Canvas) return;

	float W = Canvas->ClipX;
	float H = Canvas->ClipY;
	FVector2D Centro(W * 0.5f, H * 0.5f);

	if (bEstaApuntando)
	{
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
	else if (bModoRedireccion)
	{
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
}