#pragma once

#include "Core/Actor.h"

#include <memory>
#include <string>

namespace sf
{
    class Font; //Declaro sf::Font aquí porque solo la uso dentro de un shared_ptr.
}

namespace Engine
{
    class TextRenderComponent;

    //[CAMBIO TANQUES] Actor propio (extra de texto en pantalla), solo existe en el cliente: el HUD.
    //Root -> Hud -> ScoreLabel (marcador, arriba), CenterLabel (avisos grandes como "te han dado" o el ganador) e InfoLabel (quién eres y los controles, abajo).
    //Cada línea es un actor hijo con su TextRenderComponent, porque en Odin un componente se dibuja donde está su actor y yo necesitaba los textos en sitios distintos.
    //No decide nada, solo enseña lo que le dice el GameMode cuando llega un mensaje del servidor.
    class Hud : public Actor
    {
    public:
        //El shared_ptr lo recibo por valor porque el Hud se lo queda para sus textos (por valor + std::move, que es lo que pide el enunciado para lo que se guarda).
        explicit Hud(std::shared_ptr<const sf::Font> InFont);

        void SetScoreLine(const std::string& Utf8Text);
        void SetInfoLine(const std::string& Utf8Text);
        void SetCenterMessage(const std::string& Utf8Text); //Con un texto vacío ("") se quita el mensaje.

    private:
        //Crea un hijo con un texto en Position y me devuelve su componente.
        TextRenderComponent* AddLabel(std::string InName, const Vector2& Position, unsigned int CharacterSize, const std::shared_ptr<const sf::Font>& InFont);

        //Punteros que no son dueños: los componentes son de los actores hijos y esos hijos son del Hud, así que viven lo mismo que él.
        TextRenderComponent* ScoreText = nullptr;
        TextRenderComponent* CenterText = nullptr;
        TextRenderComponent* InfoText = nullptr;
    };
}
