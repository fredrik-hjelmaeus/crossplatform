#include "ecs-entity.h"
#include "app.h"

Entity* addEntity(AppState *app, enum Tag tag){
    for(int i = 0; i < MAX_ENTITIES; i++) {
        if(app->entities[i].alive == 0) {
            app->entities[i].alive = 1;
            app->entities[i].visible = 1;
            app->entities[i].generation++;
            app->entities[i].tag = tag;
            return &app->entities[i];
        }
    }
    // if we get here we are out of entities and need to increase the MAX_ENTITIES constant 
    // for now, we just exit the program
    printf("Out of entities\n");
    exit(1);
}

void deleteEntity(Entity* entity){
    entity->alive = 0;
    entity->tag = UNINITIALIZED;
    entity->transformComponent->active = 0;
    entity->groupComponent->active = 0;
    entity->meshComponent->active = 0;
    entity->materialComponent->active = 0;
    entity->uiComponent->active = 0;
    entity->lightComponent->active = 0;
    entity->lineComponent->active = 0;
    entity->lineComponent->points = NULL;
    entity->lineComponent->pointCount = 0;
    entity->meshComponent->vertices = NULL;
    entity->meshComponent->vertexCount = 0;
    entity->meshComponent->indices = NULL;
    entity->meshComponent->indexCount = 0;
    entity->pointComponent->active = 0;
    entity->boundingBoxComponent->active = 0;
    entity->helperComponent->active = 0;
    entity->inspectorComponent->active = 0;
    entity->inspectorComponent->panelEntity = ENTITY_REF_NONE;
    entity->bindingComponent->active = 0;
    entity->uiComponent->parent = ENTITY_REF_NONE;
    entity->uiComponent->childCount = 0;
}

EntityRef entity_getRef(const Entity* entity)
{
    return (EntityRef){ .id = entity->id, .generation = entity->generation };
}

Entity* getEntity(AppState* app, EntityRef ref)
{
    if(ref.id < 0 || ref.id >= MAX_ENTITIES || ref.generation == 0)
    {
        return NULL;
    }

    Entity* entity = &app->entities[ref.id];

    if(entity->generation != ref.generation || !entity->alive)
    {
        return NULL;
    }

    return entity;
}
