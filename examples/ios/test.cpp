#include <Q-Tip/QTip.h>
#include <Q-Tip/QTipMain.h>

#include <cmath>
#include <vector>

using namespace QTip;

namespace
{
    constexpr float PI = 3.14159265358979323846f;

    struct Particle
    {
        float angle;
        float radius;
        float speed;
        float size;
        Color color;
    };

    float sine(float value)
    {
        return std::sin(value);
    }

    float cosine(float value)
    {
        return std::cos(value);
    }
}

int main(int argc, char* argv[])
{
    Window window("Q-Tip Particle Playground", 390, 844);

    if (!window.isOpen())
        return 1;

    std::vector<Particle> particles;

    const Color background{12, 15, 25, 255};
    const Color panel{23, 28, 43, 255};
    const Color lime{184, 255, 92, 255};
    const Color blue{85, 145, 255, 255};
    const Color purple{165, 105, 255, 255};
    const Color white{240, 245, 255, 255};

    for (int i = 0; i < 48; ++i)
    {
        const float angle = (2.0f * PI * i) / 48.0f;

        particles.push_back({
            angle,
            75.0f + static_cast<float>((i * 37) % 95),
            0.25f + static_cast<float>(i % 5) * 0.08f,
            2.0f + static_cast<float>(i % 4),
            i % 3 == 0 ? lime : (i % 3 == 1 ? blue : purple)
        });
    }

    float time = 0.0f;

    while (!window.shouldClose())
    {
        QTipRuntime::fetchEvents();

        const float width = window.width();
        const float height = window.height();

        Input& input = window.input();

        time += 1.0f / 60.0f;

        const float centerX = width * 0.5f;
        const float centerY = height * 0.48f;

        const bool touching = input.mouseButtonDown(MouseButton::Left);

        float pointerX = input.mouseX();
        float pointerY = input.mouseY();

        if (pointerX == 0.0f && pointerY == 0.0f)
        {
            pointerX = centerX;
            pointerY = centerY;
        }

        // Background
        window->setRenderColor(background);
        window->clear();

        // Subtle background grid
        window->setRenderColor({30, 38, 55, 255});

        for (float x = 20.0f; x < width; x += 32.0f)
            window->renderRect({x, 0.0f, 1.0f, height});

        for (float y = 0.0f; y < height; y += 32.0f)
            window->renderRect({0.0f, y, width, 1.0f});

        // Header
        window->setRenderColor(lime);
        window->renderRoundedRect({24.0f, 35.0f, 34.0f, 5.0f}, 2);

        window->setRenderColor(white);
        window->renderRoundedRect({24.0f, 55.0f, 150.0f, 5.0f}, 2);

        window->setRenderColor({125, 140, 165, 255});
        window->renderRoundedRect({24.0f, 68.0f, 95.0f, 3.0f}, 1);

        // Status indicator
        window->setRenderColor(lime);
        window->renderCircle({{width - 37.0f, 48.0f}, 5.0f});

        window->setRenderColor({45, 55, 70, 255});
        window->renderRoundedRect({
            width - 95.0f, 37.0f, 42.0f, 22.0f
        }, 10);

        // Main playground panel
        window->setRenderColor(panel);
        window->renderRoundedRect({
            18.0f, 105.0f, width - 36.0f, height - 220.0f
        }, 24);

        // Playground border
        window->setRenderColor({48, 60, 82, 255});
        window->renderRoundedRect({
            18.0f, 105.0f, width - 36.0f, height - 220.0f
        }, 24);

        // Orbit rings
        for (int i = 0; i < 3; ++i)
        {
            const float radius = 65.0f + i * 42.0f;

            window->setRenderColor({
                static_cast<unsigned char>(45 + i * 10),
                static_cast<unsigned char>(75 + i * 8),
                static_cast<unsigned char>(105 + i * 12),
                255
            });

            window->renderCircle({
                {centerX, centerY},
                radius
            }, false);
        }

        // Particles
        for (Particle& particle : particles)
        {
            particle.angle += particle.speed / 60.0f;

            float x = centerX + cosine(particle.angle) * particle.radius;
            float y = centerY + sine(particle.angle) * particle.radius;

            // Attract particles towards the pointer while touching.
            if (touching)
            {
                const float dx = pointerX - x;
                const float dy = pointerY - y;

                x += dx * 0.035f;
                y += dy * 0.035f;
            }

            window->setRenderColor(particle.color);
            window->renderCircle({
                {x, y},
                particle.size
            });
        }

        // Central glowing core
        const float pulse = 1.0f + sine(time * 3.0f) * 0.08f;

        window->setRenderColor({35, 75, 65, 255});
        window->renderCircle({
            {centerX, centerY},
            39.0f * pulse
        });

        window->setRenderColor({65, 130, 95, 255});
        window->renderCircle({
            {centerX, centerY},
            27.0f * pulse
        });

        window->setRenderColor(lime);
        window->renderCircle({
            {centerX, centerY},
            15.0f * pulse
        });

        window->setRenderColor(white);
        window->renderCircle({
            {centerX, centerY},
            5.0f
        });

        // Pointer interaction
        if (touching)
        {
            window->setRenderColor({255, 110, 125, 255});
            window->renderCircle({
                {pointerX, pointerY},
                24.0f
            }, false);

            window->setRenderColor({255, 110, 125, 100});
            window->renderCircle({
                {pointerX, pointerY},
                5.0f
            });
        }

        // Bottom information panel
        window->setRenderColor(panel);
        window->renderRoundedRect({
            18.0f, height - 95.0f, width - 36.0f, 65.0f
        }, 18);

        // Three decorative indicators
        window->setRenderColor(lime);
        window->renderCircle({
            {42.0f, height - 62.0f}, 5.0f
        });

        window->setRenderColor(blue);
        window->renderCircle({
            {width * 0.5f, height - 62.0f}, 5.0f
        });

        window->setRenderColor(purple);
        window->renderCircle({
            {width - 42.0f, height - 62.0f}, 5.0f
        });

        // Indicator bars
        window->setRenderColor({65, 80, 105, 255});
        window->renderRoundedRect({
            55.0f, height - 65.0f, 48.0f, 5.0f
        }, 2);

        window->renderRoundedRect({
            width * 0.5f + 13.0f, height - 65.0f, 48.0f, 5.0f
        }, 2);

        window->renderRoundedRect({
            width - 103.0f, height - 65.0f, 48.0f, 5.0f
        }, 2);

        // Footer
        window->setRenderColor({100, 115, 140, 255});
        window->renderRoundedRect({
            width * 0.5f - 30.0f, height - 15.0f, 60.0f, 3.0f
        }, 2);

        window->present();
    }

    return 0;
}
