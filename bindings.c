#include "bindings.h"
#include "ecs-entity.h"

/**
 * On the consumer of the property we add bind component
 * pointing to property-holder.
 */
void bind_entity_to_entity(AppState *app, EntityRef propertyHolder, EntityRef consumer, Bindings property)
{
    Entity* consumerEntity = getEntity(app, consumer);
    Entity* propertyHolderEntity = getEntity(app, propertyHolder);
    if(consumerEntity == NULL || propertyHolderEntity == NULL)
    {
        fprintf(stderr, "Invalid entity reference when creating binding\n");
        abort();
    }

    BindingComponent* binding = consumerEntity->bindingComponent;
    binding->active = 1;
    binding->property = property;
    binding->propertyHolder = propertyHolder;
}

/** The property enum identifies the global holder; no entity reference is needed. */
void bind_entity_to_global(AppState *app, EntityRef consumer, Bindings property)
{
    Entity* consumerEntity = getEntity(app, consumer);
    if(consumerEntity == NULL || property < PROPERTY_WINDOW_UI_SCALE ||
       property > PROPERTY_WINDOW_TEXT_SCALE)
    {
        fprintf(stderr, "Invalid global property when creating binding\n");
        abort();
    }

    BindingComponent* binding = consumerEntity->bindingComponent;
    binding->active = 1;
    binding->property = property;
    binding->propertyHolder = ENTITY_REF_NONE;
}
