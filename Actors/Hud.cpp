#include "Actors/Hud.h"
#include "Components/TextRenderComponent.h"

namespace Engine
{
    namespace
    {
        //Las líneas de arriba y abajo van encima de las paredes del borde (miden 20 px), así no tapan el juego. El aviso grande va en el centro.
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
        //Me vale un Actor normal: lo único que tiene es el texto, así que no hice una clase para cada línea.
        std::unique_ptr<Actor> Label = std::make_unique<Actor>(std::move(InName));
        Label->GetTransform().SetPosition(Position);

        //Cada componente se queda su copia del shared_ptr, y la fuente sigue viva mientras algún texto la use.
        TextRenderComponent& Text = Label->AddComponent<TextRenderComponent>(InFont, CharacterSize);
        AddChild(std::move(Label)); //El Hud pasa a ser el dueño de esta línea.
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
