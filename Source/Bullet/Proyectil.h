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

public:
	virtual void Tick(float DeltaTime) override;

	UPROPERTY(VisibleAnywhere, Category = "Componentes")
	USphereComponent* Colision;

	UPROPERTY(VisibleAnywhere, Category = "Componentes")
	UStaticMeshComponent* CuerpoBala;

	UPROPERTY(VisibleAnywhere, Category = "Componentes")
	UStaticMeshComponent* PuntaBala;

	UPROPERTY(VisibleAnywhere, Category = "Camara")
	USpringArmComponent* BrazoCamara;

	UPROPERTY(VisibleAnywhere, Category = "Camara")
	UCameraComponent* CamaraBala;

	UPROPERTY(VisibleAnywhere, Category = "Movimiento")
	UProjectileMovementComponent* MovimientoProyectil;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ajustes")
	float VelocidadBala = 1100.0f;

	// Si la bala recorre esta distancia sin dar a nadie, se considera perdida
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ajustes")
	float DistanciaMaxima = 15000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ajustes")
	float DuracionApuntado = 4.0f;

	UFUNCTION()
	void AlImpactar(UPrimitiveComponent* HitComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit);

	bool EstaRedirigiendo() const { return bEnModoRedireccion; }

private:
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