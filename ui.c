#include "render.h"
#include "ui.h"
#include "app.h"
#include "api.h"

//----------------------------------------------------------------------------------------------//
// UI API
//----------------------------------------------------------------------------------------------//

// Store both directions of the relationship after validating the parent.
static void ui_attachToParent(AppState* app, Entity* entity, EntityRef parent)
{
    entity->uiComponent->parent = ENTITY_REF_NONE;
    if(parent.id == -1) return;

    Entity* parentEntity = getEntity(app, parent);
    if(parentEntity == NULL || !parentEntity->uiComponent->active ||
       parentEntity->uiComponent->childCount >= MAX_UI_CHILDREN)
    {
        fprintf(stderr, "Invalid UI parent or too many children\n");
        abort();
    }

    entity->uiComponent->parent = parent;
    parentEntity->uiComponent->children[parentEntity->uiComponent->childCount] = entity_getRef(entity);
    parentEntity->uiComponent->childCount++;
}

EntityRef ui_createPanel(AppState *app, Material material,vec3 position,vec3 scale,vec3 rotation,EntityRef parent){
    Entity* entity = addEntity(app, MODEL);
    entity->uiComponent->active = 1;
    entity->boundingBoxComponent->active = 1;
    entity->boundingBoxComponent->boundingBox.min[0] = position[0];
    entity->boundingBoxComponent->boundingBox.min[1] = position[1];
    entity->boundingBoxComponent->boundingBox.min[2] = position[2];
    entity->boundingBoxComponent->boundingBox.max[0] = position[0] + scale[0];
    entity->boundingBoxComponent->boundingBox.max[1] = position[1] + scale[1];
    entity->boundingBoxComponent->boundingBox.max[2] = position[2] + scale[2];
    entity->uiComponent->uiNeedsUpdate = 1;
    entity->uiComponent->type = UITYPE_PANEL;
    ui_attachToParent(app, entity, parent);

    setTransformData(entity,position,scale,rotation);

    Entity* boundingBoxEntity = addEntity(app, BOUNDING_BOX);
    ASSERT(boundingBoxEntity != NULL, "Failed to create bounding box entity");
    
    entity->uiComponent->boundingBoxEntity = entity_getRef(boundingBoxEntity);
    ASSERT(entity->uiComponent->boundingBoxEntity.id != -1, "Failed to set bounding box entity id");

    scene_createMesh(app, geometry_rect_outline,position,scale,rotation,&material,GL_LINES,VERTS_COLOR_ONEUV_INDICIES,boundingBoxEntity,true);

    
    return entity_getRef(entity);
}
EntityRef ui_createRectangle(AppState *app, Material material,vec3 position,vec3 scale,vec3 rotation,EntityRef parent){

    Entity* entity = addEntity(app, MODEL);
    entity->uiComponent->active = 1;
    ui_attachToParent(app, entity, parent);
    entity->boundingBoxComponent->active = 1;
    entity->boundingBoxComponent->boundingBox.min[0] = position[0];
    entity->boundingBoxComponent->boundingBox.min[1] = position[1];
    entity->boundingBoxComponent->boundingBox.min[2] = position[2];
    entity->boundingBoxComponent->boundingBox.max[0] = position[0] + scale[0];
    entity->boundingBoxComponent->boundingBox.max[1] = position[1] + scale[1];
    entity->boundingBoxComponent->boundingBox.max[2] = position[2] + scale[2];
    entity->uiComponent->uiNeedsUpdate = 1;
    
    scene_createMesh(app, geometry_rect_3d,position,scale,rotation,&material,GL_TRIANGLES,VERTS_COLOR_ONEUV_INDICIES,entity,true);

    return entity_getRef(entity);
}
/**
 * @brief Create a button
 * Create a button mesh in ui
 * @param diffuse - color of the rectangle
*/
EntityRef ui_createButton(
    AppState *app, 
    Material material,
    vec3 position,
    vec3 scale,
    vec3 rotation, 
    char* text,
    int eventType,
    EntityRef parent
){

    Entity* entity = addEntity(app, MODEL);
    
    entity->uiComponent->active = 1;
    entity->boundingBoxComponent->active = 1;
    entity->boundingBoxComponent->boundingBox.min[0] = position[0];
    entity->boundingBoxComponent->boundingBox.min[1] = position[1];
    entity->boundingBoxComponent->boundingBox.min[2] = position[2];
    entity->boundingBoxComponent->boundingBox.max[0] = position[0] + scale[0];
    entity->boundingBoxComponent->boundingBox.max[1] = position[1] + scale[1];
    entity->boundingBoxComponent->boundingBox.max[2] = position[2] + scale[2];
    if(text != NULL){
        strncpy(entity->uiComponent->text, text, MAX_TEXT_LENGTH -1);
        entity->uiComponent->text[MAX_TEXT_LENGTH -1] = '\0';
    }
    entity->uiComponent->uiNeedsUpdate = 1;
    entity->uiComponent->eventType = eventType;
    entity->uiComponent->type = UITYPE_BUTTON;
    ui_attachToParent(app, entity, parent);
    
    scene_createMesh(app,geometry_rect_3d,position,scale,rotation,&material,GL_TRIANGLES,VERTS_COLOR_ONEUV_INDICIES,entity,true);

    Entity* boundingBoxEntity = addEntity(app, BOUNDING_BOX);
    ASSERT(boundingBoxEntity != NULL, "Failed to create bounding box entity");
    
    entity->uiComponent->boundingBoxEntity = entity_getRef(boundingBoxEntity);
    ASSERT(entity->uiComponent->boundingBoxEntity.id != -1, "Failed to set bounding box entity id");

    scene_createMesh(app, geometry_rect_outline,position,scale,rotation,&material,GL_LINES,VERTS_COLOR_ONEUV_INDICIES,boundingBoxEntity,true);

    return entity_getRef(entity);
}


