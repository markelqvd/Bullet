#include "ProyectilExplosivo.h"
#include "PartidaSubsystem.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PrimitiveComponent.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Particles/ParticleSystem.h"
#include "Sound/SoundBase.h"
#include "Engine/World.h"
#include "Engine/OverlapResult.h"
#include "DrawDebugHelpers.h"

AProyectilExplosivo::AProyectilExplosivo()
{
	NombreBala = TEXT("Explosiva");
}

void AProyectilExplosivo::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (bExplotada || bTerminada || bEnModoRedireccion)
	{
		return;
	}

	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (PC && PC->WasInputKeyJustPressed(EKeys::Q))
	{
		Explotar();
	}
}

FString AProyectilExplosivo::GetAyudaExtra() const
{
	return bExplotada ? FString() : TEXT("Q: explotar");
}

bool AProyectilExplosivo::ManejarChoqueEscenario(const FHitResult& Hit)
{
	if (bExplotarAlChocar && !bExplotada)
	{
		Explotar();
		return true;
	}
	return false;
}

bool AProyectilExplosivo::HayLineaDeVision(const FVector& Centro, const AActor* Objetivo) const
{
	FHitResult Impacto;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(LineaExplosion), false, this);
	if (GetOwner())
	{
		Params.AddIgnoredActor(GetOwner());
	}

	const bool bChoca = GetWorld()->LineTraceSingleByChannel(
		Impacto, Centro, Objetivo->GetActorLocation(), ECC_Visibility, Params);

	return !bChoca || Impacto.GetActor() == Objetivo;
}

void AProyectilExplosivo::Explotar()
{
	if (bExplotada || bTerminada)
	{
		return;
	}
	bExplotada = true;

	UWorld* Mundo = GetWorld();
	const FVector Centro = GetActorLocation();

	MovimientoProyectil->StopMovementImmediately();
	CuerpoBala->SetVisibility(false);
	PuntaBala->SetVisibility(false);

	if (EfectoExplosion)
	{
		UGameplayStatics::SpawnEmitterAtLocation(Mundo, EfectoExplosion, Centro);
	}
#if ENABLE_DRAW_DEBUG
	else
	{
		DrawDebugSphere(Mundo, Centro, RadioExplosion, 24, FColor::Orange, false, 1.5f, 0, 3.0f);
	}
#endif

	if (SonidoExplosion)
	{
		UGameplayStatics::PlaySoundAtLocation(this, SonidoExplosion, Centro);
	}

	TArray<FOverlapResult> Solapes;
	FCollisionQueryParams ParamsSolape(SCENE_QUERY_STAT(EmpujeExplosion), false, this);
	Mundo->OverlapMultiByObjectType(Solapes, Centro, FQuat::Identity,
		FCollisionObjectQueryParams(FCollisionObjectQueryParams::AllDynamicObjects),
		FCollisionShape::MakeSphere(RadioExplosion), ParamsSolape);

	for (const FOverlapResult& Solape : Solapes)
	{
		UPrimitiveComponent* Componente = Solape.GetComponent();
		if (Componente && Componente->IsSimulatingPhysics())
		{
			Componente->AddRadialImpulse(Centro, RadioExplosion, FuerzaEmpuje, RIF_Linear, true);
		}
	}

	UPartidaSubsystem* Partida = Mundo->GetSubsystem<UPartidaSubsystem>();
	if (!Partida)
	{
		SetLifeSpan(2.0f);
		return;
	}

	TArray<AActor*> Vivos;
	Partida->GetListaEnemigosVivos(Vivos);

	for (AActor* Enemigo : Vivos)
	{
		if (!IsValid(Enemigo))
		{
			continue;
		}

		const FVector Posicion = Enemigo->GetActorLocation();
		if (FVector::Dist(Centro, Posicion) > RadioExplosion)
		{
			continue;
		}

		if (bNecesitaLineaDeVision && !HayLineaDeVision(Centro, Enemigo))
		{
			continue;
		}

		EnemigosImpactados.Add(Enemigo);
		Partida->EliminarEnemigo(Enemigo, (Posicion - Centro).GetSafeNormal());
	}

	if (Partida->GetEnemigosVivos() > 0)
	{
		Fallar(TEXT("La explosion no ha alcanzado a todos los enemigos"));
	}
	else
	{
		TerminarConExito();
	}
}
