#include "bindings.h"

/**
 * On the consumer of the property we add bind component
 * pointing to property-holder.
 */
void bind(AppState *app, int propertyHolderEntityId, int consumerEntityId , int binding)
{
    BindingComponent* consumer = app->entities[consumerEntityId].bindingComponent;
    consumer->active = 1;
    consumer->property = binding;
    consumer->propertyHolderGeneration = app->entities[propertyHolderEntityId].generation;
    consumer->propertyHolderEntityId = propertyHolderEntityId;
}
