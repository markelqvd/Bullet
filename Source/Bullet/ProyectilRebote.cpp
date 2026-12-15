#include "ProyectilRebote.h"
#include "GameFramework/ProjectileMovementComponent.h"

AProyectilRebote::AProyectilRebote()
{
	NombreBala = TEXT("Rebote");

	MovimientoProyectil->bShouldBounce = true;
	MovimientoProyectil->Bounciness = Elasticidad;
	MovimientoProyectil->Friction = 0.0f;
	MovimientoProyectil->BounceVelocityStopSimulatingThreshold = 0.0f;
}

void AProyectilRebote::BeginPlay()
{
	Super::BeginPlay();

	MovimientoProyectil->Bounciness = Elasticidad;
}

bool AProyectilRebote::ManejarChoqueEscenario(const FHitResult& Hit)
{
	if (RebotesHechos >= RebotesMaximos)
	{
		return false;
	}

	++RebotesHechos;
	return true;
}

FString AProyectilRebote::GetAyudaExtra() const
{
	return FString::Printf(TEXT("Rebotes restantes: %d"), FMath::Max(0, RebotesMaximos - RebotesHechos));
}
