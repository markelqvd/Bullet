#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "PartidaSubsystem.generated.h"

class UPantallaWidget;
class URegistroIntentosSubsystem;

UENUM()
enum class EEstadoPartida : uint8
{
	Inactiva,   // Nivel sin enemigos (por ejemplo el menu)
	Jugando,
	Victoria,
	Derrota
};

/**
 * Controla la partida de cualquier nivel que tenga enemigos:
 *  - Cuenta los enemigos (AEnemigoPatrulla, actores con tag "Enemigo" o con un material "Enemigo").
 *  - Cronometro (tiempo real, no le afecta la camara lenta).
 *  - Victoria al eliminar a todos, derrota si la bala se pierde o choca con el escenario.
 *  - Pantalla final con tiempo y record, menu de pausa y reinicio rapido.
 * Es un World Subsystem: se crea solo, no hay que colocar nada en el nivel.
 */
UCLASS()
class BULLET_API UPartidaSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	virtual bool IsTickableWhenPaused() const override { return true; }

	// ¿Este actor cuenta como enemigo?
	static bool EsActorEnemigo(const AActor* Actor);

	static FString FormatearTiempo(float Segundos);

	EEstadoPartida GetEstado() const { return Estado; }
	bool EstaJugando() const { return Estado == EEstadoPartida::Jugando; }
	bool EstaEnPausa() const { return bEnPausa; }
	bool HayPantallaAbierta() const { return PantallaActual != nullptr; }

	int32 GetEnemigosTotales() const;
	int32 GetEnemigosVivos() const;
	void GetListaEnemigosVivos(TArray<AActor*>& Salida) const;

	float GetTiempoPartida() const { return TiempoPartida; }
	int32 GetIntentoActual() const { return IntentoActual; }
	int32 GetPuntuacion() const { return Puntuacion; }
	const FString& GetRango() const { return Rango; }

	void NotificarDisparo();

	// Mata al enemigo. Devuelve true si todavia quedan enemigos vivos.
	bool EliminarEnemigo(AActor* Enemigo, const FVector& Direccion);

	// La bala se ha perdido o ha chocado con el escenario
	void NotificarFallo(const FString& Motivo);

	void AlternarPausa();
	void Reiniciar();
	void IrAlMenu();

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	struct FEnemigoRegistrado
	{
		TWeakObjectPtr<AActor> Actor;
		bool bMuerto = false;
	};

	void BuscarEnemigos();
	void EmpezarPartida();
	void CalcularPuntuacion();
	URegistroIntentosSubsystem* GetRegistroIntentos() const;
	void MostrarPantallaFinal();
	void MostrarPausa();
	void QuitarPausa();
	void QuitarPantalla();
	UPantallaWidget* CrearPantalla(const FString& Titulo, const FLinearColor& Color,
		const TArray<FString>& Lineas, const TArray<FString>& Botones);
	FString GetRutaNivelActual() const;
	FString GetClaveRecord() const;

	TArray<FEnemigoRegistrado> Enemigos;

	EEstadoPartida Estado = EEstadoPartida::Inactiva;
	bool bEnPausa = false;
	bool bDisparado = false;
	bool bNuevoRecord = false;

	float TiempoPartida = 0.0f;
	float TiempoBala = 0.0f;
	float TiempoHastaBusqueda = 0.0f;
	float RetardoPantallaFinal = -1.0f;
	float MejorTiempo = -1.0f;
	FString MotivoDerrota;

	int32 IntentoActual = 0;
	int32 PuntosEnemigos = 0;
	int32 PuntosTiempo = 0;
	float MultiplicadorIntentos = 1.0f;
	int32 Puntuacion = 0;
	int32 MejorPuntuacion = 0;
	bool bNuevaMejorPuntuacion = false;
	FString Rango;

	UPROPERTY(Transient)
	TObjectPtr<UPantallaWidget> PantallaActual;
};
