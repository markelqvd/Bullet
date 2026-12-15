
#pragma once

#include "CoreMinimal.h"
#include "Camera/CameraActor.h"
#include "CamaraArena.generated.h"

// Que camara esta usando el jugador en cada momento
UENUM()
enum class EModoVistaArena : uint8
{
    Arena,      // Esta camara: detras del jugador mirando al centro
    Apuntado,   // Camara de primera persona del personaje
    Bala        // Camara que sigue a la bala
};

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
    bool bDibujarLimites = false;

    // ---------- Camara ----------

    // Camara "por encima del hombro" (estilo Children of the Sun):
    // cerca del personaje, un poco por encima de la cabeza y desplazada a un lado,
    // de modo que el personaje queda en la parte izquierda de la pantalla.

    // Distancia de la camara por detras del personaje
    UPROPERTY(EditAnywhere, Category = "Arena|Camara")
    float DistanciaDetras = 280.0f;

    // Desplazamiento lateral (positivo = camara a la derecha, personaje a la izquierda)
    UPROPERTY(EditAnywhere, Category = "Arena|Camara")
    float DesplazamientoHombro = 85.0f;

    // Altura sobre el centro de la capsula del personaje que se usa como pivote (~hombros)
    UPROPERTY(EditAnywhere, Category = "Arena|Camara")
    float AlturaPivoteJugador = 55.0f;

    // Inclinacion base de la camara (grados por encima del pivote)
    UPROPERTY(EditAnywhere, Category = "Arena|Camara")
    float InclinacionBase = 10.0f;

    // Altura sobre el centro a la que mira la camara
    UPROPERTY(EditAnywhere, Category = "Arena|Camara")
    float AlturaPuntoMira = 0.0f;

    // Grados extra hacia abajo al mirar (para ver mejor el suelo de la arena)
    UPROPERTY(EditAnywhere, Category = "Arena|Camara")
    float InclinacionMirada = 0.0f;

    // Desvio maximo a los lados (grados)
    UPROPERTY(EditAnywhere, Category = "Arena|Camara")
    float MargenLateral = 20.0f;

    // Desvio maximo arriba/abajo (grados)
    UPROPERTY(EditAnywhere, Category = "Arena|Camara")
    float MargenVertical = 15.0f;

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

    // Segundos de transicion al empezar a apuntar
    UPROPERTY(EditAnywhere, Category = "Arena|Camara")
    float TransicionApuntado = 0.2f;

    // Segundos de transicion al dejar de apuntar
    UPROPERTY(EditAnywhere, Category = "Arena|Camara")
    float TransicionArena = 0.3f;

private:
    void LimitarJugador(ACharacter* Jugador);
    void ActualizarCamara(ACharacter* Jugador, float DeltaSeconds);
    void ColocarCamara(ACharacter* Jugador, APlayerController* PC, float DeltaSeconds, bool bLeerRaton);

    FVector Centro;
    float DesvioLateral = 0.0f;
    float DesvioVertical = 0.0f;
    bool bPrimerFrame = true;
    bool bVistaAsignada = false;
    bool bLookBloqueado = false;
    EModoVistaArena ModoVista = EModoVistaArena::Arena;
};
