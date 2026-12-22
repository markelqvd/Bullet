#include "Proyectil.h"
#include "MiHUD.h"
#include "PartidaSubsystem.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"
#include "Misc/App.h"

AProyectil::AProyectil()
{
	PrimaryActorTick.bCanEverTick = true;

	Colision = CreateDefaultSubobject<USphereComponent>(TEXT("Colision"));
	Colision->InitSphereRadius(8.0f);
	Colision->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	Colision->OnComponentHit.AddDynamic(this, &AProyectil::AlImpactar);
	RootComponent = Colision;

	CuerpoBala = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CuerpoBala"));
	CuerpoBala->SetupAttachment(RootComponent);
	CuerpoBala->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	CuerpoBala->SetRelativeRotation(FRotator(-90.0f, 0.0f, 0.0f));
	CuerpoBala->SetRelativeScale3D(FVector(0.10f, 0.10f, 0.42f));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CilindroAsset(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (CilindroAsset.Succeeded())
	{
		CuerpoBala->SetStaticMesh(CilindroAsset.Object);
	}

	PuntaBala = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PuntaBala"));
	PuntaBala->SetupAttachment(RootComponent);
	PuntaBala->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	PuntaBala->SetRelativeLocation(FVector(33.0f, 0.0f, 0.0f));
	PuntaBala->SetRelativeRotation(FRotator(-90.0f, 0.0f, 0.0f));
	PuntaBala->SetRelativeScale3D(FVector(0.10f, 0.10f, 0.24f));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> ConoAsset(TEXT("/Engine/BasicShapes/Cone.Cone"));
	if (ConoAsset.Succeeded())
	{
		PuntaBala->SetStaticMesh(ConoAsset.Object);
	}

	BrazoCamara = CreateDefaultSubobject<USpringArmComponent>(TEXT("BrazoCamara"));
	BrazoCamara->SetupAttachment(RootComponent);
	BrazoCamara->TargetArmLength = 130.0f;
	BrazoCamara->SocketOffset = FVector(0.0f, 0.0f, 22.0f);
	BrazoCamara->bDoCollisionTest = false;

	CamaraBala = CreateDefaultSubobject<UCameraComponent>(TEXT("CamaraBala"));
	CamaraBala->SetupAttachment(BrazoCamara);

	MovimientoProyectil = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("MovimientoProyectil"));
	MovimientoProyectil->UpdatedComponent = Colision;
	MovimientoProyectil->InitialSpeed = VelocidadBala;
	MovimientoProyectil->MaxSpeed = VelocidadBala;
	MovimientoProyectil->bRotationFollowsVelocity = true;
	MovimientoProyectil->ProjectileGravityScale = 0.0f;
}

void AProyectil::BeginPlay()
{
	Super::BeginPlay();

	if (GetOwner())
	{
		Colision->IgnoreActorWhenMoving(GetOwner(), true);
	}

	MovimientoProyectil->InitialSpeed = VelocidadBala;
	MovimientoProyectil->MaxSpeed = VelocidadBala;
	MovimientoProyectil->Velocity = GetActorForwardVector() * VelocidadBala;

	UltimaPosicion = GetActorLocation();
	DistanciaRecorrida = 0.0f;

	ActivarCamaraLenta();
}

void AProyectil::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (bCamaraLentaActiva && EndPlayReason == EEndPlayReason::Destroyed)
	{
		DesactivarCamaraLenta(true);
	}

	Super::EndPlay(EndPlayReason);
}

void AProyectil::ActivarCamaraLenta()
{
	if (!bCamaraLentaEnVuelo)
	{
		return;
	}

	const float Velocidad = FMath::Clamp(VelocidadMundoEnVuelo, 0.01f, 1.0f);
	UGameplayStatics::SetGlobalTimeDilation(GetWorld(), Velocidad);
	CustomTimeDilation = 1.0f / Velocidad;
	bCamaraLentaActiva = true;
}

void AProyectil::DesactivarCamaraLenta(bool bRestaurarMundo)
{
	CustomTimeDilation = 1.0f;

	if (bRestaurarMundo && bCamaraLentaActiva)
	{
		UGameplayStatics::SetGlobalTimeDilation(GetWorld(), 1.0f);
	}

	bCamaraLentaActiva = false;
}

void AProyectil::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (!PC) return;

	if (BrazoCamara)
	{
		BrazoCamara->SetWorldRotation(PC->GetControlRotation());
	}

	// Bala perdida: ha recorrido demasiado sin dar a ningun enemigo
	if (!bEnModoRedireccion && !bTerminada)
	{
		DistanciaRecorrida += FVector::Dist(GetActorLocation(), UltimaPosicion);
		UltimaPosicion = GetActorLocation();

		if (DistanciaRecorrida > DistanciaMaxima)
		{
			Fallar(TEXT("La bala se ha perdido sin alcanzar a nadie"));
		}
	}

	if (bEnModoRedireccion)
	{
		float DeltaReal = FApp::GetDeltaTime();
		TiempoRestante -= DeltaReal;

		AMiHUD* HUD = Cast<AMiHUD>(PC->GetHUD());
		if (HUD)
		{
			HUD->TiempoRestanteNorm = FMath::Clamp(TiempoRestante / DuracionApuntado, 0.0f, 1.0f);
		}

		if (PC->WasInputKeyJustPressed(EKeys::LeftMouseButton) || TiempoRestante <= 0.0f)
		{
			ConfirmarRedireccion();
		}
	}
}

