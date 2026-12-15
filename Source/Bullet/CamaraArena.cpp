
#include "CamaraArena.h"
#include "PersonajeShooter.h"
#include "Camera/CameraComponent.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "DrawDebugHelpers.h"
#include "EngineUtils.h"
#include "Engine/StaticMeshActor.h"
#include "Components/StaticMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "Materials/MaterialInterface.h"
#include "Materials/Material.h"

ACamaraArena::ACamaraArena()
{
    PrimaryActorTick.bCanEverTick = true;

    // Ejecutar despues de que el personaje se haya movido en este frame
    PrimaryActorTick.TickGroup = TG_PostPhysics;

    // Sin franjas negras
    if (GetCameraComponent())
    {
        GetCameraComponent()->bConstrainAspectRatio = false;
    }
}

void ACamaraArena::BeginPlay()
{
    Super::BeginPlay();

    // Por defecto, la posicion donde se coloca el actor es el centro del circulo
    Centro = GetActorLocation();

    // Intentar detectar el circulo automaticamente a partir de los suelos
    // con materiales "ZonaInterior" (verde) y "ZonaExterior" (azul)
    UStaticMeshComponent* SueloInterior = nullptr;
    UStaticMeshComponent* SueloExterior = nullptr;

    for (TActorIterator<AActor> It(GetWorld()); It; ++It)
    {
        TArray<UStaticMeshComponent*> Comps;
        It->GetComponents<UStaticMeshComponent>(Comps);

        for (UStaticMeshComponent* Comp : Comps)
        {
            for (int32 i = 0; i < Comp->GetNumMaterials(); ++i)
            {
                UMaterialInterface* Mat = Comp->GetMaterial(i);
                if (!Mat) continue;

                FString Nombre = Mat->GetName();
                if (UMaterial* Base = Mat->GetMaterial())
                {
                    Nombre += TEXT(" ") + Base->GetName();
                }

                if (Nombre.Contains(TEXT("ZonaInterior"))) SueloInterior = Comp;
                else if (Nombre.Contains(TEXT("ZonaExterior"))) SueloExterior = Comp;
            }
        }
    }

    if (SueloInterior && SueloExterior)
    {
        const FBoxSphereBounds BInt = SueloInterior->Bounds;
        const FBoxSphereBounds BExt = SueloExterior->Bounds;

        // Centro en la parte superior del suelo verde
        Centro = BInt.Origin;
        Centro.Z = BInt.Origin.Z + BInt.BoxExtent.Z;

        // Margen para que la capsula del personaje no se salga visualmente
        float Margen = 40.0f;
        if (ACharacter* Jugador = UGameplayStatics::GetPlayerCharacter(this, 0))
        {
            if (UCapsuleComponent* Capsula = Jugador->GetCapsuleComponent())
            {
                Margen = Capsula->GetScaledCapsuleRadius();
            }
        }

        RadioInterior = BInt.BoxExtent.X + Margen;
        RadioExterior = BExt.BoxExtent.X - Margen;

        UE_LOG(LogTemp, Log, TEXT("CamaraArena: centro %s, radios %.0f - %.0f"),
            *Centro.ToString(), RadioInterior, RadioExterior);
    }
    else
    {
        UE_LOG(LogTemp, Warning, TEXT("CamaraArena: no se encontraron los suelos ZonaInterior/ZonaExterior (int=%d ext=%d). Uso posicion del actor y radios del editor."),
            SueloInterior != nullptr, SueloExterior != nullptr);
    }
}

void ACamaraArena::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    ACharacter* Jugador = UGameplayStatics::GetPlayerCharacter(this, 0);
    if (!Jugador) return;

    LimitarJugador(Jugador);
    ActualizarCamara(Jugador, DeltaSeconds);

    if (bDibujarLimites)
    {
        const FVector CentroDibujo = Centro + FVector(0, 0, 5);
        DrawDebugCircle(GetWorld(), CentroDibujo, RadioInterior, 96, FColor::Yellow,
            false, -1.0f, 0, 4.0f, FVector(1, 0, 0), FVector(0, 1, 0), false);
        DrawDebugCircle(GetWorld(), CentroDibujo, RadioExterior, 96, FColor::Red,
            false, -1.0f, 0, 4.0f, FVector(1, 0, 0), FVector(0, 1, 0), false);
    }
}

