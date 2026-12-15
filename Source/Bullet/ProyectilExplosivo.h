#pragma once

#include "CoreMinimal.h"
#include "Proyectil.h"
#include "ProyectilExplosivo.generated.h"

class UParticleSystem;
class USoundBase;

UCLASS()
class BULLET_API AProyectilExplosivo : public AProyectil
{
	GENERATED_BODY()

public:
	AProyectilExplosivo();

	virtual void Tick(float DeltaTime) override;
	virtual FString GetAyudaExtra() const override;

	UFUNCTION(BlueprintCallable, Category = "Explosion")
	void Explotar();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Explosion", meta = (ClampMin = "0"))
	float RadioExplosion = 600.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Explosion")
	bool bNecesitaLineaDeVision = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Explosion")
	bool bExplotarAlChocar = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Explosion", meta = (ClampMin = "0"))
	float FuerzaEmpuje = 2000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Explosion")
	TObjectPtr<UParticleSystem> EfectoExplosion;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Explosion")
	TObjectPtr<USoundBase> SonidoExplosion;

protected:
	virtual bool ManejarChoqueEscenario(const FHitResult& Hit) override;

private:
	bool bExplotada = false;

	bool HayLineaDeVision(const FVector& Centro, const AActor* Objetivo) const;
};