/**
 * @brief Create a input field
 * Create a input mesh in ui
 * @param diffuse - color of the rectangle
 * @return EntityRef - entity reference
*/
EntityRef ui_createTextInput(AppState *app, Material material,vec3 position,vec3 scale,vec3 rotation, char* text,int eventType,EntityRef parent){

    Entity* entity = addEntity(app, MODEL);
  
    entity->uiComponent->active = 1;
    entity->boundingBoxComponent->active = 1;
    entity->boundingBoxComponent->boundingBox.min[0] = position[0];
    entity->boundingBoxComponent->boundingBox.min[1] = position[1];
    entity->boundingBoxComponent->boundingBox.min[2] = position[2];
    entity->boundingBoxComponent->boundingBox.max[0] = position[0] + scale[0];
    entity->boundingBoxComponent->boundingBox.max[1] = position[1] + scale[1];
    entity->boundingBoxComponent->boundingBox.max[2] = position[2] + scale[2];
    if (text != NULL) {
        strncpy(entity->uiComponent->text, text, MAX_TEXT_LENGTH - 1);
        entity->uiComponent->text[MAX_TEXT_LENGTH - 1] = '\0';
    }
    entity->uiComponent->uiNeedsUpdate = 1;
    entity->uiComponent->eventType = eventType;
    entity->uiComponent->type = UITYPE_INPUT;
    ui_attachToParent(app, entity, parent);

    scene_createMesh(app, geometry_rect_3d,position,scale,rotation,&material,GL_TRIANGLES,VERTS_COLOR_ONEUV_INDICIES,entity,true);

    Entity* boundingBoxEntity = addEntity(app, BOUNDING_BOX);
    ASSERT(boundingBoxEntity != NULL, "Failed to create bounding box entity");
    
    entity->uiComponent->boundingBoxEntity = entity_getRef(boundingBoxEntity);
    ASSERT(entity->uiComponent->boundingBoxEntity.id != -1, "Failed to set bounding box entity id");

    scene_createMesh(app, geometry_rect_outline,position,scale,rotation,&material,GL_LINES,VERTS_COLOR_ONEUV_INDICIES,boundingBoxEntity,true); 

    return entity_getRef(entity);
}

/**
 * @brief Create a text field
 * Create a input mesh in ui
 * @param diffuse - color of the rectangle
 * @return EntityRef - entity reference
*/
EntityRef ui_createTextField(AppState *app, Material material,vec3 position,vec3 scale,vec3 rotation, char* text,EntityRef parent){

    Entity* entity = addEntity(app, MODEL);
    
    entity->uiComponent->active = 1;
    entity->boundingBoxComponent->active = 1;
    entity->boundingBoxComponent->boundingBox.min[0] = position[0];
    entity->boundingBoxComponent->boundingBox.min[1] = position[1];
    entity->boundingBoxComponent->boundingBox.min[2] = position[2];
    entity->boundingBoxComponent->boundingBox.max[0] = position[0] + scale[0];
    entity->boundingBoxComponent->boundingBox.max[1] = position[1] + scale[1];
    entity->boundingBoxComponent->boundingBox.max[2] = position[2] + scale[2];
    if(text != NULL){
        strncpy(entity->uiComponent->text, text, MAX_TEXT_LENGTH -1);
        entity->uiComponent->text[MAX_TEXT_LENGTH -1] = '\0';
    }
    entity->uiComponent->uiNeedsUpdate = 1;
    entity->uiComponent->type = UITYPE_TEXT;
    ui_attachToParent(app, entity, parent);

    scene_createMesh(app,geometry_rect_3d,position,scale,rotation,&material,GL_TRIANGLES,VERTS_COLOR_ONEUV_INDICIES,entity,true);

    Entity* boundingBoxEntity = addEntity(app, BOUNDING_BOX);
    ASSERT(boundingBoxEntity != NULL, "Failed to create bounding box entity");
    
    entity->uiComponent->boundingBoxEntity = entity_getRef(boundingBoxEntity);
    ASSERT(entity->uiComponent->boundingBoxEntity.id != -1, "Failed to set bounding box entity id");

    scene_createMesh(app, geometry_rect_outline,position,scale,rotation,&material,GL_LINES,VERTS_COLOR_ONEUV_INDICIES,boundingBoxEntity,true); 

    return entity_getRef(entity);
}