void ACamaraArena::LimitarJugador(ACharacter* Jugador)
{
    const FVector Pos = Jugador->GetActorLocation();

    FVector Offset = Pos - Centro;
    Offset.Z = 0.0f;

    const float Distancia = Offset.Size();
    const FVector Direccion = Distancia > KINDA_SMALL_NUMBER
        ? Offset / Distancia
        : FVector(1, 0, 0);

    const float DistanciaLimitada = FMath::Clamp(Distancia, RadioInterior, RadioExterior);

    if (!FMath::IsNearlyEqual(Distancia, DistanciaLimitada))
    {
        // Devolver al jugador al borde del anillo (manteniendo su altura)
        FVector NuevaPos = Centro + Direccion * DistanciaLimitada;
        NuevaPos.Z = Pos.Z;
        Jugador->SetActorLocation(NuevaPos);

        // Quitar la velocidad que le empuja fuera del anillo
        if (UCharacterMovementComponent* Movimiento = Jugador->GetCharacterMovement())
        {
            const float VelRadial = FVector::DotProduct(Movimiento->Velocity, Direccion);
            const bool bSaliendoPorFuera = Distancia > RadioExterior && VelRadial > 0.0f;
            const bool bSaliendoPorDentro = Distancia < RadioInterior && VelRadial < 0.0f;

            if (bSaliendoPorFuera || bSaliendoPorDentro)
            {
                Movimiento->Velocity -= Direccion * VelRadial;
            }
        }
    }
}

void ACamaraArena::ActualizarCamara(ACharacter* Jugador, float DeltaSeconds)
{
    APlayerController* PC = Cast<APlayerController>(Jugador->GetController());
    if (!PC) return;

    // Asignar esta camara como vista del jugador (una vez que ya tiene pawn)
    if (!bVistaAsignada)
    {
        bPrimerFrame = true;
        ColocarCamara(Jugador, PC, DeltaSeconds, false);
        PC->SetViewTarget(this);
        bVistaAsignada = true;
        ModoVista = EModoVistaArena::Arena;
    }

    // Modo que toca segun el estado del personaje.
    // Se decide con nuestro propio estado y no con PC->GetViewTarget(), porque durante
    // una transicion (blend) el view target "oficial" sigue siendo el antiguo.
    EModoVistaArena ModoDeseado = EModoVistaArena::Arena;
    if (APersonajeShooter* Shooter = Cast<APersonajeShooter>(Jugador))
    {
        if (Shooter->bBalaDisparada)
        {
            ModoDeseado = EModoVistaArena::Bala;
        }
        else if (Shooter->bApuntando)
        {
            ModoDeseado = EModoVistaArena::Apuntado;
        }
    }

    if (ModoDeseado != ModoVista)
    {
        switch (ModoDeseado)
        {
        case EModoVistaArena::Apuntado:
            PC->SetViewTargetWithBlend(Jugador, TransicionApuntado, VTBlend_Cubic);
            break;

        case EModoVistaArena::Arena:
            // Colocar la camara en su sitio antes de volver a ella
            bPrimerFrame = true;
            ColocarCamara(Jugador, PC, DeltaSeconds, false);
            PC->SetViewTargetWithBlend(this, TransicionArena, VTBlend_Cubic);
            break;

        case EModoVistaArena::Bala:
            // El personaje ya ha pasado la vista a la bala al disparar
            break;
        }

        ModoVista = ModoDeseado;
    }

    const bool bModoArena = ModoVista == EModoVistaArena::Arena;

    // Bloquear el "Look" normal del personaje mientras usamos esta camara
    if (bModoArena && !bLookBloqueado)
    {
        PC->SetIgnoreLookInput(true);
        bLookBloqueado = true;
    }
    else if (!bModoArena && bLookBloqueado)
    {
        PC->SetIgnoreLookInput(false);
        bLookBloqueado = false;
    }

    if (bModoArena)
    {
        ColocarCamara(Jugador, PC, DeltaSeconds, true);
    }
}

