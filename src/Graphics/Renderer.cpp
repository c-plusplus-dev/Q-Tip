//
// Created by Ayaan on 2026-08-23.
//

#include <Q-Tip/Graphics/Renderer.h>
#include <cmath>
#include <limits>
#include <utility>
#include <Q-Tip/Graphics/Texture.h>
#include <SDL3/SDL.h>
#include "../include/Helpers.h"
#include <Q-Tip/Logger/Log.h>
#include "earcut.hpp"
#include "Q-Tip/QTipRuntime.h"
#include "Q-Tip/Graphics/RenderTexture.h"
#include "Q-Tip/Mods/ModLoader/ModLoader.h"
#include "Q-Tip/Window/Window.h"


namespace mapbox::util {

    // Register Index 0 (X)
    template <>
    struct nth<0, QTip::Point> {
        static double get(const QTip::Point& p) { return p.x; };
    };

    // Register Index 1 (Y)
    template <>
    struct nth<1, QTip::Point> {
        static double get(const QTip::Point& p) { return p.y; };
    };

}


QTIP_CODE_BEGIN

namespace {
    void drawCircleOutline(
        SDL_Renderer* renderer,
        float centerX,
        float centerY,
        float radius
    ) {
        if (!renderer || !std::isfinite(centerX) || !std::isfinite(centerY) ||
            !std::isfinite(radius) || radius < 0.0f) {
            return;
        }

        float x = radius;
        float y = 0.0f;
        float decision = 1.0f - x;

        while (y <= x) {
            SDL_RenderPoint(renderer, centerX + x, centerY + y);
            SDL_RenderPoint(renderer, centerX + y, centerY + x);
            SDL_RenderPoint(renderer, centerX - y, centerY + x);
            SDL_RenderPoint(renderer, centerX - x, centerY + y);
            SDL_RenderPoint(renderer, centerX - x, centerY - y);
            SDL_RenderPoint(renderer, centerX - y, centerY - x);
            SDL_RenderPoint(renderer, centerX + y, centerY - x);
            SDL_RenderPoint(renderer, centerX + x, centerY - y);

            y += 1.0f;

            if (decision < 0.0f) {
                decision += 2.0f * y + 1.0f;
            } else {
                x -= 1.0f;
                decision += 2.0f * (y - x) + 1.0f;
            }
        }
    }

    std::vector<int> triangulatePolygon(
        const std::vector<Vertex>& vertices
    ) {
        std::vector<std::vector<Point>> rings(1);

        rings[0].reserve(vertices.size());

        for (const Vertex& vertex : vertices) {
            rings[0].push_back(vertex.position);
        }

        const auto earcutIndices = mapbox::earcut<uint32_t>(rings);

        return {
            earcutIndices.begin(),
            earcutIndices.end()
        };
    }
}

Renderer::Renderer(SDL_Window* window) {
    if (!window) return;

    _renderer = SDL_CreateGPURenderer(nullptr, window);

    if (!_renderer) {
        const std::string gpuError = SDL_GetError();

        QTipLog(
            fmt(
                "SDL GPU renderer initialization failed: %s. "
                "Falling back to SDL renderer.",
                gpuError.c_str()
            ),
            LOG_WARNING
        );

        _renderer = SDL_CreateRenderer(window, nullptr);

        if (!_renderer) {
            QTipRuntime::reportError(
                "Oh no!",
                "The application has encountered an error that may leave the application in an unusable state. "
                "Please contact the creator of the application.",
                ErrorLevel::Fatal
            );
            return;
        }
    }

    SDL_SetDefaultTextureScaleMode(
        _renderer,
        SDL_SCALEMODE_NEAREST
    );
}

Renderer::~Renderer() {
    destroy();
}

Renderer::Renderer(Renderer&& other) noexcept
    : _renderer(other._renderer),
      _renderTargetStack(std::move(other._renderTargetStack)),
      _currentClip(other._currentClip),
      _clipStack(std::move(other._clipStack)),
      _mode(other._mode),
      _blendStack(std::move(other._blendStack)),
      _window(other._window) {
    other._renderer = nullptr;
    other._window = nullptr;
    other._currentClip = {};
    other._mode = RenderBlendMode::None;
}

Renderer& Renderer::operator=(Renderer&& other) noexcept {
    if (this == &other) {
        return *this;
    }

    destroy();

    _renderer = other._renderer;
    _renderTargetStack = std::move(other._renderTargetStack);
    _currentClip = other._currentClip;
    _clipStack = std::move(other._clipStack);
    _mode = other._mode;
    _blendStack = std::move(other._blendStack);
    _window = other._window;

    other._renderer = nullptr;
    other._window = nullptr;
    other._currentClip = {};
    other._mode = RenderBlendMode::None;

    return *this;
}

void Renderer::destroy() {
    if (_renderer) {
        SDL_DestroyRenderer(_renderer);
        _renderer = nullptr;
    }

    _window = nullptr;
    _renderTargetStack.clear();
    _currentClip = {};
    _clipStack.clear();
    _mode = RenderBlendMode::None;
    _blendStack.clear();
}

Renderer::operator SDL_Renderer*() const {
    return _renderer;
}

