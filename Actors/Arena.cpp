#include "Actors/Arena.h"
#include "Actors/Wall.h"
#include "Components/ColliderComponent.h"
#include "Core/Collision.h"

#include <memory>

namespace Engine
{
    namespace
    {
        // Medidas de la arena (la ventana del cliente es de 800 x 600).
        constexpr float ArenaWidth = 800.0f;
        constexpr float ArenaHeight = 600.0f;
        constexpr float WallThickness = 20.0f;

        // Obstaculos del centro: una barra horizontal y dos pilares verticales. Dan juego a los
        // rebotes (puedes esconderte detras y disparar a banda).
        constexpr float BlockLength = 150.0f;
        constexpr float BlockThickness = 24.0f;
        constexpr float PillarOffsetX = 190.0f; // distancia de cada pilar al centro

        // Distancia de los puntos de aparicion a las esquinas.
        constexpr float SpawnMargin = 80.0f;

        const sf::Color WallColor(110, 110, 130);
    }

    Arena::Arena()
        : Actor("Arena")
    {
        const float HalfWidth = ArenaWidth / 2.0f;
        const float HalfHeight = ArenaHeight / 2.0f;
        const float HalfThickness = WallThickness / 2.0f;

        // Bordes (la posicion es el CENTRO de cada pared, relativa a la Arena).
        AddWall("WallTop", { HalfWidth, HalfThickness }, { ArenaWidth, WallThickness });
        AddWall("WallBottom", { HalfWidth, ArenaHeight - HalfThickness }, { ArenaWidth, WallThickness });
        AddWall("WallLeft", { HalfThickness, HalfHeight }, { WallThickness, ArenaHeight });
        AddWall("WallRight", { ArenaWidth - HalfThickness, HalfHeight }, { WallThickness, ArenaHeight });

        // Obstaculos.
        AddWall("BlockCenter", { HalfWidth, HalfHeight }, { BlockLength, BlockThickness });
        AddWall("BlockLeft", { HalfWidth - PillarOffsetX, HalfHeight }, { BlockThickness, BlockLength });
        AddWall("BlockRight", { HalfWidth + PillarOffsetX, HalfHeight }, { BlockThickness, BlockLength });

        // Cuatro esquinas: arriba-izquierda, abajo-derecha, arriba-derecha, abajo-izquierda.
        // El orden alterna lados para que los dos primeros jugadores empiecen enfrentados.
        SpawnPoints = {
            Vector2{ SpawnMargin, SpawnMargin },
            Vector2{ ArenaWidth - SpawnMargin, ArenaHeight - SpawnMargin },
            Vector2{ ArenaWidth - SpawnMargin, SpawnMargin },
            Vector2{ SpawnMargin, ArenaHeight - SpawnMargin } };
    }

    void Arena::AddWall(std::string InName, const Vector2& InPosition, const Vector2& InSize)
    {
        std::unique_ptr<Wall> NewWall = std::make_unique<Wall>(std::move(InName), InSize, WallColor);
        NewWall->GetTransform().SetPosition(InPosition);

        // AddChild cede la propiedad (std::move) y devuelve un raw pointer NO propietario.
        Walls.push_back(AddChild(std::move(NewWall)));
    }

    Vector2 Arena::ResolveCircle(const Vector2& Center, float Radius) const
    {
        Vector2 Result = Center;
        Vector2 IgnoredNormal; // Aqui solo nos interesa la posicion corregida.

        for (const Wall* CurrentWall : Walls)
        {
            const ColliderComponent& Box = CurrentWall->GetCollider();
            PushCircleOutOfBox(Result, Radius, Box.GetCenter(), Box.GetHalfSize(), IgnoredNormal);
        }

        return Result;
    }

    bool Arena::BounceCircle(Vector2& InOutCenter, Vector2& InOutVelocity, float Radius) const
    {
        bool bBounced = false;

        for (const Wall* CurrentWall : Walls)
        {
            const ColliderComponent& Box = CurrentWall->GetCollider();
            Vector2 Normal;
            if (!PushCircleOutOfBox(InOutCenter, Radius, Box.GetCenter(), Box.GetHalfSize(), Normal))
            {
                continue;
            }

            // Solo reflejamos si la bala iba HACIA la pared (velocidad contra la normal). Si ya
            // se alejaba, reflejar la volveria a meter dentro.
            if (InOutVelocity.Dot(Normal) < 0.0f)
            {
                InOutVelocity = Reflect(InOutVelocity, Normal);
                bBounced = true;
            }
        }

        return bBounced;
    }

    const std::array<Vector2, 4>& Arena::GetSpawnPoints() const
    {
        return SpawnPoints;
    }

    Vector2 Arena::GetCenter() const
    {
        return GetWorldPosition() + Vector2{ ArenaWidth / 2.0f, ArenaHeight / 2.0f };
    }
}
