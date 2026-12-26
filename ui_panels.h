#ifndef UI_PANELS_H
#define UI_PANELS_H

#include "types.h"
#include "ecs-types.h"

void ui_panels_createLightPanel(AppState *app, Entity* entity, float panelYstart, float panelHeight);

EntityRef ui_panels_createWindowPanel(AppState *app, float panelYstart, float panelHeight);

#endif 