void ACamaraArena::ColocarCamara(ACharacter* Jugador, APlayerController* PC, float DeltaSeconds, bool bLeerRaton)
{
    // ---------- Entrada de raton / mando ----------
    if (bLeerRaton && !PC->IsPaused())
    {
        float RatonX = 0.0f, RatonY = 0.0f;
        PC->GetInputMouseDelta(RatonX, RatonY);

        float StickX = 0.0f, StickY = 0.0f;
        PC->GetInputAnalogStickState(EControllerAnalogStick::CAS_RightStick, StickX, StickY);

        float EntradaX = RatonX * SensibilidadRaton + StickX * SensibilidadMando * DeltaSeconds;
        float EntradaY = RatonY * SensibilidadRaton + StickY * SensibilidadMando * DeltaSeconds;

        if (bInvertirX) EntradaX = -EntradaX;
        if (bInvertirY) EntradaY = -EntradaY;

        // El desvio se queda donde lo deje el jugador, dentro de los margenes
        DesvioLateral = FMath::Clamp(DesvioLateral - EntradaX, -MargenLateral, MargenLateral);
        DesvioVertical = FMath::Clamp(DesvioVertical + EntradaY, -MargenVertical, MargenVertical);
    }

    // ---------- Posicion de la camara ----------
    const FVector Pivote = Jugador->GetActorLocation() + FVector(0, 0, AlturaPivoteJugador);

    FVector Direccion = Pivote - Centro;
    Direccion.Z = 0.0f;
    Direccion = Direccion.GetSafeNormal(KINDA_SMALL_NUMBER, FVector(1, 0, 0));

    // Girar alrededor del jugador segun el desvio lateral
    Direccion = Direccion.RotateAngleAxis(DesvioLateral, FVector::UpVector);

    const float Inclinacion = FMath::DegreesToRadians(
        FMath::Clamp(InclinacionBase + DesvioVertical, -5.0f, 80.0f));

    // Detras del personaje (en la linea centro -> personaje) y un poco por encima
    FVector PosObjetivo = Pivote
        + Direccion * DistanciaDetras * FMath::Cos(Inclinacion)
        + FVector::UpVector * DistanciaDetras * FMath::Sin(Inclinacion);

    // Desplazar al lado para que el personaje no tape el centro (vista sobre el hombro)
    const FVector Adelante = -Direccion;
    const FVector Derecha = FVector::CrossProduct(FVector::UpVector, Adelante).GetSafeNormal();
    PosObjetivo += Derecha * DesplazamientoHombro;

    FVector NuevaPos = PosObjetivo;
    if (!bPrimerFrame && Suavizado > 0.0f)
    {
        NuevaPos = FMath::VInterpTo(GetActorLocation(), PosObjetivo, DeltaSeconds, Suavizado);
    }
    bPrimerFrame = false;

    // Mirar siempre hacia el centro (un poco hacia abajo)
    const FVector PuntoMira = Centro + FVector(0, 0, AlturaPuntoMira);
    FRotator NuevaRot = (PuntoMira - NuevaPos).Rotation();
    NuevaRot.Pitch -= InclinacionMirada;

    SetActorLocationAndRotation(NuevaPos, NuevaRot);

    // El movimiento WASD del personaje es relativo a esta camara
    // (W = hacia el centro, A/D = rodear el circulo).
    // Al empezar a apuntar, la primera persona sale mirando hacia el centro.
    PC->SetControlRotation(FRotator(0.0f, NuevaRot.Yaw, 0.0f));
}
