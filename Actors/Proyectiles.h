#pragma once
#include "Core/Actor.h" //Metemos el fichero Actor.h para poder usar sus parámetros como un molde para crear nuestro propio actor, Proyectil.

namespace Engine 
{
	//Creo una clase "Proyectil" que hereda de Actor.
	class Proyectiles : public Actor
	{
		//Esta parte será pública, por lo que cualquiera podrá acceder a todo lo que se encuentre dentro de ella.
	public:
		// La dirección se pasa como const& : la tiene quien crea el proyectil (el tanque),
		// así que solo la LEEMOS (const) sin copiarla (&). Luego se guarda en Direction.
		Proyectiles(const Vector2& InDirection, float InSpeed);
		void OnTick(float DeltaTime) override; //Hacemos que tenga lógica propia en cada frame.

	//Por otro lado, creamos una parte privada, donde el proyectil guardará su dirección y el valor que tenga su velocidad.
	private:		
		Vector2 Direction;
		float Speed;
	};
}