#include "bindings.h"
#include "ecs-entity.h"

/**
 * On the consumer of the property we add bind component
 * pointing to property-holder.
 */
void bind(AppState *app, EntityRef propertyHolder, EntityRef consumer, Bindings property)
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