void Renderer::clear() {
    SDL_RenderClear(_renderer);
}

void Renderer::present()
{
    if (!_renderer)
        return;

    if (_window)
        ModLoader::beforePresent(*_window);

    SDL_RenderPresent(_renderer);

    if (!_window ||
        _window->_fpsDuration <= Window::Duration::zero() ||
        _window->_frameBegin == Window::TimePoint{}) {
        return;
    }

    const auto elapsed = Window::SteadyClock::now() - _window->_frameBegin;

    if (elapsed >= _window->_fpsDuration)
        return;

    const auto remaining = _window->_fpsDuration - elapsed;
    const auto remainingNanoseconds =
        std::chrono::duration_cast<std::chrono::nanoseconds>(remaining);

    if (remainingNanoseconds > std::chrono::nanoseconds::zero()) {
        SDL_DelayNS(static_cast<Uint64>(remainingNanoseconds.count()));
    }
}

void Renderer::setRenderColor(Color color) {
    SDL_SetRenderDrawColor(_renderer, color.r, color.g, color.b, color.a);
}

void Renderer::renderPoint(Point p) {
    SDL_RenderPoint(_renderer, p.x, p.y);
}

void Renderer::renderLine(Line line) {
    SDL_RenderLine(_renderer, line.start.x, line.start.y, line.end.x, line.end.y);
}

void Renderer::renderThickLine(Line line, float thickness, bool rounded_edges) {
    if (!_renderer || !std::isfinite(thickness) || thickness <= 0.0f)
        return;

    if (!std::isfinite(line.start.x) || !std::isfinite(line.start.y) ||
        !std::isfinite(line.end.x) || !std::isfinite(line.end.y)) {
        return;
    }

    DrawThickLine(_renderer, line.start.x, line.start.y, line.end.x, line.end.y, thickness);

    if (rounded_edges) {
        const float radius = thickness / 2.0f;
        renderCircle({line.start, radius});
        renderCircle({line.end, radius});
    }
}

void Renderer::renderRect(Rect rect, bool filled) {
    SDL_FRect sdlRect = rect;

    if (filled)
        SDL_RenderFillRect(_renderer, &sdlRect);
    else
        SDL_RenderRect(_renderer, &sdlRect);
}

void Renderer::renderRoundedRect(Rect rect, int radius) {
    SDL_FRect sdlRect = rect;
    DrawRoundedRect(_renderer, &sdlRect, radius);
}

void Renderer::renderCircle(Circle circle, bool filled) {
    if (!_renderer || !std::isfinite(circle.radius) || circle.radius < 0.0f)
        return;

    if (filled) {
        DrawCircle(_renderer, circle.center.x, circle.center.y, circle.radius);
        return;
    }

    drawCircleOutline(
        _renderer,
        circle.center.x,
        circle.center.y,
        circle.radius
    );
}

void Renderer::renderTriangle(Triangle triangle, bool filled) {
    if (!_renderer)
        return;

    if (!filled) {
        renderLine({triangle.a, triangle.b});
        renderLine({triangle.b, triangle.c});
        renderLine({triangle.c, triangle.a});
        return;
    }

    SDL_Vertex verts[3];
    float r = 0.0f, g = 0.0f, b = 0.0f, a = 0.0f;

    if (!SDL_GetRenderDrawColorFloat(_renderer, &r, &g, &b, &a))
        return;

    verts[0] = {{triangle.a.x, triangle.a.y}, {r, g, b, a}, {0, 0}};
    verts[1] = {{triangle.b.x, triangle.b.y}, {r, g, b, a}, {0, 0}};
    verts[2] = {{triangle.c.x, triangle.c.y}, {r, g, b, a}, {0, 0}};
    SDL_RenderGeometry(_renderer, nullptr, verts, 3, nullptr, 0);
}

void Renderer::renderPolygon(Polygon polygon, bool filled)
{
    if (polygon.points.size() < 3)
        return;

    if (!filled) {
        for (size_t i = 0; i < polygon.points.size(); ++i) {
            const Point& a = polygon.points[i];
            const Point& b = polygon.points[(i + 1) % polygon.points.size()];

            renderLine({a, b});
        }

        return;
    }

    std::vector<std::vector<Point>> rings = {
        polygon.points
    };

    const auto indices = mapbox::earcut<uint32_t>(rings);

    for (size_t i = 0; i < indices.size(); i += 3) {
        const Point& a = polygon.points[indices[i]];
        const Point& b = polygon.points[indices[i + 1]];
        const Point& c = polygon.points[indices[i + 2]];

        renderTriangle({a, b, c});
    }
}

void Renderer::renderGeometry(
    const std::vector<Vertex>& vertices,
    const Texture* texture
) {
    if (vertices.size() < 3)
        return;

    const auto indices = triangulatePolygon(vertices);

    renderGeometry(vertices, indices, texture);
}

