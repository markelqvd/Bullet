#include "RegistroIntentosSubsystem.h"

int32 URegistroIntentosSubsystem::SumarIntento(const FString& Nivel)
{
	int32& Intentos = IntentosPorNivel.FindOrAdd(Nivel);
	++Intentos;
	return Intentos;
}

int32 URegistroIntentosSubsystem::GetIntentos(const FString& Nivel) const
{
	const int32* Intentos = IntentosPorNivel.Find(Nivel);
	return Intentos ? *Intentos : 0;
}

void URegistroIntentosSubsystem::ReiniciarIntentos(const FString& Nivel)
{
	IntentosPorNivel.Remove(Nivel);
}
