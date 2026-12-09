#include "Actors/Proyectiles.h"

namespace Engine 
{
	Proyectiles::Proyectiles(Vector2& InDireccion, float InSpeed)
		: Actor("Proyectil")
		, Direction(InDirection)
		, Speed(InSpeed)
	{
	}

	void Proyectil::OnTick(float DeltaTime)
	{
		
	}
}