void Renderer::renderGeometry(
    const std::vector<Vertex>& vertices,
    const std::vector<int>& indices,
    const Texture* texture
) {
    if (!_renderer || vertices.size() < 3 ||
        vertices.size() > static_cast<std::size_t>(std::numeric_limits<int>::max()) ||
        indices.size() > static_cast<std::size_t>(std::numeric_limits<int>::max())) {
        return;
    }

    if (indices.empty()) {
        if (vertices.size() % 3 != 0)
            return;
    } else {
        if (indices.size() % 3 != 0)
            return;

        for (const int index : indices) {
            if (index < 0 || static_cast<std::size_t>(index) >= vertices.size())
                return;
        }
    }

    if (texture &&
        (!texture->isValid() ||
         SDL_GetRendererFromTexture(texture->nativeHandle()) != _renderer)) {
        return;
    }

    std::vector<SDL_Vertex> sdlVertices;
    sdlVertices.reserve(vertices.size());

    for (const Vertex& vertex : vertices) {
        sdlVertices.push_back({
            {vertex.position.x, vertex.position.y},
            {
                static_cast<float>(vertex.color.r) / 255.0f,
                static_cast<float>(vertex.color.g) / 255.0f,
                static_cast<float>(vertex.color.b) / 255.0f,
                static_cast<float>(vertex.color.a) / 255.0f
            },
            {vertex.uv.x, vertex.uv.y}
        });
    }

    SDL_RenderGeometry(
        _renderer,
        texture ? texture->nativeHandle() : nullptr,
        sdlVertices.data(),
        static_cast<int>(sdlVertices.size()),
        indices.empty() ? nullptr : indices.data(),
        static_cast<int>(indices.size())
    );
}

void Renderer::renderText(const Font& font, const char* text, float x, float y, Color color) {
    setBlendMode(RenderBlendMode::None);
    ::renderText(font, _renderer, text, color, x, y);
    resetBlendMode();
}

void Renderer::renderTextCentered(const Font& font, const char* text, float x, float y, Color color) {
    setBlendMode(RenderBlendMode::None);
    ::renderTextCentered(font, _renderer, text, color, x, y);
    resetBlendMode();
}

void Renderer::renderTexture(Texture& texture, Rect srcRect, Rect dstRect) {
    if (!_renderer || !texture.isValid() ||
        SDL_GetRendererFromTexture(texture.nativeHandle()) != _renderer) {
        return;
    }

    SDL_FRect src;
    SDL_FRect dst;
    SDL_FRect* srcPtr = nullptr;
    SDL_FRect* dstPtr = nullptr;
    if (srcRect != Rect::zero) {
        src = srcRect;
        srcPtr = &src;
    }
    if (dstRect != Rect::zero) {
        dst = dstRect;
        dstPtr = &dst;
    }
    SDL_RenderTexture(
        _renderer,
        texture.nativeHandle(),
        srcPtr,
        dstPtr
    );
}

void Renderer::setTarget(RenderTexture& renderTarget) {
    if (!_renderer || !renderTarget.isValid() ||
        SDL_GetRendererFromTexture(renderTarget.nativeHandle()) != _renderer) {
        return;
    }

    _renderTargetStack.push_back(SDL_GetRenderTarget(_renderer));
    SDL_SetRenderTarget(_renderer, renderTarget.nativeHandle());
}

void Renderer::resetTarget() {
    if (_renderTargetStack.empty()) {
        return;
    }

    SDL_SetRenderTarget(_renderer, _renderTargetStack.back());
    _renderTargetStack.pop_back();
}

void Renderer::setClip(const Rect& clipRect) {
    _clipStack.push_back(_currentClip);

    if (_currentClip.enabled) {
        _currentClip.rect = _currentClip.rect.intersection(clipRect);
    } else {
        _currentClip.rect = clipRect;
        _currentClip.enabled = true;
    }

    SDL_Rect rect{
        static_cast<int>(_currentClip.rect.origin.x),
        static_cast<int>(_currentClip.rect.origin.y),
        static_cast<int>(_currentClip.rect.size.x),
        static_cast<int>(_currentClip.rect.size.y)
    };

    SDL_SetRenderClipRect(_renderer, &rect);
}

void Renderer::resetClip() {
    if (_clipStack.empty()) {
        return;
    }

    _currentClip = _clipStack.back();
    _clipStack.pop_back();

    if (_currentClip.enabled) {
        SDL_Rect rect{
            static_cast<int>(_currentClip.rect.origin.x),
            static_cast<int>(_currentClip.rect.origin.y),
            static_cast<int>(_currentClip.rect.size.x),
            static_cast<int>(_currentClip.rect.size.y)
        };

        SDL_SetRenderClipRect(_renderer, &rect);
    } else {
        SDL_SetRenderClipRect(_renderer, nullptr);
    }
}

void Renderer::setBlendMode(RenderBlendMode mode) {
    _blendStack.push_back(_mode);
    _mode = mode;
    SDL_SetRenderDrawBlendMode(_renderer, static_cast<SDL_BlendMode>(mode));
}

void Renderer::resetBlendMode() {
    if (_blendStack.empty()) {
        return;
    }

    _mode = _blendStack.back();
    SDL_SetRenderDrawBlendMode(_renderer, static_cast<SDL_BlendMode>(_mode));
    _blendStack.pop_back();
}

QTIP_CODE_END
