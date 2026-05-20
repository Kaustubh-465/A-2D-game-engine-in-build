#include "AnimationSystem.h"

namespace ECS
{
    AnimationSystem& AnimationSystem::Get()
    {
        static AnimationSystem instance;
        return instance;
    }

    void AnimationSystem::Update(entt::registry& registry, float deltaTime)
    {
        auto view = registry.view<Sprite, Animator>();

        for (auto entity : view)
        {
            auto& sprite = view.get<Sprite>(entity);
            auto& animator = view.get<Animator>(entity);

            animator.timeAccumulator += deltaTime;

            if (animator.timeAccumulator >= animator.frameTime)
            {
                animator.timeAccumulator -= animator.frameTime;
                animator.currentFrame = (animator.currentFrame + 1) % animator.numFrames;

                sprite.srcRect.x = static_cast<float>(animator.currentFrame * animator.frameWidth);
                sprite.srcRect.y = static_cast<float>(animator.currentRow * animator.frameHeight);
                sprite.srcRect.w = static_cast<float>(animator.frameWidth);
                sprite.srcRect.h = static_cast<float>(animator.frameHeight);
            }
        }
    }
}
