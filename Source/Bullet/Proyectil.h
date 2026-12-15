#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Proyectil.generated.h"

class USphereComponent;
class UStaticMeshComponent;
class USpringArmComponent;
class UCameraComponent;
class UProjectileMovementComponent;

UCLASS()
class BULLET_API AProyectil : public AActor
{
	GENERATED_BODY()

public:
	AProyectil();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

public:
	virtual void Tick(float DeltaTime) override;

	UPROPERTY(VisibleAnywhere, Category = "Componentes")
	USphereComponent* Colision;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Modelo")
	UStaticMeshComponent* CuerpoBala;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Modelo")
	UStaticMeshComponent* PuntaBala;

	UPROPERTY(VisibleAnywhere, Category = "Camara")
	USpringArmComponent* BrazoCamara;

	UPROPERTY(VisibleAnywhere, Category = "Camara")
	UCameraComponent* CamaraBala;

	UPROPERTY(VisibleAnywhere, Category = "Movimiento")
	UProjectileMovementComponent* MovimientoProyectil;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ajustes")
	FString NombreBala = TEXT("Normal");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ajustes")
	float VelocidadBala = 1100.0f;

	// Si la bala recorre esta distancia sin dar a nadie, se considera perdida
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ajustes")
	float DistanciaMaxima = 15000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ajustes")
	float DuracionApuntado = 4.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camara Lenta")
	bool bCamaraLentaEnVuelo = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camara Lenta", meta = (ClampMin = "0.01", ClampMax = "1.0"))
	float VelocidadMundoEnVuelo = 0.25f;

	UFUNCTION()
	void AlImpactar(UPrimitiveComponent* HitComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit);

	bool EstaRedirigiendo() const { return bEnModoRedireccion; }

	virtual FString GetAyudaExtra() const { return FString(); }

protected:
	virtual bool ManejarChoqueEscenario(const FHitResult& Hit) { return false; }
	void TerminarConExito();
	void ActivarCamaraLenta();
	void DesactivarCamaraLenta(bool bRestaurarMundo);

	bool bCamaraLentaActiva = false;

	bool bEnModoRedireccion = false;
	bool bTerminada = false;
	float TiempoRestante = 0.0f;
	float DistanciaRecorrida = 0.0f;
	FVector UltimaPosicion = FVector::ZeroVector;

	UPROPERTY()
	TArray<AActor*> EnemigosImpactados;

	void IniciarModoRedireccion();
	void ConfirmarRedireccion();
	void Fallar(const FString& Motivo);
};