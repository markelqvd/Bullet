#include "BalaSelector.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/PlayerController.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "InputCoreTypes.h"
#include "UObject/ConstructorHelpers.h"
#include "Kismet/GameplayStatics.h"
#include "Math/UnrealMathUtility.h"

namespace
{
    // Grados por segundo que gira la bala hacia el raton
    constexpr float VelocidadGiro = 720.0f;

    // Direccion en el plano del suelo desde un punto hasta el puntero del raton
    bool DireccionAlRaton(const APlayerController* Jugador, const FVector& Desde, FVector& Salida)
    {
        FVector Origen, Rayo;

        if (!Jugador->DeprojectMousePositionToWorld(Origen, Rayo) || FMath::IsNearlyZero(Rayo.Z))
        {
            return false;
        }

        const double Distancia = (Desde.Z - Origen.Z) / Rayo.Z;
        if (Distancia <= 0.0)
        {
            return false;
        }

        FVector Hacia = Origen + Rayo * Distancia - Desde;
        Hacia.Z = 0.0;

        // Muy cerca del puntero: seguir recto
        if (Hacia.SizeSquared() < FMath::Square(10.0))
        {
            return false;
        }

        Salida = Hacia.GetSafeNormal();
        return true;
    }
}

// CONSTRUCTOR

ABalaSelector::ABalaSelector()
{
    PrimaryActorTick.bCanEverTick = true;

    MallaBala = CreateDefaultSubobject<UStaticMeshComponent>(
        TEXT("MallaBala"));

    SetRootComponent(MallaBala);

    static ConstructorHelpers::FObjectFinder<UStaticMesh> Esfera(
        TEXT("/Engine/BasicShapes/Sphere.Sphere"));

    if (Esfera.Succeeded())
    {
        MallaBala->SetStaticMesh(Esfera.Object);
    }

    MallaBala->SetRelativeScale3D(FVector(0.3f));
    MallaBala->SetMobility(EComponentMobility::Movable);
    MallaBala->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

// INICIO

void ABalaSelector::BeginPlay()
{
    Super::BeginPlay();

    PosicionInicial = GetActorLocation();

    SetActorHiddenInGame(true);

    APlayerController* Jugador = GetWorld()->GetFirstPlayerController();

    if (Jugador)
    {
        FInputModeGameAndUI Modo;
        Modo.SetHideCursorDuringCapture(false);
        Modo.SetLockMouseToViewportBehavior(EMouseLockMode::LockAlways);

        Jugador->SetInputMode(Modo);
        Jugador->SetShowMouseCursor(true);
    }
}

// ACTUALIZACION

void ABalaSelector::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    APlayerController* Jugador = GetWorld()->GetFirstPlayerController();

    if (!Jugador) return;

    // Disparar con clic izquierdo

    if (Jugador->WasInputKeyJustPressed(EKeys::LeftMouseButton)
        && !Disparada)
    {
        Disparar();
    }

    // Reiniciar con R

    if (Jugador->WasInputKeyJustPressed(EKeys::R))
    {
        ReiniciarBala();
    }

    // Controlar la bala

    if (Disparada)
    {
        ControlarBala(DeltaTime);
    }
}

// DISPARAR

void ABalaSelector::Disparar()
{
    Disparada = true;

    Direccion = FVector(1, 0, 0);

    if (const APlayerController* Jugador = GetWorld()->GetFirstPlayerController())
    {
        DireccionAlRaton(Jugador, GetActorLocation(), Direccion);
    }

    SetActorHiddenInGame(false);
}

// MOVIMIENTO

void ABalaSelector::ControlarBala(float DeltaTime)
{
    APlayerController* Jugador = GetWorld()->GetFirstPlayerController();

    if (!Jugador) return;

    // Girar hacia el raton (si no hay puntero valido, sigue recta)

    FVector Objetivo;

    if (DireccionAlRaton(Jugador, GetActorLocation(), Objetivo))
    {
        const float Giro = FMath::FixedTurn(
            static_cast<float>(Direccion.Rotation().Yaw),
            static_cast<float>(Objetivo.Rotation().Yaw),
            VelocidadGiro * DeltaTime);

        Direccion = FRotator(0.0f, Giro, 0.0f).Vector();
    }

    // Calcular movimiento

    FVector Inicio = GetActorLocation();

    FVector Fin = Inicio + Direccion * Velocidad * DeltaTime;

    // Comprobar impacto con enemigos

    if (ComprobarImpacto(Inicio, Fin))
    {
        return;
    }

    // Mover la bala

    SetActorLocation(Fin);

    // Limites del escenario

    FVector Posicion = GetActorLocation();

    if (FMath::Abs(Posicion.X) > 800 ||
        FMath::Abs(Posicion.Y) > 1200)
    {
        ReiniciarBala();
    }
}

// COMPROBAR IMPACTO CON ENEMIGOS

bool ABalaSelector::ComprobarImpacto(FVector Inicio, FVector Fin)
{
    for (const FEnemigoNivel& Objetivo : Enemigos)
    {
        if (!IsValid(Objetivo.Enemigo.Get()))
        {
            continue;
        }

        FVector PosicionEnemigo =
            Objetivo.Enemigo->GetActorLocation();

        // Ignorar la diferencia de altura

        PosicionEnemigo.Z = Inicio.Z;

        // Calcular el punto mas cercano al enemigo

        FVector PuntoCercano = FMath::ClosestPointOnSegment(
            PosicionEnemigo, Inicio, Fin);

        // Calcular la distancia

        double Distancia = FVector::Dist(
            PuntoCercano, PosicionEnemigo);

        // Detectar impacto

        if (Distancia <= RadioImpacto)
        {
            ReiniciarBala();

            // Abrir el nivel correspondiente

            if (!Objetivo.Nivel.IsNull())
            {
                // Devolver el raton al modo de juego normal para el nivel

                if (APlayerController* Jugador = GetWorld()->GetFirstPlayerController())
                {
                    Jugador->SetInputMode(FInputModeGameOnly());
                    Jugador->SetShowMouseCursor(false);
                }

                UGameplayStatics::OpenLevelBySoftObjectPtr(
                    this, Objetivo.Nivel);
            }
            else
            {
                UE_LOG(LogTemp, Warning,
                    TEXT("Este enemigo no tiene nivel asignado"));
            }

            return true;
        }
    }

    return false;
}

// REINICIAR BALA

void ABalaSelector::ReiniciarBala()
{
    Disparada = false;

    SetActorLocation(PosicionInicial);

    SetActorHiddenInGame(true);
}