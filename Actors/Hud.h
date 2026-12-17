#pragma once

#include "Core/Actor.h"

#include <memory>
#include <string>

namespace sf
{
    class Font;
}

namespace Engine
{
    class TextRenderComponent;

    // ACTOR PROPIO (extra "texto en pantalla"), SOLO EN EL CLIENTE: el HUD.
    //
    //   Root
    //    `- Hud
    //        |- ScoreLabel   (marcador, sobre la pared de arriba)
    //        |- CenterLabel  (avisos grandes: "te han dado", ganador...)
    //        `- InfoLabel    (quien eres y los controles, sobre la pared de abajo)
    //
    // Cada linea es un actor hijo con su TextRenderComponent, porque un componente se dibuja en
    // la posicion de su actor: para tener textos en sitios distintos hacen falta actores distintos.
    //
    // No decide NADA: el GameMode le dice que mostrar cuando llega un mensaje del servidor.
    class Hud : public Actor
    {
    public:
        explicit Hud(std::shared_ptr<const sf::Font> InFont);

        void SetScoreLine(const std::string& Utf8Text);
        void SetInfoLine(const std::string& Utf8Text);
        void SetCenterMessage(const std::string& Utf8Text); // "" = sin mensaje

    private:
        // Crea un hijo con un texto en Position y devuelve su componente.
        TextRenderComponent* AddLabel(std::string InName, const Vector2& Position, unsigned int CharacterSize, const std::shared_ptr<const sf::Font>& InFont);

        // Raw pointers NO propietarios: los componentes los poseen los actores hijos, que a su
        // vez posee el Hud. Viven lo mismo que el Hud.
        TextRenderComponent* ScoreText = nullptr;
        TextRenderComponent* CenterText = nullptr;
        TextRenderComponent* InfoText = nullptr;
    };
}
