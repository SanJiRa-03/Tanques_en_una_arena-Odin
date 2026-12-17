#include "Actors/Hud.h"
#include "Components/TextRenderComponent.h"

namespace Engine
{
    namespace
    {
        // Las lineas de arriba y abajo van centradas SOBRE las paredes del borde (20 px de
        // grosor), asi nunca tapan el juego. El aviso grande, en el centro de la arena.
        const Vector2 ScorePosition{ 400.0f, 9.0f };
        const Vector2 CenterPosition{ 400.0f, 230.0f };
        const Vector2 InfoPosition{ 400.0f, 589.0f };

        constexpr unsigned int SmallTextSize = 16;
        constexpr unsigned int BigTextSize = 36;
    }

    Hud::Hud(std::shared_ptr<const sf::Font> InFont)
        : Actor("Hud")
    {
        ScoreText = AddLabel("ScoreLabel", ScorePosition, SmallTextSize, InFont);
        CenterText = AddLabel("CenterLabel", CenterPosition, BigTextSize, InFont);
        InfoText = AddLabel("InfoLabel", InfoPosition, SmallTextSize, InFont);
    }

    TextRenderComponent* Hud::AddLabel(std::string InName, const Vector2& Position, unsigned int CharacterSize, const std::shared_ptr<const sf::Font>& InFont)
    {
        // Un Actor generico basta: toda su "personalidad" es el componente de texto.
        std::unique_ptr<Actor> Label = std::make_unique<Actor>(std::move(InName));
        Label->GetTransform().SetPosition(Position);

        // Cada componente guarda su PROPIA copia del shared_ptr (la fuente vive mientras haga falta).
        TextRenderComponent& Text = Label->AddComponent<TextRenderComponent>(InFont, CharacterSize);
        AddChild(std::move(Label));
        return &Text;
    }

    void Hud::SetScoreLine(const std::string& Utf8Text)
    {
        ScoreText->SetText(Utf8Text);
    }

    void Hud::SetInfoLine(const std::string& Utf8Text)
    {
        InfoText->SetText(Utf8Text);
    }

    void Hud::SetCenterMessage(const std::string& Utf8Text)
    {
        CenterText->SetText(Utf8Text);
    }
}
