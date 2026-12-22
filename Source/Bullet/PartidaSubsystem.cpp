#include "PartidaSubsystem.h"

#include "PantallaWidget.h"
#include "RegistroIntentosSubsystem.h"
#include "EnemigoPatrulla.h"

#include "Engine/World.h"
#include "Engine/GameInstance.h"
#include "EngineUtils.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "Materials/Material.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/App.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/PackageName.h"

namespace
{
	const TCHAR* SeccionRecords = TEXT("Bullet.Records");

	// Mapa del menu principal
	constexpr const TCHAR* RutaMenu = TEXT("/Game/Arte/Enviroment/Level/MainMenu_Art");

	const int32 PuntosPorEnemigo = 1000;
	const int32 PuntosPorSegundoAhorrado = 100;
	const float TiempoReferenciaBase = 20.0f;
	const float TiempoReferenciaPorEnemigo = 10.0f;

	float CalcularMultiplicador(int32 Intentos)
	{
		if (Intentos <= 1) return 2.0f;
		if (Intentos == 2) return 1.5f;
		if (Intentos == 3) return 1.25f;
		return 1.0f;
	}
}

bool UPartidaSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

TStatId UPartidaSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UPartidaSubsystem, STATGROUP_Tickables);
}

void UPartidaSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

	if (GConfig)
	{
		GConfig->GetFloat(SeccionRecords, *GetClaveRecord(), MejorTiempo, GGameUserSettingsIni);
		GConfig->GetInt(SeccionRecords, *(GetClaveRecord() + TEXT("_Puntos")), MejorPuntuacion, GGameUserSettingsIni);
	}

	BuscarEnemigos();
	if (Enemigos.Num() > 0)
	{
		EmpezarPartida();
	}

	UE_LOG(LogTemp, Log, TEXT("Partida: %d enemigos encontrados"), Enemigos.Num());
}

// ======================================
// ENEMIGOS
// ======================================

bool UPartidaSubsystem::EsActorEnemigo(const AActor* Actor)
{
	if (!IsValid(Actor))
	{
		return false;
	}

	// El jugador nunca es enemigo
	if (const APawn* Pawn = Cast<APawn>(Actor))
	{
		if (Pawn->IsPlayerControlled())
		{
			return false;
		}
	}

	if (Actor->IsA(AEnemigoPatrulla::StaticClass()) || Actor->ActorHasTag(TEXT("Enemigo")))
	{
		return true;
	}

	// Cubos u otras mallas marcadas con el material "Enemigo"
	TArray<UStaticMeshComponent*> Mallas;
	Actor->GetComponents<UStaticMeshComponent>(Mallas);
	for (const UStaticMeshComponent* Malla : Mallas)
	{
		for (int32 i = 0; i < Malla->GetNumMaterials(); ++i)
		{
			const UMaterialInterface* Mat = Malla->GetMaterial(i);
			if (!Mat) continue;

			if (Mat->GetName().Contains(TEXT("Enemigo")))
			{
				return true;
			}
			if (const UMaterial* Base = const_cast<UMaterialInterface*>(Mat)->GetMaterial())
			{
				if (Base->GetName().Contains(TEXT("Enemigo")))
				{
					return true;
				}
			}
		}
	}

	return false;
}

void UPartidaSubsystem::BuscarEnemigos()
{
	UWorld* Mundo = GetWorld();
	if (!Mundo) return;

	for (TActorIterator<AActor> It(Mundo); It; ++It)
	{
		AActor* Actor = *It;
		if (!EsActorEnemigo(Actor)) continue;

		const bool bYaRegistrado = Enemigos.ContainsByPredicate(
			[Actor](const FEnemigoRegistrado& E) { return E.Actor.Get() == Actor; });

		if (!bYaRegistrado)
		{
			FEnemigoRegistrado Nuevo;
			Nuevo.Actor = Actor;
			Enemigos.Add(Nuevo);
		}
	}
}

