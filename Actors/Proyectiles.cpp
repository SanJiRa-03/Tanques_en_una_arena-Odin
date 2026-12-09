#include "Actors/Proyectiles.h"
#include "Components/CircleRenderComponent.h"

namespace Engine 
{
	namespace //Namespace sin nombre para que el contenido dentro del mismo sea privado.
	{
		//Variable constante para el radio del proyectil.
		//No hacemos lo mismo con Speed, para poder cambiar las velocidades de los proyectiles, dependiendo de si queremos un arma rápida y otra lenta por ejemplo.
		constexpr float ProyectilRadius = 8.0f;
	}

	//Clase::Constructor():Hereda de la clase Actor que le proporcionará poder poner el nombre. 
	//Separados por comas indicamos en qué variabes se guarda cada parámetro.
	Proyectiles::Proyectiles(const Vector2& InDirection, float InSpeed)
		: Actor("Proyectiles")
		, Direction(InDirection)
		, Speed(InSpeed)
	{
		//Dibujamos en el mundo el proyectil, que será un círculo, le pasamos sus parámetros (radio y color)
		AddComponent<CircleRenderComponent>(ProyectilRadius, sf::Color::Red);
	}

	//En cada tick, el proyectil se desplazará dependiendo de su dirección y a la velocidad que le dieron al crearlo.
	void Proyectiles::OnTick(float DeltaTime)
	{
		//Guardamos los valores resultantes, lo cual formará nuestro desplazamiento del proyectil.
		const Vector2 Displacement = Direction * Speed * DeltaTime;
		GetTransform().Translate(Displacement); //"Cogemos" el transform de nuestro objeto y le sumamos el desplazamiento que hemos calculado previamente.
	}
}