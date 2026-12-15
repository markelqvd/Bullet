#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BalaSelector.generated.h"

USTRUCT(BlueprintType)
struct FEnemigoNivel
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, Category = "Selector")
    TObjectPtr<AActor> Enemigo = nullptr;

    UPROPERTY(EditAnywhere, Category = "Selector")
    TSoftObjectPtr<UWorld> Nivel;
};
UCLASS()
class BULLET_API ABalaSelector : public AActor
{
    GENERATED_BODY()

public:
    ABalaSelector();

    virtual void Tick(float DeltaTime) override;

protected:
    virtual void BeginPlay() override;

private:

    // COMPONENTES

    UPROPERTY(VisibleAnywhere)
    TObjectPtr<UStaticMeshComponent> MallaBala;

    // VARIABLES

    UPROPERTY(EditAnywhere, Category = "Movimiento")
    float Velocidad = 550.0f;

    FVector Direccion;
    FVector PosicionInicial;

    bool Disparada = false;

    // FUNCIONES

    void Disparar();
    void ReiniciarBala();
    void ControlarBala(float DeltaTime);

    // ENEMIGOS Y NIVELES

    UPROPERTY(EditInstanceOnly, Category = "Selector")
    TArray<FEnemigoNivel> Enemigos;

    UPROPERTY(EditAnywhere, Category = "Selector")
    float RadioImpacto = 65.0f;

    bool ComprobarImpacto(FVector Inicio, FVector Fin);
};