int32 UPartidaSubsystem::GetEnemigosTotales() const
{
	return Enemigos.Num();
}

int32 UPartidaSubsystem::GetEnemigosVivos() const
{
	int32 Vivos = 0;
	for (const FEnemigoRegistrado& E : Enemigos)
	{
		if (!E.bMuerto && E.Actor.IsValid())
		{
			++Vivos;
		}
	}
	return Vivos;
}

void UPartidaSubsystem::GetListaEnemigosVivos(TArray<AActor*>& Salida) const
{
	for (const FEnemigoRegistrado& E : Enemigos)
	{
		if (!E.bMuerto && E.Actor.IsValid())
		{
			Salida.Add(E.Actor.Get());
		}
	}
}

bool UPartidaSubsystem::EliminarEnemigo(AActor* Enemigo, const FVector& Direccion)
{
	if (!Enemigo) return GetEnemigosVivos() > 0;

	FEnemigoRegistrado* Registro = Enemigos.FindByPredicate(
		[Enemigo](const FEnemigoRegistrado& E) { return E.Actor.Get() == Enemigo; });

	if (!Registro)
	{
		FEnemigoRegistrado Nuevo;
		Nuevo.Actor = Enemigo;
		Registro = &Enemigos.Add_GetRef(Nuevo);
	}

	if (Registro->bMuerto)
	{
		return GetEnemigosVivos() > 0;
	}
	Registro->bMuerto = true;

	if (AEnemigoPatrulla* Patrulla = Cast<AEnemigoPatrulla>(Enemigo))
	{
		Patrulla->RecibirImpactoBala(Direccion);
	}
	else
	{
		Enemigo->SetActorEnableCollision(false);
		Enemigo->SetActorHiddenInGame(true);
		Enemigo->SetLifeSpan(0.5f);
	}

	const bool bQuedan = GetEnemigosVivos() > 0;

	if (!bQuedan && Estado == EEstadoPartida::Jugando)
	{
		Estado = EEstadoPartida::Victoria;
		RetardoPantallaFinal = 1.6f;

		// Camara lenta para el ultimo impacto
		UGameplayStatics::SetGlobalTimeDilation(this, 0.25f);

		if (MejorTiempo <= 0.0f || TiempoPartida < MejorTiempo)
		{
			bNuevoRecord = MejorTiempo > 0.0f;
			MejorTiempo = TiempoPartida;

			if (GConfig)
			{
				GConfig->SetFloat(SeccionRecords, *GetClaveRecord(), MejorTiempo, GGameUserSettingsIni);
				GConfig->Flush(false, GGameUserSettingsIni);
			}
		}

		CalcularPuntuacion();
	}

	return bQuedan;
}

// ======================================
// ESTADO
// ======================================

void UPartidaSubsystem::NotificarDisparo()
{
	bDisparado = true;
}

void UPartidaSubsystem::NotificarFallo(const FString& Motivo)
{
	if (Estado != EEstadoPartida::Jugando) return;

	Estado = EEstadoPartida::Derrota;
	MotivoDerrota = Motivo;
	RetardoPantallaFinal = 1.2f;
	UGameplayStatics::SetGlobalTimeDilation(this, 1.0f);
}

void UPartidaSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	UWorld* Mundo = GetWorld();
	if (!Mundo) return;

	// Tiempo real: no le afecta la camara lenta de la redireccion
	const float DeltaReal = FApp::GetDeltaTime();

	// Con World Partition algunos actores pueden cargarse un poco despues
	if (Estado == EEstadoPartida::Inactiva || Estado == EEstadoPartida::Jugando)
	{
		TiempoHastaBusqueda -= DeltaReal;
		if (TiempoHastaBusqueda <= 0.0f)
		{
			TiempoHastaBusqueda = 0.5f;
			BuscarEnemigos();
		}

		if (Estado == EEstadoPartida::Inactiva && Enemigos.Num() > 0)
		{
			EmpezarPartida();
		}
	}

	if (Estado == EEstadoPartida::Jugando && !Mundo->IsPaused())
	{
		TiempoPartida += DeltaReal;
		if (bDisparado)
		{
			TiempoBala += DeltaReal;
		}
	}

	if ((Estado == EEstadoPartida::Victoria || Estado == EEstadoPartida::Derrota) && RetardoPantallaFinal > 0.0f)
	{
		RetardoPantallaFinal -= DeltaReal;
		if (RetardoPantallaFinal <= 0.0f)
		{
			MostrarPantallaFinal();
		}
	}
}

