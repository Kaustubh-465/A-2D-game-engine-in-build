#pragma once

#include <SDL3/SDL.h>

namespace Core
{
    class Camera2D
    {
    public:
        Camera2D();

        void Update(float deltaTime, float screenWidth, float screenHeight);

        float GetX() const;
        float GetY() const;
        float GetZoom() const;

        void SetPosition(float x, float y);
        void SetZoom(float zoom);

        void SetBounds(float minX, float minY, float maxX, float maxY, float screenWidth, float screenHeight);
        void ClampToBounds(float screenWidth, float screenHeight);

        // World-to-screen conversion (camera position is world center of viewport)
        SDL_FRect WorldToScreen(const SDL_FRect& worldRect, float screenWidth, float screenHeight) const;

        // Screen-to-world conversion
        SDL_FPoint ScreenToWorld(float screenX, float screenY, float screenWidth, float screenHeight) const;

        // Get the visible world bounds for frustum culling
        void GetVisibleBounds(float& outMinX, float& outMinY, float& outMaxX, float& outMaxY,
                              float screenWidth, float screenHeight) const;

    private:
        float m_x;
        float m_y;
        float m_zoom;

        float m_panSpeed;
        float m_zoomSpeed;

        float m_boundsMinX;
        float m_boundsMinY;
        float m_boundsMaxX;
        float m_boundsMaxY;
        bool m_hasBounds;
    };
}