/**
 * @brief Create a button
 * Create a button mesh in ui
 * @param diffuse - color of the rectangle
 * @return EntityRef - entity reference
*/
EntityRef ui_createSlider(AppState *app, Material mat1,Material mat2, vec3 position,vec3 scale,vec3 rotation, EventType eventType, EntityRef parent){
  
    Entity* entity = addEntity(app, MODEL);
    // Slider consist of :
    // - button rectangle you interact with.
    vec3 btnRectangleScale = {20.0,20.0,2};
    vec3 btnRectanglePosition;
    btnRectanglePosition[0] = position[0];
    btnRectanglePosition[1] = position[1];
    btnRectanglePosition[2] = position[2];
   // ui_createRectangle(mat1,(vec3){position[0],position[1]+5,position[2]},btnRectangleScale,rotation,ENTITY_REF_NONE);
   EntityRef rangeEntity = ui_createRectangle(app, mat2, (vec3){position[0],position[1]+(scale[1]/2),position[2]}, (vec3){scale[0],10.0,scale[2]}, rotation, ENTITY_REF_NONE);
    // - thin rectangle you slide along
    // - thin rectangle showing "progress" of slide on top of the other thin rectangle.
    // - slider drives a value and can also be driven by that value. Twoway.
    
    entity->uiComponent->active = 1;
    entity->uiComponent->eventType = eventType;
    entity->uiComponent->sliderRange = (float)scale[0];
    entity->uiComponent->sliderRangeEntity = rangeEntity;
    entity->boundingBoxComponent->active = 1;
    entity->boundingBoxComponent->boundingBox.min[0] = position[0];
    entity->boundingBoxComponent->boundingBox.min[1] = position[1]+5;
    entity->boundingBoxComponent->boundingBox.min[2] = position[2];
    entity->boundingBoxComponent->boundingBox.max[0] = position[0] + 20;
    entity->boundingBoxComponent->boundingBox.max[1] = position[1]+ 5 + 20;
    entity->boundingBoxComponent->boundingBox.max[2] = position[2] + scale[2];
    entity->uiComponent->uiNeedsUpdate = 1;
    entity->uiComponent->type = UITYPE_SLIDER;
    ui_attachToParent(app, entity, parent);
    
   scene_createMesh(app, geometry_rect_3d,(vec3){position[0],position[1]+5,position[2]},btnRectangleScale,rotation,&mat1,GL_TRIANGLES,VERTS_COLOR_ONEUV_INDICIES,entity,true);

    Entity* boundingBoxEntity = addEntity(app, BOUNDING_BOX);
    ASSERT(boundingBoxEntity != NULL, "Failed to create bounding box entity");
    
    entity->uiComponent->boundingBoxEntity = entity_getRef(boundingBoxEntity);
    ASSERT(entity->uiComponent->boundingBoxEntity.id != -1, "Failed to set bounding box entity id");

    scene_createMesh(app, geometry_rect_outline,(vec3){position[0],position[1]+5,position[2]},btnRectangleScale,rotation,&mat2,GL_LINES,VERTS_COLOR_ONEUV_INDICIES,boundingBoxEntity,true); 

    return entity_getRef(entity);
}
/**
 * @brief Create a Checkbox
 * Create a button checkbox
 * @param mat1 outline & bg
 * @param mat2 check-rutan
*/
EntityRef ui_createCheckbox(
    AppState *app, 
    Material mat1,
    Material mat2, 
    vec3 position,
    vec3 scale,
    vec3 rotation, 
    int eventType,
    bool checked,
    EntityRef parent
){

   Entity* entity = addEntity(app, MODEL);

   float borderLine = 4.0;
   int depth = 2;
   vec3 newPos = { position[0]+borderLine* 0.5, position[1]+borderLine*0.5, position[2]+depth };
   vec3 newScale = { scale[0] - borderLine , scale[1] - borderLine , scale[2] };
   
    entity->uiComponent->active = 1;
    entity->boundingBoxComponent->active = 1;
    entity->boundingBoxComponent->boundingBox.min[0] = position[0];
    entity->boundingBoxComponent->boundingBox.min[1] = position[1];
    entity->boundingBoxComponent->boundingBox.min[2] = position[2];
    entity->boundingBoxComponent->boundingBox.max[0] = position[0] + scale[0];
    entity->boundingBoxComponent->boundingBox.max[1] = position[1] + scale[1];
    entity->boundingBoxComponent->boundingBox.max[2] = position[2] + scale[2];
    entity->uiComponent->uiNeedsUpdate = 1;
    entity->uiComponent->type = UITYPE_CHECKBOX;

    if(checked)
    {
        mat2.diffuse.g = 1.0;
    }

    entity->uiComponent->checkedEntity = ui_createRectangle(app, mat2,newPos,newScale,rotation,ENTITY_REF_NONE);
    
    entity->uiComponent->eventType = eventType;
    entity->uiComponent->checked = checked;
    ui_attachToParent(app, entity, parent); 
    
    scene_createMesh(
        app, 
        geometry_rect_3d,
        position,
        scale,
        rotation,
        &mat1,
        GL_TRIANGLES,
        VERTS_COLOR_ONEUV_INDICIES,
        entity,
        true
    );

    //
    // Bounding box entity
    //
    Entity* boundingBoxEntity = addEntity(app, BOUNDING_BOX);
    ASSERT(boundingBoxEntity != NULL, "Failed to create bounding box entity");
    
    entity->uiComponent->boundingBoxEntity = entity_getRef(boundingBoxEntity);
    ASSERT(entity->uiComponent->boundingBoxEntity.id != -1, "Failed to set bounding box entity id");

    scene_createMesh(
        app, 
        geometry_rect_outline,
        position,scale,rotation,
        &mat2,
        GL_LINES,
        VERTS_COLOR_ONEUV_INDICIES,
        boundingBoxEntity,
        true
    );  

    return entity_getRef(entity);
}

