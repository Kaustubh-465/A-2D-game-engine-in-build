#include "CollisionSystem.h"
#include "WorldManager.h"
#include "Components.h"
#include "Core/Logger.h"

#include <entt/entt.hpp>
#include <algorithm>
#include <cmath>

namespace ECS
{
    void CollisionSystem::Update(WorldManager& world, float deltaTime)
    {
        auto& registry = world.GetRegistry();
        
        // Create a view of entities with Transform and BoxCollider
        auto view = registry.view<Transform, BoxCollider>();
        
        // Convert view to vector for easier iteration
        std::vector<entt::entity> entities;
        for (auto entity : view)
        {
            entities.push_back(entity);
        }
        
        // Check all pairs for collisions
        for (size_t i = 0; i < entities.size(); i++)
        {
            entt::entity entityA = entities[i];
            Transform& transformA = registry.get<Transform>(entityA);
            BoxCollider& colliderA = registry.get<BoxCollider>(entityA);
            
            // Skip if entity has no meaningful size
            if (colliderA.width <= 0 || colliderA.height <= 0)
                continue;
                
            // Calculate AABB for entity A
            float leftA = transformA.x;
            float rightA = transformA.x + colliderA.width;
            float topA = transformA.y;
            float bottomA = transformA.y + colliderA.height;
            
            for (size_t j = i + 1; j < entities.size(); j++)
            {
                entt::entity entityB = entities[j];
                Transform& transformB = registry.get<Transform>(entityB);
                BoxCollider& colliderB = registry.get<BoxCollider>(entityB);
                
                // Skip if entity has no meaningful size
                if (colliderB.width <= 0 || colliderB.height <= 0)
                    continue;
                    
                // Calculate AABB for entity B
                float leftB = transformB.x;
                float rightB = transformB.x + colliderB.width;
                float topB = transformB.y;
                float bottomB = transformB.y + colliderB.height;
                
                // Check for AABB overlap
                bool collision = 
                    leftA < rightB &&
                    rightA > leftB &&
                    topA < bottomB &&
                    bottomA > topB;
                
                if (collision)
                {
                    // Handle collision based on static/dynamic nature
                    bool staticA = colliderA.isStatic;
                    bool staticB = colliderB.isStatic;
                    
                    // Calculate overlap amounts
                    float overlapLeft = rightA - leftB;
                    float overlapRight = rightB - leftA;
                    float overlapTop = bottomA - topB;
                    float overlapBottom = bottomB - topA;
                    
                    // Find minimum translation vector
                    float minOverlapX = std::min(overlapLeft, overlapRight);
                    float minOverlapY = std::min(overlapTop, overlapBottom);
                    
                    // Determine collision axis (smallest overlap)
                    if (std::abs(minOverlapX) < std::abs(minOverlapY))
                    {
                        // Horizontal collision
                        if (minOverlapX < 0) minOverlapX = -minOverlapX; // Make positive for penetration depth
                        
                        if (!staticA && !staticB)
                        {
                            // Both dynamic - push equally apart
                            float pushX = minOverlapX * 0.5f;
                            transformA.x -= pushX;
                            transformB.x += pushX;
                        }
                        else if (!staticA && staticB)
                        {
                            // A is dynamic, B is static - push A away
                            // Determine which side we're on
                            if (transformA.x < transformB.x)
                                transformA.x -= minOverlapX; // Push left
                            else
                                transformA.x += minOverlapX; // Push right
                        }
                        else if (staticA && !staticB)
                        {
                            // B is dynamic, A is static - push B away
                            if (transformB.x < transformA.x)
                                transformB.x -= minOverlapX; // Push left
                            else
                                transformB.x += minOverlapX; // Push right
                        }
                        // If both static, do nothing
                    }
                    else
                    {
                        // Vertical collision
                        if (minOverlapY < 0) minOverlapY = -minOverlapY; // Make positive for penetration depth
                        
                        if (!staticA && !staticB)
                        {
                            // Both dynamic - push equally apart
                            float pushY = minOverlapY * 0.5f;
                            transformA.y -= pushY;
                            transformB.y += pushY;
                        }
                        else if (!staticA && staticB)
                        {
                            // A is dynamic, B is static - push A away
                            if (transformA.y < transformB.y)
                                transformA.y -= minOverlapY; // Push up
                            else
                                transformA.y += minOverlapY; // Push down
                        }
                        else if (staticA && !staticB)
                        {
                            // B is dynamic, A is static - push B away
                            if (transformB.y < transformA.y)
                                transformB.y -= minOverlapY; // Push up
                            else
                                transformB.y += minOverlapY; // Push down
                        }
                        // If both static, do nothing
                    }
                }
            }
        }
    }
}