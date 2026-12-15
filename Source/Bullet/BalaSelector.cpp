#include "BalaSelector.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/PlayerController.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "InputCoreTypes.h"
#include "UObject/ConstructorHelpers.h"
#include "Kismet/GameplayStatics.h"
#include "Math/UnrealMathUtility.h"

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
        FInputModeGameOnly Modo;
        Modo.SetConsumeCaptureMouseDown(false);

        Jugador->SetInputMode(Modo);
        Jugador->SetShowMouseCursor(false);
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

    SetActorHiddenInGame(false);
}

// MOVIMIENTO

void ABalaSelector::ControlarBala(float DeltaTime)
{
    APlayerController* Jugador = GetWorld()->GetFirstPlayerController();

    if (!Jugador) return;

    FVector Entrada = FVector::ZeroVector;

    // Controles WASD

    if (Jugador->IsInputKeyDown(EKeys::W))
        Entrada.X += 1;

    if (Jugador->IsInputKeyDown(EKeys::S))
        Entrada.X -= 1;

    if (Jugador->IsInputKeyDown(EKeys::A))
        Entrada.Y -= 1;

    if (Jugador->IsInputKeyDown(EKeys::D))
        Entrada.Y += 1;

    // Mantener la ultima direccion

    if (!Entrada.IsNearlyZero())
    {
        Direccion = Entrada.GetSafeNormal();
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