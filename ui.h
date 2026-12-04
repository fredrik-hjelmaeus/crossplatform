#ifndef UI_H
#define UI_H

typedef struct RenderState RenderState;
typedef struct AppState AppState;

#include "types.h"
#include "ecs-entity.h"

void togglePanel(AppState *app, void *params);
void lightDirectionChange(AppState *app, void *params);
void toggleShadow(AppState *app, int entityId);
void toggleGlobalShadows(RenderState *renderState, void *params);
void onButtonClick(AppState *app);
/**
 * @brief Create a panel
 * Create a panel in ui. No visibility, only a bounding box.
 * @param material - material for bounding box
*/
EntityRef ui_createPanel(AppState *app, Material material,vec3 position,vec3 scale,vec3 rotation,EntityRef parent);
/**
 * @brief Create a rectangle
 * Create a rectangle mesh
*/
EntityRef ui_createRectangle(AppState *app, Material material,vec3 position,vec3 scale,vec3 rotation,EntityRef parent);
/**
 * @brief Create a button
 * Create a button mesh in ui
*/
EntityRef ui_createButton(AppState *app, Material material,vec3 position,vec3 scale,vec3 rotation, char* text,int eventType,EntityRef parent);
/**
 * @brief Create a input field
 * Create a input mesh in ui
 * @return EntityRef - entity reference
*/
EntityRef ui_createTextInput(AppState *app, Material material,vec3 position,vec3 scale,vec3 rotation, char* text,int eventType,EntityRef parent);
/**
 * @brief Create a text field
 * Create a mesh in ui
 * @return EntityRef - entity reference
*/
EntityRef ui_createTextField(AppState *app, Material material,vec3 position,vec3 scale,vec3 rotation, char* text,EntityRef parent);
/**
 * @brief Create a slider. 
 * @param eventType - The eventType is what is triggered when we use the slider
 * Usually the event trigger is on mouse down and mouse pos is deemed within ui slider bounding box.
 * @return EntityRef - entity reference
 */
EntityRef ui_createSlider(AppState *app, Material mat1,Material mat2, vec3 position,vec3 scale,vec3 rotation, EventType eventType, EntityRef parent);
EntityRef ui_createCheckbox(AppState *app, Material mat1,Material mat2, vec3 position,vec3 scale,vec3 rotation, int eventType,bool checked,EntityRef parent);

// ----------------------------------
// Association structs for UI elements.
// -----------------------------------
// When we create a UI element, we wan't it to control something. 
// These structs creates this association.

typedef struct {
  int lightEntityId;
  int sliderEntityId;
  int textInputEntityId;
} LightDirectionAssociation;

#endif // UI_H
