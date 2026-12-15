#include "PersonajeShooter.h"
#include "Proyectil.h"
#include "ProyectilRebote.h"
#include "ProyectilExplosivo.h"
#include "MiHUD.h"
#include "PartidaSubsystem.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
#include "Components/InputComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/PlayerController.h"

APersonajeShooter::APersonajeShooter()
{
	PrimaryActorTick.bCanEverTick = false;

	CamaraPrimeraPersona = CreateDefaultSubobject<UCameraComponent>(TEXT("CamaraPrimeraPersona"));
	CamaraPrimeraPersona->SetupAttachment(GetMesh(), TEXT("head"));
	CamaraPrimeraPersona->SetRelativeLocation(FVector(0.0f, 15.0f, 0.0f));
	CamaraPrimeraPersona->bUsePawnControlRotation = true;
	CamaraPrimeraPersona->SetActive(false);

	TiposDeBala.Add(AProyectil::StaticClass());
	TiposDeBala.Add(AProyectilRebote::StaticClass());
	TiposDeBala.Add(AProyectilExplosivo::StaticClass());
}

void APersonajeShooter::BeginPlay()
{
	Super::BeginPlay();

	DetenerApuntado();
}

void APersonajeShooter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	PlayerInputComponent->BindKey(EKeys::RightMouseButton, IE_Pressed, this, &APersonajeShooter::IniciarApuntado);
	PlayerInputComponent->BindKey(EKeys::RightMouseButton, IE_Released, this, &APersonajeShooter::DetenerApuntado);
	PlayerInputComponent->BindKey(EKeys::LeftMouseButton, IE_Pressed, this, &APersonajeShooter::Disparar);

	// Pausa (P o Esc; en el editor Esc cierra el PIE, usa P) y reinicio rapido (R)
	PlayerInputComponent->BindKey(EKeys::P, IE_Pressed, this, &APersonajeShooter::PulsarPausa).bExecuteWhenPaused = true;
	PlayerInputComponent->BindKey(EKeys::Escape, IE_Pressed, this, &APersonajeShooter::PulsarPausa).bExecuteWhenPaused = true;
	PlayerInputComponent->BindKey(EKeys::R, IE_Pressed, this, &APersonajeShooter::PulsarReiniciar);

	PlayerInputComponent->BindKey(EKeys::One, IE_Pressed, this, &APersonajeShooter::SeleccionarBala1);
	PlayerInputComponent->BindKey(EKeys::Two, IE_Pressed, this, &APersonajeShooter::SeleccionarBala2);
	PlayerInputComponent->BindKey(EKeys::Three, IE_Pressed, this, &APersonajeShooter::SeleccionarBala3);
}

void APersonajeShooter::SeleccionarBala1() { SeleccionarBala(0); }
void APersonajeShooter::SeleccionarBala2() { SeleccionarBala(1); }
void APersonajeShooter::SeleccionarBala3() { SeleccionarBala(2); }

void APersonajeShooter::SeleccionarBala(int32 Indice)
{
	if (bBalaDisparada || !TiposDeBala.IsValidIndex(Indice) || !TiposDeBala[Indice])
	{
		return;
	}
	IndiceBala = Indice;
}

TSubclassOf<AProyectil> APersonajeShooter::GetClaseBalaActual() const
{
	if (TiposDeBala.IsValidIndex(IndiceBala) && TiposDeBala[IndiceBala])
	{
		return TiposDeBala[IndiceBala];
	}
	return AProyectil::StaticClass();
}

FString APersonajeShooter::GetNombreBalaActual() const
{
	const TSubclassOf<AProyectil> Clase = GetClaseBalaActual();
	const AProyectil* PorDefecto = Clase ? Clase->GetDefaultObject<AProyectil>() : nullptr;
	return PorDefecto ? PorDefecto->NombreBala : FString(TEXT("Normal"));
}

void APersonajeShooter::PulsarPausa()
{
	if (UPartidaSubsystem* Partida = GetWorld()->GetSubsystem<UPartidaSubsystem>())
	{
		Partida->AlternarPausa();
	}
}

void APersonajeShooter::PulsarReiniciar()
{
	UPartidaSubsystem* Partida = GetWorld()->GetSubsystem<UPartidaSubsystem>();
	if (Partida && Partida->GetEstado() != EEstadoPartida::Inactiva)
	{
		Partida->Reiniciar();
	}
}

