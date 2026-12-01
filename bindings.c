#include "bindings.h"

/**
 * On the consumer of the property we add bind component
 * pointing to property-holder.
 */
void bind(AppState *app, int propertyHolderEntityId, int consumerEntityId , int binding)
{
  if(binding == PROPERTY_UI_EXPAND)
  {
    app->entities[consumerEntityId].bindingComponent->active = 1;
    app->entities[consumerEntityId].bindingComponent->property = binding;
    app->entities[consumerEntityId].bindingComponent->propertyHolderGeneration = app->entities[propertyHolderEntityId].generation;
    app->entities[consumerEntityId].bindingComponent->propertyHolderEntityId = propertyHolderEntityId;
  }
}