void onButtonClick(AppState *app) {

    for(int i = 0; i < MAX_ENTITIES; i++){
       if(app->entities[i].alive == 1 && app->entities[i].uiComponent->active != 1 && app->entities[i].transformComponent->active == 1){
            app->entities[i].transformComponent->rotation[1] += 0.01f;
            app->entities[i].transformComponent->modelNeedsUpdate = 1;
       }
    }
    printf("Button pressed!\n");
}

void toggleGlobalShadows(RenderState *renderState, void *params){
    if(params != NULL){
       // printf("unused param %d \n",(int)params);
    }
    renderState->shadows = !renderState->shadows;
    printf("global shadows ? %d \n",renderState->shadows);
}

void toggleShadow(AppState *app, int entityId){
        app->entities[entityId].lightComponent->castShadows = !app->entities[entityId].lightComponent->castShadows;
        printf("shadow state on entityiID %d: %d \n",entityId,app->entities[entityId].lightComponent->castShadows);
}

void lightDirectionChange(AppState *app, void *params){
    LightDirChangeParams lightDirectionChange = *(LightDirChangeParams *)params;
    printf("entity ID %d \n",lightDirectionChange.entityId);
    app->entities[app->lights[0].entityId].lightComponent->direction[lightDirectionChange.index] = app->entities[lightDirectionChange.entityId].uiComponent->sliderValue;
}

void togglePanel(AppState *app, void *params){
    if(params != NULL){
        printf("unhandled params \n");
    }
 //   BoundingBox boundary;
    for(int i = 0; i < MAX_ENTITIES; i++){
       if(app->entities[i].alive == 1 && app->entities[i].uiComponent->active != 1 && app->entities[i].uiComponent->clicked){
        printf("Sclicked %d \n",app->entities[i].id);
        
            if(getEntity(app, app->entities[i].uiComponent->parent) != NULL){
                printf("parentId %d ",app->entities[i].uiComponent->parent.id);
            }
       }
    }
   /*  for(int i = 0; i < MAX_ENTITIES; i++){
       if(app->entities[i].alive == 1 && app->entities[i].uiComponent->active == 1 && app->entities[i].transformComponent->active == 1){
      
        if(isPointInsideRect(boundary, (vec2){ app->entities[i].uiComponent->boundingBox.x, app->entities[i].uiComponent->boundingBox.y}) 
        && isPointInsideRect(boundary, (vec2){ app->entities[i].uiComponent->boundingBox.x+app->entities[i].uiComponent->boundingBox.x 
        + app->entities[i].uiComponent->boundingBox.width, app->entities[i].uiComponent->boundingBox.y
        + app->entities[i].uiComponent->boundingBox.height})){
             if(app->entities[i].transformComponent->scale[1] > 0.0f){
                app->entities[i].transformComponent->scale[1] -= 0.61f;
            }
            app->entities[i].transformComponent->modelNeedsUpdate = 1;
        }

        
           
            
       }
    } */
   // printf("Panel toggled!\n");
}