void APersonajeShooter::BloquearMovimiento(bool bBloquear)
{
	if (bBloquear == bMovimientoBloqueado) return;

	APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC) return;

	// SetIgnoreMoveInput funciona como contador: por eso guardamos el estado
	PC->SetIgnoreMoveInput(bBloquear);
	bMovimientoBloqueado = bBloquear;

	if (bBloquear && GetCharacterMovement())
	{
		GetCharacterMovement()->StopMovementImmediately();
	}
}

void APersonajeShooter::IniciarApuntado()
{
	if (bBalaDisparada) return;

	UPartidaSubsystem* Partida = GetWorld()->GetSubsystem<UPartidaSubsystem>();
	if (Partida && (Partida->GetEstado() == EEstadoPartida::Victoria || Partida->GetEstado() == EEstadoPartida::Derrota || Partida->EstaEnPausa()))
	{
		return;
	}

	bApuntando = true;
	BloquearMovimiento(true);

	TArray<UCameraComponent*> Camaras;
	GetComponents<UCameraComponent>(Camaras);
	for (UCameraComponent* Cam : Camaras)
	{
		if (Cam != CamaraPrimeraPersona)
		{
			Cam->SetActive(false);
		}
	}

	if (CamaraPrimeraPersona)
	{
		CamaraPrimeraPersona->SetActive(true);
	}

	if (GetMesh())
	{
		GetMesh()->SetOwnerNoSee(true);
	}

	APlayerController* PC = Cast<APlayerController>(GetController());
	if (PC)
	{
		AMiHUD* HUD = Cast<AMiHUD>(PC->GetHUD());
		if (HUD) HUD->bEstaApuntando = true;
	}
}

void APersonajeShooter::DetenerApuntado()
{
	if (bBalaDisparada) return;

	bApuntando = false;
	BloquearMovimiento(false);

	if (CamaraPrimeraPersona)
	{
		CamaraPrimeraPersona->SetActive(false);
	}

	TArray<UCameraComponent*> Camaras;
	GetComponents<UCameraComponent>(Camaras);
	for (UCameraComponent* Cam : Camaras)
	{
		if (Cam != CamaraPrimeraPersona)
		{
			Cam->SetActive(true);
		}
	}

	if (GetMesh())
	{
		GetMesh()->SetOwnerNoSee(false);
	}

	APlayerController* PC = Cast<APlayerController>(GetController());
	if (PC)
	{
		AMiHUD* HUD = Cast<AMiHUD>(PC->GetHUD());
		if (HUD) HUD->bEstaApuntando = false;
	}
}

void APersonajeShooter::Disparar()
{
	if (!bApuntando || bBalaDisparada) return;

	APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC) return;

	bBalaDisparada = true;
	bApuntando = false;

	AMiHUD* HUD = Cast<AMiHUD>(PC->GetHUD());
	if (HUD) HUD->bEstaApuntando = false;

	if (GetMesh())
	{
		GetMesh()->SetOwnerNoSee(false);
	}

	APlayerCameraManager* CamaraMgr = PC->PlayerCameraManager;
	if (!CamaraMgr) return;

	FVector InicioRayo = CamaraMgr->GetCameraLocation();
	FVector DireccionRayo = CamaraMgr->GetActorForwardVector();
	FVector FinRayo = InicioRayo + (DireccionRayo * 10000.0f);

	FHitResult Impacto;
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(this);

	bool bHit = GetWorld()->LineTraceSingleByChannel(Impacto, InicioRayo, FinRayo, ECC_Visibility, Params);
	FVector PuntoObjetivo = bHit ? Impacto.ImpactPoint : FinRayo;

	FVector OrigenBala = InicioRayo + (DireccionRayo * 60.0f);
	FRotator RotacionBala = (PuntoObjetivo - OrigenBala).Rotation();

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;

	UClass* Clase = GetClaseBalaActual();
	AProyectil* Bala = GetWorld()->SpawnActor<AProyectil>(Clase, OrigenBala, RotacionBala, SpawnParams);
	if (Bala)
	{
		PC->SetControlRotation(RotacionBala);
		PC->SetViewTarget(Bala);

		if (UPartidaSubsystem* Partida = GetWorld()->GetSubsystem<UPartidaSubsystem>())
		{
			Partida->NotificarDisparo();
		}
	}
	else
	{
		// No se ha podido crear la bala: volver al estado normal
		bBalaDisparada = false;
		DetenerApuntado();
	}
}