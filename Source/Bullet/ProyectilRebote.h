#pragma once

#include "CoreMinimal.h"
#include "Proyectil.h"
#include "ProyectilRebote.generated.h"

UCLASS()
class BULLET_API AProyectilRebote : public AProyectil
{
	GENERATED_BODY()

public:
	AProyectilRebote();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rebote", meta = (ClampMin = "0"))
	int32 RebotesMaximos = 3;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rebote", meta = (ClampMin = "0", ClampMax = "1"))
	float Elasticidad = 1.0f;

	virtual FString GetAyudaExtra() const override;

protected:
	virtual void BeginPlay() override;
	virtual bool ManejarChoqueEscenario(const FHitResult& Hit) override;

private:
	int32 RebotesHechos = 0;
};
