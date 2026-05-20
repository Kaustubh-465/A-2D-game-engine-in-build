#include "EntityFactory.h"
#include "Core/Logger.h"

namespace ECS
{
    static int nextPawnId = 1;

    entt::entity EntityFactory::SpawnColonist(WorldManager& world, float startX, float startY)
    {
        entt::entity entity = world.CreateEntity();

        Transform transform;
        transform.x = startX;
        transform.y = startY;
        world.GetRegistry().emplace<Transform>(entity, transform);

        Pawn pawn;
        pawn.pawnId = nextPawnId++;
        world.GetRegistry().emplace<Pawn>(entity, pawn);

        Speed speed;
        speed.value = 150.0f;
        world.GetRegistry().emplace<Speed>(entity, speed);

        Sprite sprite;
        sprite.textureId = "tex_colonist";
        sprite.srcRect = { 0.0f, 0.0f, static_cast<float>(FRAME_WIDTH), static_cast<float>(FRAME_HEIGHT) };
        sprite.width = FRAME_WIDTH;
        sprite.height = FRAME_HEIGHT;
        world.GetRegistry().emplace<Sprite>(entity, sprite);

        Animator animator;
        animator.currentFrame = 0;
        animator.numFrames = FRAMES_PER_ROW;
        animator.frameTime = 0.15f;
        animator.timeAccumulator = 0.0f;
        animator.frameWidth = FRAME_WIDTH;
        animator.frameHeight = FRAME_HEIGHT;
        animator.currentRow = 0;
        world.GetRegistry().emplace<Animator>(entity, animator);

        // Add box colon
        BoxCollider colonistCollider;
        colonistCollider.width = 40.0f;
        colonistCollider.height = 40.0f;
        colonistCollider.isStatic = false; // Colonists can move
        world.GetRegistry().emplace<BoxCollider>(entity, colonistCollider);

        Core::Logger::Get().Info(std::string("Spawned colonist #") + std::to_string(pawn.pawnId) +
                                  " at (" + std::to_string(startX) + ", " + std::to_string(startY) + ")");

        return entity;
    }

    entt::entity EntityFactory::SpawnResourceNode(WorldManager& world, float startX, float startY, ResourceType type)
    {
        entt::entity entity = world.CreateEntity();

        Transform transform;
        transform.x = startX;
        transform.y = startY;
        world.GetRegistry().emplace<Transform>(entity, transform);

        Sprite sprite;
        sprite.textureId = "tex_resources";
        sprite.width = FRAME_WIDTH;
        sprite.height = FRAME_HEIGHT;

        switch (type)
        {
        case ResourceType::Tree:
            sprite.srcRect = { 0.0f, 0.0f, static_cast<float>(FRAME_WIDTH), static_cast<float>(FRAME_HEIGHT) };
            break;
        case ResourceType::StoneBoulder:
            sprite.srcRect = { static_cast<float>(FRAME_WIDTH), 0.0f, static_cast<float>(FRAME_WIDTH), static_cast<float>(FRAME_HEIGHT) };
            break;
        }

        world.GetRegistry().emplace<Sprite>(entity, sprite);

        // Add box collider for resource node
        BoxCollider resourceCollider;
        resourceCollider.width = 64.0f;
        resourceCollider.height = 64.0f;
        resourceCollider.isStatic = true; // Resources don't move
        world.GetRegistry().emplace<BoxCollider>(entity, resourceCollider);

        Core::Logger::Get().Info(std::string("Spawned resource node at (") +
                                  std::to_string(startX) + ", " + std::to_string(startY) + ")");

        return entity;
    }
}
