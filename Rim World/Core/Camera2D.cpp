#include "Camera2D.h"

#include <algorithm>

namespace Core
{
    Camera2D::Camera2D()
        : m_x(0.0f)
        , m_y(0.0f)
        , m_zoom(1.0f)
        , m_panSpeed(400.0f)
        , m_zoomSpeed(1.0f)
        , m_boundsMinX(0.0f)
        , m_boundsMinY(0.0f)
        , m_boundsMaxX(0.0f)
        , m_boundsMaxY(0.0f)
        , m_hasBounds(false)
    {
    }

    void Camera2D::Update(float deltaTime, float screenWidth, float screenHeight)
    {
        const bool* keys = SDL_GetKeyboardState(nullptr);
        if (!keys)
            return;

        float moveSpeed = m_panSpeed * deltaTime;

        if (keys[SDL_SCANCODE_W] || keys[SDL_SCANCODE_UP])
        {
            m_y -= moveSpeed;
        }
        if (keys[SDL_SCANCODE_S] || keys[SDL_SCANCODE_DOWN])
        {
            m_y += moveSpeed;
        }
        if (keys[SDL_SCANCODE_A] || keys[SDL_SCANCODE_LEFT])
        {
            m_x -= moveSpeed;
        }
        if (keys[SDL_SCANCODE_D] || keys[SDL_SCANCODE_RIGHT])
        {
            m_x += moveSpeed;
        }

        float zoomDelta = m_zoomSpeed * deltaTime;
        if (keys[SDL_SCANCODE_EQUALS] || keys[SDL_SCANCODE_KP_PLUS])
        {
            m_zoom = std::min(m_zoom + zoomDelta, 4.0f);
        }
        if (keys[SDL_SCANCODE_MINUS] || keys[SDL_SCANCODE_KP_MINUS])
        {
            m_zoom = std::max(m_zoom - zoomDelta, 0.25f);
        }

        ClampToBounds(screenWidth, screenHeight);
    }

    float Camera2D::GetX() const
    {
        return m_x;
    }

    float Camera2D::GetY() const
    {
        return m_y;
    }

    float Camera2D::GetZoom() const
    {
        return m_zoom;
    }

    void Camera2D::SetPosition(float x, float y)
    {
        m_x = x;
        m_y = y;
    }

    void Camera2D::SetZoom(float zoom)
    {
        m_zoom = std::clamp(zoom, 0.25f, 4.0f);
    }

    SDL_FRect Camera2D::WorldToScreen(const SDL_FRect& worldRect, float screenWidth, float screenHeight) const
    {
        SDL_FRect screenRect;
        screenRect.x = (worldRect.x - m_x + screenWidth * 0.5f / m_zoom) * m_zoom;
        screenRect.y = (worldRect.y - m_y + screenHeight * 0.5f / m_zoom) * m_zoom;
        screenRect.w = worldRect.w * m_zoom;
        screenRect.h = worldRect.h * m_zoom;
        return screenRect;
    }

    SDL_FPoint Camera2D::ScreenToWorld(float screenX, float screenY, float screenWidth, float screenHeight) const
    {
        SDL_FPoint worldPoint;
        worldPoint.x = (screenX / m_zoom) + m_x - screenWidth * 0.5f / m_zoom;
        worldPoint.y = (screenY / m_zoom) + m_y - screenHeight * 0.5f / m_zoom;
        return worldPoint;
    }

    void Camera2D::GetVisibleBounds(float& outMinX, float& outMinY, float& outMaxX, float& outMaxY,
                                    float screenWidth, float screenHeight) const
    {
        float halfW = (screenWidth * 0.5f) / m_zoom;
        float halfH = (screenHeight * 0.5f) / m_zoom;

        outMinX = m_x - halfW;
        outMinY = m_y - halfH;
        outMaxX = m_x + halfW;
        outMaxY = m_y + halfH;
    }

    void Camera2D::SetBounds(float minX, float minY, float maxX, float maxY, float screenWidth, float screenHeight)
    {
        m_boundsMinX = minX;
        m_boundsMinY = minY;
        m_boundsMaxX = maxX;
        m_boundsMaxY = maxY;
        m_hasBounds = true;

        ClampToBounds(screenWidth, screenHeight);
    }

    void Camera2D::ClampToBounds(float screenWidth, float screenHeight)
    {
        if (!m_hasBounds)
            return;

        float halfW = (screenWidth * 0.5f) / m_zoom;
        float halfH = (screenHeight * 0.5f) / m_zoom;

        float minCenterX = m_boundsMinX + halfW;
        float maxCenterX = m_boundsMaxX - halfW;
        float minCenterY = m_boundsMinY + halfH;
        float maxCenterY = m_boundsMaxY - halfH;

        if (minCenterX > maxCenterX)
        {
            m_x = (m_boundsMinX + m_boundsMaxX) * 0.5f;
        }
        else
        {
            m_x = std::clamp(m_x, minCenterX, maxCenterX);
        }

        if (minCenterY > maxCenterY)
        {
            m_y = (m_boundsMinY + m_boundsMaxY) * 0.5f;
        }
        else
        {
            m_y = std::clamp(m_y, minCenterY, maxCenterY);
        }
    }
}