// ======================================
// PANTALLAS
// ======================================

FString UPartidaSubsystem::FormatearTiempo(float Segundos)
{
	Segundos = FMath::Max(0.0f, Segundos);
	const int32 Minutos = FMath::FloorToInt(Segundos / 60.0f);
	const float Resto = Segundos - Minutos * 60.0f;
	const int32 Seg = FMath::FloorToInt(Resto);
	const int32 Centesimas = FMath::FloorToInt((Resto - Seg) * 100.0f);
	return FString::Printf(TEXT("%02d:%02d.%02d"), Minutos, Seg, Centesimas);
}

UPantallaWidget* UPartidaSubsystem::CrearPantalla(const FString& Titulo, const FLinearColor& Color,
	const TArray<FString>& Lineas, const TArray<FString>& Botones)
{
	QuitarPantalla();

	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (!PC) return nullptr;

	UPantallaWidget* Pantalla = CreateWidget<UPantallaWidget>(PC, UPantallaWidget::StaticClass());
	if (!Pantalla) return nullptr;

	Pantalla->Configurar(Titulo, Color, Lineas, Botones);
	Pantalla->AddToViewport(200);
	PantallaActual = Pantalla;

	PC->bShowMouseCursor = true;
	return Pantalla;
}

void UPartidaSubsystem::QuitarPantalla()
{
	if (IsValid(PantallaActual))
	{
		PantallaActual->AlPulsarBoton = nullptr;
		PantallaActual->RemoveFromParent();
	}
	PantallaActual = nullptr;
}

void UPartidaSubsystem::MostrarPantallaFinal()
{
	UGameplayStatics::SetGlobalTimeDilation(this, 1.0f);
	UGameplayStatics::SetGamePaused(this, true);

	const int32 Total = GetEnemigosTotales();
	const int32 Eliminados = Total - GetEnemigosVivos();

	TArray<FString> Lineas;
	FString Titulo;
	FLinearColor Color;

	if (Estado == EEstadoPartida::Victoria)
	{
		Titulo = TEXT("¡NIVEL COMPLETADO!");
		Color = FLinearColor(1.0f, 0.78f, 0.2f);
		Lineas.Add(FString::Printf(TEXT("Tiempo total: %s"), *FormatearTiempo(TiempoPartida)));
		Lineas.Add(FString::Printf(TEXT("Tiempo de la bala: %s"), *FormatearTiempo(TiempoBala)));
		Lineas.Add(FString::Printf(TEXT("Enemigos eliminados: %d / %d"), Eliminados, Total));
		Lineas.Add(bNuevoRecord
			? TEXT("¡NUEVO RECORD!")
			: FString::Printf(TEXT("Mejor tiempo: %s"), *FormatearTiempo(MejorTiempo)));
		Lineas.Add(FString::Printf(TEXT("Intentos: %d   (x%.2f)"), IntentoActual, MultiplicadorIntentos));
		Lineas.Add(FString::Printf(TEXT("Enemigos: %d  +  Rapidez: %d"), PuntosEnemigos, PuntosTiempo));
		Lineas.Add(FString::Printf(TEXT("PUNTUACION: %d   -   RANGO %s"), Puntuacion, *Rango));
		Lineas.Add(bNuevaMejorPuntuacion
			? TEXT("¡NUEVA MEJOR PUNTUACION!")
			: FString::Printf(TEXT("Mejor puntuacion: %d"), MejorPuntuacion));
	}
	else
	{
		Titulo = TEXT("HAS FALLADO");
		Color = FLinearColor(1.0f, 0.25f, 0.2f);
		Lineas.Add(MotivoDerrota);
		Lineas.Add(FString::Printf(TEXT("Intento: %d"), IntentoActual));
		Lineas.Add(FString::Printf(TEXT("Enemigos eliminados: %d / %d"), Eliminados, Total));
		Lineas.Add(FString::Printf(TEXT("Tiempo: %s"), *FormatearTiempo(TiempoPartida)));
		if (MejorTiempo > 0.0f)
		{
			Lineas.Add(FString::Printf(TEXT("Mejor tiempo: %s"), *FormatearTiempo(MejorTiempo)));
		}
	}

	UPantallaWidget* Pantalla = CrearPantalla(Titulo, Color, Lineas,
		{ TEXT("REINTENTAR"), TEXT("MENU PRINCIPAL") });

	if (Pantalla)
	{
		TWeakObjectPtr<UPartidaSubsystem> Yo(this);
		Pantalla->AlPulsarBoton = [Yo](int32 Indice)
		{
			if (!Yo.IsValid()) return;
			if (Indice == 0) Yo->Reiniciar();
			else Yo->IrAlMenu();
		};

		if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
		{
			FInputModeUIOnly Modo;
			Modo.SetWidgetToFocus(Pantalla->TakeWidget());
			PC->SetInputMode(Modo);
		}
	}
}

