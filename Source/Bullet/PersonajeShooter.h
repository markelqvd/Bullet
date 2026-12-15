#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Camera/CameraComponent.h"
#include "PersonajeShooter.generated.h"

class AProyectil;

UCLASS()
class BULLET_API APersonajeShooter : public ACharacter
{
	GENERATED_BODY()

public:
	APersonajeShooter();

protected:
	virtual void BeginPlay() override;

public:
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camara")
	UCameraComponent* CamaraPrimeraPersona;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Disparo")
	TArray<TSubclassOf<AProyectil>> TiposDeBala;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Disparo", meta = (ClampMin = "0"))
	int32 IndiceBala = 0;

	UFUNCTION(BlueprintCallable, Category = "Disparo")
	void SeleccionarBala(int32 Indice);

	TSubclassOf<AProyectil> GetClaseBalaActual() const;
	FString GetNombreBalaActual() const;

	UPROPERTY(BlueprintReadOnly, Category = "Estado")
	bool bApuntando = false;

	UPROPERTY(BlueprintReadOnly, Category = "Estado")
	bool bBalaDisparada = false;

	void IniciarApuntado();
	void DetenerApuntado();
	void Disparar();

private:
	void PulsarPausa();
	void SeleccionarBala1();
	void SeleccionarBala2();
	void SeleccionarBala3();
	void PulsarReiniciar();
	void BloquearMovimiento(bool bBloquear);

	bool bMovimientoBloqueado = false;
};