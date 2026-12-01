
#pragma once

#include "CoreMinimal.h"
#include "Camera/CameraActor.h"
#include "CamaraArena.generated.h"

/**
 * Camara para el Level 2.
 * - Colocala en el CENTRO del circulo: su posicion inicial es el punto central.
 * - Mantiene al jugador dentro del anillo azul (entre RadioInterior y RadioExterior).
 * - La camara se coloca detras del jugador, en la linea centro -> jugador,
 *   y apunta siempre al centro (el jugador queda entre la camara y el centro).
 * - Con el raton se puede desviar un poco a los lados y arriba/abajo, y se queda donde la dejes.
 */
UCLASS()
class BULLET_API ACamaraArena : public ACameraActor
{
    GENERATED_BODY()

public:
    ACamaraArena();

    virtual void Tick(float DeltaSeconds) override;

protected:
    virtual void BeginPlay() override;

    // ---------- Zona de movimiento (anillo azul) ----------

    // Distancia minima al centro (borde entre zona verde y zona azul)
    UPROPERTY(EditAnywhere, Category = "Arena|Zona")
    float RadioInterior = 1500.0f;

    // Distancia maxima al centro (borde exterior de la zona azul)
    UPROPERTY(EditAnywhere, Category = "Arena|Zona")
    float RadioExterior = 2000.0f;

    // Dibuja los dos circulos limite durante el juego para poder ajustar los radios
    UPROPERTY(EditAnywhere, Category = "Arena|Zona")
    bool bDibujarLimites = true;

    // ---------- Camara ----------

    // Distancia de la camara al jugador
    UPROPERTY(EditAnywhere, Category = "Arena|Camara")
    float DistanciaAlJugador = 1500.0f;

    // Inclinacion base de la camara (grados por encima del jugador)
    UPROPERTY(EditAnywhere, Category = "Arena|Camara")
    float InclinacionBase = 25.0f;

    // Altura sobre el centro a la que mira la camara
    UPROPERTY(EditAnywhere, Category = "Arena|Camara")
    float AlturaPuntoMira = 100.0f;

    // Altura sobre los pies del jugador que se usa como pivote
    UPROPERTY(EditAnywhere, Category = "Arena|Camara")
    float AlturaPivoteJugador = 80.0f;

    // Desvio maximo a los lados (grados)
    UPROPERTY(EditAnywhere, Category = "Arena|Camara")
    float MargenLateral = 30.0f;

    // Desvio maximo arriba/abajo (grados)
    UPROPERTY(EditAnywhere, Category = "Arena|Camara")
    float MargenVertical = 20.0f;

    // Grados por unidad de movimiento del raton
    UPROPERTY(EditAnywhere, Category = "Arena|Camara")
    float SensibilidadRaton = 0.5f;

    // Grados por segundo con el stick derecho del mando
    UPROPERTY(EditAnywhere, Category = "Arena|Camara")
    float SensibilidadMando = 60.0f;

    // Invertir el eje horizontal del raton/mando
    UPROPERTY(EditAnywhere, Category = "Arena|Camara")
    bool bInvertirX = false;

    // Invertir el eje vertical del raton/mando
    UPROPERTY(EditAnywhere, Category = "Arena|Camara")
    bool bInvertirY = false;

    // Suavizado de la posicion de la camara (0 = sin suavizado)
    UPROPERTY(EditAnywhere, Category = "Arena|Camara")
    float Suavizado = 10.0f;

private:
    void LimitarJugador(ACharacter* Jugador);
    void ActualizarCamara(ACharacter* Jugador, float DeltaSeconds);

    FVector Centro;
    float DesvioLateral = 0.0f;
    float DesvioVertical = 0.0f;
    bool bPrimerFrame = true;
    bool bVistaAsignada = false;
    bool bLookBloqueado = false;
};