void UPartidaSubsystem::AlternarPausa()
{
	if (Estado != EEstadoPartida::Jugando) return;

	if (bEnPausa) QuitarPausa();
	else MostrarPausa();
}

void UPartidaSubsystem::MostrarPausa()
{
	UPantallaWidget* Pantalla = CrearPantalla(TEXT("PAUSA"), FLinearColor::White,
		{
			FString::Printf(TEXT("Intento: %d"), IntentoActual),
			FString::Printf(TEXT("Enemigos restantes: %d / %d"), GetEnemigosVivos(), GetEnemigosTotales()),
			FString::Printf(TEXT("Tiempo: %s"), *FormatearTiempo(TiempoPartida))
		},
		{ TEXT("CONTINUAR"), TEXT("REINICIAR"), TEXT("MENU PRINCIPAL") });

	if (!Pantalla) return;

	bEnPausa = true;
	UGameplayStatics::SetGamePaused(this, true);

	TWeakObjectPtr<UPartidaSubsystem> Yo(this);
	Pantalla->AlPulsarBoton = [Yo](int32 Indice)
	{
		if (!Yo.IsValid()) return;
		if (Indice == 0) Yo->QuitarPausa();
		else if (Indice == 1) Yo->Reiniciar();
		else Yo->IrAlMenu();
	};

	if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
	{
		// GameAndUI para que P / Esc sigan funcionando para cerrar la pausa
		FInputModeGameAndUI Modo;
		Modo.SetHideCursorDuringCapture(false);
		PC->SetInputMode(Modo);
	}
}

void UPartidaSubsystem::QuitarPausa()
{
	QuitarPantalla();
	bEnPausa = false;
	UGameplayStatics::SetGamePaused(this, false);

	if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
	{
		PC->SetInputMode(FInputModeGameOnly());
		PC->bShowMouseCursor = false;
	}
}

// ======================================
// CAMBIO DE NIVEL
// ======================================

FString UPartidaSubsystem::GetRutaNivelActual() const
{
	const UWorld* Mundo = GetWorld();
	if (!Mundo) return FString();
	return UWorld::RemovePIEPrefix(Mundo->GetOutermost()->GetName());
}

FString UPartidaSubsystem::GetClaveRecord() const
{
	FString Clave = FPackageName::GetShortName(GetRutaNivelActual());
	return Clave.IsEmpty() ? TEXT("Nivel") : Clave;
}