void AProyectil::AlImpactar(UPrimitiveComponent* HitComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit)
{
	if (bTerminada || bEnModoRedireccion) return;
	if (!OtherActor || OtherActor == this || OtherActor == GetOwner()) return;
	if (EnemigosImpactados.Contains(OtherActor)) return;

	UPartidaSubsystem* Partida = GetWorld()->GetSubsystem<UPartidaSubsystem>();

	if (UPartidaSubsystem::EsActorEnemigo(OtherActor))
	{
		EnemigosImpactados.Add(OtherActor);

		// Que el cuerpo del enemigo no frene la bala al volver a dispararla
		Colision->IgnoreActorWhenMoving(OtherActor, true);

		const FVector Direccion = GetActorForwardVector();

		bool bQuedanEnemigos = true;
		if (Partida)
		{
			bQuedanEnemigos = Partida->EliminarEnemigo(OtherActor, Direccion);
		}
		else
		{
			OtherActor->Destroy();
		}

		if (bQuedanEnemigos)
		{
			if (IsValid(OtherActor) && !OtherActor->IsHidden())
			{
				OtherActor->SetActorHiddenInGame(true);
				OtherActor->Tags.AddUnique(TEXT("OcultoPorBala"));
			}

			IniciarModoRedireccion();
		}
		else
		{
			TerminarConExito();
		}
	}
	else if (!ManejarChoqueEscenario(Hit))
	{
		Fallar(TEXT("La bala ha chocado contra el escenario"));
	}
}

void AProyectil::TerminarConExito()
{
	DesactivarCamaraLenta(false);

	// Ultimo enemigo: la camara se aleja un poco para ver el impacto final
	bTerminada = true;
	MovimientoProyectil->StopMovementImmediately();
	BrazoCamara->TargetArmLength = 320.0f;
	BrazoCamara->SocketOffset = FVector(0.0f, 0.0f, 60.0f);
}

void AProyectil::Fallar(const FString& Motivo)
{
	if (bTerminada) return;

	bTerminada = true;
	MovimientoProyectil->StopMovementImmediately();
	DesactivarCamaraLenta(true);

	if (UPartidaSubsystem* Partida = GetWorld()->GetSubsystem<UPartidaSubsystem>())
	{
		Partida->NotificarFallo(Motivo);
	}
}

void AProyectil::IniciarModoRedireccion()
{
	bEnModoRedireccion = true;
	TiempoRestante = DuracionApuntado;

	MovimientoProyectil->StopMovementImmediately();
	DesactivarCamaraLenta(false);

	CuerpoBala->SetVisibility(false);
	PuntaBala->SetVisibility(false);

	BrazoCamara->TargetArmLength = 0.0f;
	BrazoCamara->SocketOffset = FVector::ZeroVector;

	UGameplayStatics::SetGlobalTimeDilation(GetWorld(), 0.0001f);

	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (PC)
	{
		PC->SetControlRotation(GetActorRotation());
		AMiHUD* HUD = Cast<AMiHUD>(PC->GetHUD());
		if (HUD)
		{
			HUD->bModoRedireccion = true;
			HUD->TiempoRestanteNorm = 1.0f;
		}
	}
}

void AProyectil::ConfirmarRedireccion()
{
	bEnModoRedireccion = false;

	for (AActor* Enemigo : EnemigosImpactados)
	{
		if (IsValid(Enemigo) && Enemigo->Tags.Contains(TEXT("OcultoPorBala")))
		{
			Enemigo->Tags.Remove(TEXT("OcultoPorBala"));
			Enemigo->SetActorHiddenInGame(false);
		}
	}

	UGameplayStatics::SetGlobalTimeDilation(GetWorld(), 1.0f);
	ActivarCamaraLenta();

	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (PC)
	{
		AMiHUD* HUD = Cast<AMiHUD>(PC->GetHUD());
		if (HUD)
		{
			HUD->bModoRedireccion = false;
		}

		FVector InicioRayo = CamaraBala->GetComponentLocation();
		FVector DireccionRayo = PC->GetControlRotation().Vector();
		FVector FinRayo = InicioRayo + (DireccionRayo * 10000.0f);

		FHitResult Impacto;
		FCollisionQueryParams Params;
		Params.AddIgnoredActor(this);
		if (GetOwner()) Params.AddIgnoredActor(GetOwner());
		Params.AddIgnoredActors(EnemigosImpactados);

		bool bHit = GetWorld()->LineTraceSingleByChannel(Impacto, InicioRayo, FinRayo, ECC_Visibility, Params);
		FVector PuntoObjetivo = bHit ? Impacto.ImpactPoint : FinRayo;

		FRotator NuevaRotacion = (PuntoObjetivo - GetActorLocation()).Rotation();
		SetActorRotation(NuevaRotacion);

		PC->SetControlRotation(NuevaRotacion);

		MovimientoProyectil->SetUpdatedComponent(Colision);
		MovimientoProyectil->Velocity = NuevaRotacion.Vector() * VelocidadBala;
	}

	CuerpoBala->SetVisibility(true);
	PuntaBala->SetVisibility(true);

	DistanciaRecorrida = 0.0f;
	UltimaPosicion = GetActorLocation();

	BrazoCamara->TargetArmLength = 130.0f;
	BrazoCamara->SocketOffset = FVector(0.0f, 0.0f, 22.0f);
}