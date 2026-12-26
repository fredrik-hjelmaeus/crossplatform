#ifndef BINDINGS_H
#define BINDINGS_H

#include "app.h"

void bind_entity_to_entity(AppState *app, EntityRef propertyHolder, EntityRef consumer, Bindings property);

void bind_entity_to_global(AppState *app, EntityRef consumer, Bindings property);

#endif