void UPartidaSubsystem::Reiniciar()
{
	const FString Ruta = GetRutaNivelActual();
	QuitarPantalla();
	bEnPausa = false;
	UGameplayStatics::SetGamePaused(this, false);
	UGameplayStatics::SetGlobalTimeDilation(this, 1.0f);

	if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
	{
		PC->SetInputMode(FInputModeGameOnly());
		PC->bShowMouseCursor = false;
	}

	UGameplayStatics::OpenLevel(this, FName(*Ruta));
}

void UPartidaSubsystem::IrAlMenu()
{
	if (URegistroIntentosSubsystem* Registro = GetRegistroIntentos())
	{
		Registro->ReiniciarIntentos(GetClaveRecord());
	}

	QuitarPantalla();
	bEnPausa = false;
	UGameplayStatics::SetGamePaused(this, false);
	UGameplayStatics::SetGlobalTimeDilation(this, 1.0f);
	UGameplayStatics::OpenLevel(this, FName(RutaMenu));
}

// ======================================
// INTENTOS Y PUNTUACION
// ======================================

URegistroIntentosSubsystem* UPartidaSubsystem::GetRegistroIntentos() const
{
	const UWorld* Mundo = GetWorld();
	UGameInstance* Instancia = Mundo ? Mundo->GetGameInstance() : nullptr;
	return Instancia ? Instancia->GetSubsystem<URegistroIntentosSubsystem>() : nullptr;
}

void UPartidaSubsystem::EmpezarPartida()
{
	if (Estado != EEstadoPartida::Inactiva)
	{
		return;
	}

	Estado = EEstadoPartida::Jugando;

	URegistroIntentosSubsystem* Registro = GetRegistroIntentos();
	IntentoActual = Registro ? Registro->SumarIntento(GetClaveRecord()) : 1;
}

void UPartidaSubsystem::CalcularPuntuacion()
{
	const int32 Total = GetEnemigosTotales();
	const float TiempoReferencia = TiempoReferenciaBase + TiempoReferenciaPorEnemigo * Total;

	PuntosEnemigos = PuntosPorEnemigo * Total;
	PuntosTiempo = FMath::RoundToInt(FMath::Max(0.0f, TiempoReferencia - TiempoPartida) * PuntosPorSegundoAhorrado);
	MultiplicadorIntentos = CalcularMultiplicador(IntentoActual);
	Puntuacion = FMath::RoundToInt((PuntosEnemigos + PuntosTiempo) * MultiplicadorIntentos);

	const float PuntuacionMaxima = (PuntosEnemigos + TiempoReferencia * PuntosPorSegundoAhorrado) * CalcularMultiplicador(1);
	const float Proporcion = PuntuacionMaxima > 0.0f ? Puntuacion / PuntuacionMaxima : 0.0f;

	if (Proporcion >= 0.8f)      Rango = TEXT("S");
	else if (Proporcion >= 0.6f) Rango = TEXT("A");
	else if (Proporcion >= 0.4f) Rango = TEXT("B");
	else                         Rango = TEXT("C");

	bNuevaMejorPuntuacion = Puntuacion > MejorPuntuacion;
	if (bNuevaMejorPuntuacion)
	{
		MejorPuntuacion = Puntuacion;
		if (GConfig)
		{
			GConfig->SetInt(SeccionRecords, *(GetClaveRecord() + TEXT("_Puntos")), MejorPuntuacion, GGameUserSettingsIni);
			GConfig->Flush(false, GGameUserSettingsIni);
		}
	}

	if (URegistroIntentosSubsystem* Registro = GetRegistroIntentos())
	{
		Registro->ReiniciarIntentos(GetClaveRecord());
	}

	UE_LOG(LogTemp, Log, TEXT("Partida: puntuacion %d (rango %s, intento %d, tiempo %.2f)"),
		Puntuacion, *Rango, IntentoActual, TiempoPartida);
}
