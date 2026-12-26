#include "ui_panels.h"
#include "ecs-types.h"
#include "assets.h"
#include "ui.h"
#include "lighting.h"
#include "bindings.h"

void ui_panels_createLightPanel(AppState *app, Entity* entity, float panelYstart, float panelHeight)
{
  EntityRef lightPanel = ui_createPanel(
            app, 
            uiBoundingBoxMat,
            (vec3){545.0f, panelYstart, 3.0f}, 
            (vec3){250.0f, panelHeight, 1.0f},
            (vec3){0.0f, 0.0f, 0.0f},
            ENTITY_REF_NONE
        );
        
  entity->inspectorComponent->panelEntity = lightPanel;
  
  EntityRef panelToggleBtn = ui_createButton(
      app, 
      flatColorUiGrayMat, 
      (vec3){545.0f, panelYstart, 0.0f}, 
      (vec3){250.0f,  20.0f, 1.0f}, 
      (vec3){0.0f, 0.0f, 0.0f}, 
      "Header", 
      EVENT_TOGGLE_UI_PANEL, 
      lightPanel
  );

  bind_entity_to_entity(app,lightPanel, panelToggleBtn, PROPERTY_UI_EXPAND);

  ui_createTextField(
      app, 
      flatColorUiDarkGrayMat, 
      (vec3){555.0f, panelYstart + 30.0f, 1.0f}, 
      (vec3){60.0f,  20.0f, 1.0f}, 
      (vec3){0.0f, 0.0f, 0.0f}, 
      "castShadows",
      lightPanel
  );
  EntityRef checkbox = ui_createCheckbox(
      app,
      flatColorUiGrayMat,
      flatColorUiDarkGrayMat,
      (vec3){650.0f, panelYstart + 30.0f, 1.0f},
      (vec3){20.0f,  20.0f, 1.0f}, 
      (vec3){0.0f, 0.0f, 0.0f}, 
      EVENT_CHECKBOX,
      entity->lightComponent->castShadows,
      lightPanel
  );
  bind_entity_to_entity(app, entity_getRef(entity),checkbox, PROPERTY_LIGHT_CAST_SHADOWS);

  ui_createTextField(
      app, 
      flatColorUiDarkGrayMat, 
      (vec3){555.0f, panelYstart + 50.0f, 1.0f}, 
      (vec3){60.0f,  25.0f, 1.0f}, 
      (vec3){0.0f, 0.0f, 0.0f}, 
      "ambient",
      lightPanel
  );

  Color ambient = entity->lightComponent->ambient;
  char ambientRedText[32];
  snprintf(ambientRedText, sizeof(ambientRedText), "%.2f", ambient.r);
  EntityRef ambientRed = ui_createTextInput(
      app,
      textInputUiMat, 
      (vec3){630.0f, panelYstart + 50.0f, 1.0f}, 
      (vec3){60.0f, 25.0f, 1.0f}, 
      (vec3){0.0f, 0.0f, 0.0f}, 
      ambientRedText,
      EVENT_NUMBER_INPUT,
      lightPanel
  );
  bind_entity_to_entity(app,entity_getRef(entity), ambientRed, PROPERTY_MATERIAL_AMBIENT_RED);

  char ambientGreenText[32];
  snprintf(ambientGreenText, sizeof(ambientGreenText), "%.2f", ambient.g);
  EntityRef ambientGreen = ui_createTextInput(
      app,
      textInputUiMat, 
      (vec3){690.0f, panelYstart + 50.0f, 1.0f}, 
      (vec3){60.0f, 25.0f, 1.0f}, 
      (vec3){0.0f, 0.0f, 0.0f}, 
      ambientGreenText,
      EVENT_NUMBER_INPUT,
      lightPanel
  );
  bind_entity_to_entity(app,entity_getRef(entity), ambientGreen, PROPERTY_MATERIAL_AMBIENT_GREEN);

  char ambientBlueText[32];
  snprintf(ambientBlueText, sizeof(ambientBlueText), "%.2f", ambient.b);
  EntityRef ambientBlue = ui_createTextInput(
      app,
      textInputUiMat, 
      (vec3){750.0f, panelYstart + 50.0f, 1.0f}, 
      (vec3){60.0f, 25.0f, 1.0f}, 
      (vec3){0.0f, 0.0f, 0.0f}, 
      ambientBlueText,
      EVENT_NUMBER_INPUT,
      lightPanel
  );
  bind_entity_to_entity(app,entity_getRef(entity), ambientBlue, PROPERTY_MATERIAL_AMBIENT_BLUE);

  ui_createTextField(
      app, 
      flatColorUiDarkGrayMat, 
      (vec3){555.0f, panelYstart + 75.0f, 1.0f}, 
      (vec3){60.0f,  25.0f, 1.0f}, 
      (vec3){0.0f, 0.0f, 0.0f}, 
      "diffuse",
      lightPanel
  );

  Color diffuse = entity->lightComponent->diffuse;
  
  char diffuseRedText[32];
  snprintf(diffuseRedText, sizeof(diffuseRedText), "%.2f", diffuse.r);
  EntityRef diffuseRed = ui_createTextInput(
      app,
      textInputUiMat, 
      (vec3){630.0f, panelYstart + 75.0f, 1.0f}, 
      (vec3){60.0f, 25.0f, 1.0f}, 
      (vec3){0.0f, 0.0f, 0.0f}, 
      diffuseRedText,
      EVENT_NUMBER_INPUT,
      lightPanel
  );
  bind_entity_to_entity(app,entity_getRef(entity), diffuseRed, PROPERTY_MATERIAL_DIFFUSE_RED);
  
  char diffuseGreenText[32];
  snprintf(diffuseGreenText, sizeof(diffuseGreenText), "%.2f", diffuse.g);
  EntityRef diffuseGreen = ui_createTextInput(
      app,
      textInputUiMat, 
      (vec3){690.0f, panelYstart + 75.0f, 1.0f}, 
      (vec3){60.0f, 25.0f, 1.0f}, 
      (vec3){0.0f, 0.0f, 0.0f}, 
      diffuseGreenText,
      EVENT_NUMBER_INPUT,
      lightPanel
  );
  bind_entity_to_entity(app,entity_getRef(entity), diffuseGreen, PROPERTY_MATERIAL_DIFFUSE_GREEN);
  
  char diffuseBlueText[32];
  snprintf(diffuseBlueText, sizeof(diffuseBlueText), "%.2f", diffuse.b);
  EntityRef diffuseBlue = ui_createTextInput(
      app,
      textInputUiMat, 
      (vec3){750.0f, panelYstart + 75.0f, 1.0f}, 
      (vec3){60.0f, 25.0f, 1.0f}, 
      (vec3){0.0f, 0.0f, 0.0f}, 
      diffuseBlueText,
      EVENT_NUMBER_INPUT,
      lightPanel
  );
  bind_entity_to_entity(app,entity_getRef(entity), diffuseBlue, PROPERTY_MATERIAL_DIFFUSE_BLUE);
  
  // specular
  ui_createTextField(
      app, 
      flatColorUiDarkGrayMat, 
      (vec3){555.0f, panelYstart + 100.0f, 1.0f}, 
      (vec3){60.0f,  25.0f, 1.0f}, 
      (vec3){0.0f, 0.0f, 0.0f}, 
      "specular",
      lightPanel
  );

  Color specular = entity->lightComponent->specular;
  
  char specularRedText[32];
  snprintf(specularRedText, sizeof(specularRedText), "%.2f", specular.r);
  EntityRef specularRed = ui_createTextInput(
      app,
      textInputUiMat, 
      (vec3){630.0f, panelYstart + 100.0f, 1.0f}, 
      (vec3){60.0f, 25.0f, 1.0f}, 
      (vec3){0.0f, 0.0f, 0.0f}, 
      specularRedText,
      EVENT_NUMBER_INPUT,
      lightPanel
  );
  bind_entity_to_entity(app,entity_getRef(entity), specularRed, PROPERTY_MATERIAL_SPECULAR_RED);
  
  char specularGreenText[32];
  snprintf(specularGreenText, sizeof(specularGreenText), "%.2f", specular.g);
  EntityRef specularGreen = ui_createTextInput(
      app,
      textInputUiMat, 
      (vec3){690.0f, panelYstart + 100.0f, 1.0f}, 
      (vec3){60.0f, 25.0f, 1.0f}, 
      (vec3){0.0f, 0.0f, 0.0f}, 
      specularGreenText,
      EVENT_NUMBER_INPUT,
      lightPanel
  );
  bind_entity_to_entity(app,entity_getRef(entity), specularGreen, PROPERTY_MATERIAL_SPECULAR_GREEN);
  
  char specularBlueText[32];
  snprintf(specularBlueText, sizeof(specularBlueText), "%.2f", specular.b);
  EntityRef specularBlue = ui_createTextInput(
      app,
      textInputUiMat, 
      (vec3){750.0f, panelYstart + 100.0f, 1.0f}, 
      (vec3){60.0f, 25.0f, 1.0f}, 
      (vec3){0.0f, 0.0f, 0.0f}, 
      specularBlueText,
      EVENT_NUMBER_INPUT,
      lightPanel
  );
  bind_entity_to_entity(app,entity_getRef(entity), specularBlue, PROPERTY_MATERIAL_SPECULAR_BLUE);

      ui_createTextField(
      app, 
      flatColorUiDarkGrayMat, 
      (vec3){555.0f, panelYstart + 125.0f, 1.0f}, 
      (vec3){60.0f,  20.0f, 1.0f}, 
      (vec3){0.0f, 0.0f, 0.0f}, 
      "type",
      lightPanel
  );
  
  ui_createTextField(
      app, 
      flatColorUiDarkGrayMat, 
      (vec3){615.0f, panelYstart + 125.0f, 1.0f}, 
      (vec3){60.0f,  20.0f, 1.0f}, 
      (vec3){0.0f, 0.0f, 0.0f}, 
      lightTypeName(entity->lightComponent->type),
      lightPanel
  );
  
  ui_createTextField(
      app,
      flatColorUiDarkGrayMat,
      (vec3){555.0f, panelYstart + 150.0f, 1.0f},
      (vec3){75.0f, 25.0f, 1.0f},
      (vec3){0.0f, 0.0f, 0.0f},
      "direction",
      lightPanel
  );

  char directionXText[32];
  snprintf(directionXText, sizeof(directionXText), "%.9g", entity->lightComponent->direction[0]);
  EntityRef directionX = ui_createTextInput(
      app,
      textInputUiMat,
      (vec3){630.0f, panelYstart + 150.0f, 1.0f},
      (vec3){60.0f, 25.0f, 1.0f},
      (vec3){0.0f, 0.0f, 0.0f},
      directionXText,
      EVENT_NUMBER_INPUT,
      lightPanel
  );
  bind_entity_to_entity(app, entity_getRef(entity), directionX, PROPERTY_LIGHT_DIRECTION_X);

  char directionYText[32];
  snprintf(directionYText, sizeof(directionYText), "%.9g", entity->lightComponent->direction[1]);
  EntityRef directionY = ui_createTextInput(
      app,
      textInputUiMat,
      (vec3){690.0f, panelYstart + 150.0f, 1.0f},
      (vec3){60.0f, 25.0f, 1.0f},
      (vec3){0.0f, 0.0f, 0.0f},
      directionYText,
      EVENT_NUMBER_INPUT,
      lightPanel
  );
  bind_entity_to_entity(app, entity_getRef(entity), directionY, PROPERTY_LIGHT_DIRECTION_Y);

  char directionZText[32];
  snprintf(directionZText, sizeof(directionZText), "%.9g", entity->lightComponent->direction[2]);
  EntityRef directionZ = ui_createTextInput(
      app,
      textInputUiMat,
      (vec3){750.0f, panelYstart + 150.0f, 1.0f},
      (vec3){60.0f, 25.0f, 1.0f},
      (vec3){0.0f, 0.0f, 0.0f},
      directionZText,
      EVENT_NUMBER_INPUT,
      lightPanel
  );
  bind_entity_to_entity(app, entity_getRef(entity), directionZ, PROPERTY_LIGHT_DIRECTION_Z);

  ui_createTextField(
      app,
      flatColorUiDarkGrayMat,
      (vec3){555.0f, panelYstart + 175.0f, 1.0f},
      (vec3){75.0f, 25.0f, 1.0f},
      (vec3){0.0f, 0.0f, 0.0f},
      "intensity",
      lightPanel
  );

  char intensityText[32];
  snprintf(intensityText, sizeof(intensityText), "%.9g", entity->lightComponent->intensity);
  EntityRef intensity = ui_createTextInput(
      app,
      textInputUiMat,
      (vec3){630.0f, panelYstart + 175.0f, 1.0f},
      (vec3){60.0f, 25.0f, 1.0f},
      (vec3){0.0f, 0.0f, 0.0f},
      intensityText,
      EVENT_NUMBER_INPUT,
      lightPanel
  );
  bind_entity_to_entity(app, entity_getRef(entity), intensity, PROPERTY_LIGHT_INTENSITY);

  ui_createTextField(
      app,
      flatColorUiDarkGrayMat,
      (vec3){555.0f, panelYstart + 200.0f, 1.0f},
      (vec3){75.0f, 25.0f, 1.0f},
      (vec3){0.0f, 0.0f, 0.0f},
      "constant",
      lightPanel
  );

  char constantText[32];
  snprintf(constantText, sizeof(constantText), "%.9g", entity->lightComponent->constant);
  EntityRef constant = ui_createTextInput(
      app,
      textInputUiMat,
      (vec3){630.0f, panelYstart + 200.0f, 1.0f},
      (vec3){60.0f, 25.0f, 1.0f},
      (vec3){0.0f, 0.0f, 0.0f},
      constantText,
      EVENT_NUMBER_INPUT,
      lightPanel
  );
  bind_entity_to_entity(app, entity_getRef(entity), constant, PROPERTY_LIGHT_CONSTANT);

  ui_createTextField(
      app,
      flatColorUiDarkGrayMat,
      (vec3){555.0f, panelYstart + 225.0f, 1.0f},
      (vec3){75.0f, 25.0f, 1.0f},
      (vec3){0.0f, 0.0f, 0.0f},
      "linear",
      lightPanel
  );

  char linearText[32];
  snprintf(linearText, sizeof(linearText), "%.9g", entity->lightComponent->linear);
  EntityRef linear = ui_createTextInput(
      app,
      textInputUiMat,
      (vec3){630.0f, panelYstart + 225.0f, 1.0f},
      (vec3){60.0f, 25.0f, 1.0f},
      (vec3){0.0f, 0.0f, 0.0f},
      linearText,
      EVENT_NUMBER_INPUT,
      lightPanel
  );
  bind_entity_to_entity(app, entity_getRef(entity), linear, PROPERTY_LIGHT_LINEAR);

  ui_createTextField(
      app,
      flatColorUiDarkGrayMat,
      (vec3){555.0f, panelYstart + 250.0f, 1.0f},
      (vec3){75.0f, 25.0f, 1.0f},
      (vec3){0.0f, 0.0f, 0.0f},
      "quadratic",
      lightPanel
  );

  char quadraticText[32];
  snprintf(quadraticText, sizeof(quadraticText), "%.9g", entity->lightComponent->quadratic);
  EntityRef quadratic = ui_createTextInput(
      app,
      textInputUiMat,
      (vec3){630.0f, panelYstart + 250.0f, 1.0f},
      (vec3){60.0f, 25.0f, 1.0f},
      (vec3){0.0f, 0.0f, 0.0f},
      quadraticText,
      EVENT_NUMBER_INPUT,
      lightPanel
  );
  bind_entity_to_entity(app, entity_getRef(entity), quadratic, PROPERTY_LIGHT_QUADRATIC);

  ui_createTextField(
      app,
      flatColorUiDarkGrayMat,
      (vec3){555.0f, panelYstart + 275.0f, 1.0f},
      (vec3){75.0f, 25.0f, 1.0f},
      (vec3){0.0f, 0.0f, 0.0f},
      "cutOff cos",
      lightPanel
  );

  char cutOffText[32];
  snprintf(cutOffText, sizeof(cutOffText), "%.9g", entity->lightComponent->cutOff);
  EntityRef cutOff = ui_createTextInput(
      app,
      textInputUiMat,
      (vec3){630.0f, panelYstart + 275.0f, 1.0f},
      (vec3){60.0f, 25.0f, 1.0f},
      (vec3){0.0f, 0.0f, 0.0f},
      cutOffText,
      EVENT_NUMBER_INPUT,
      lightPanel
  );
  bind_entity_to_entity(app, entity_getRef(entity), cutOff, PROPERTY_LIGHT_CUT_OFF);

  ui_createTextField(
      app,
      flatColorUiDarkGrayMat,
      (vec3){555.0f, panelYstart + 300.0f, 1.0f},
      (vec3){75.0f, 25.0f, 1.0f},
      (vec3){0.0f, 0.0f, 0.0f},
      "outer cos",
      lightPanel
  );

  char outerCutOffText[32];
  snprintf(outerCutOffText, sizeof(outerCutOffText), "%.9g", entity->lightComponent->outerCutOff);
  EntityRef outerCutOff = ui_createTextInput(
      app,
      textInputUiMat,
      (vec3){630.0f, panelYstart + 300.0f, 1.0f},
      (vec3){60.0f, 25.0f, 1.0f},
      (vec3){0.0f, 0.0f, 0.0f},
      outerCutOffText,
      EVENT_NUMBER_INPUT,
      lightPanel
  );
  bind_entity_to_entity(app, entity_getRef(entity), outerCutOff, PROPERTY_LIGHT_OUTER_CUT_OFF);

  ui_createTextField(
      app,
      flatColorUiDarkGrayMat,
      (vec3){555.0f, panelYstart + 325.0f, 1.0f},
      (vec3){75.0f, 25.0f, 1.0f},
      (vec3){0.0f, 0.0f, 0.0f},
      "active",
      lightPanel
  );
  // Component membership is displayed, not edited as a light switch.
  ui_createTextField(
      app, flatColorUiDarkGrayMat,
      (vec3){630.0f, panelYstart + 325.0f, 1.0f},
      (vec3){60.0f, 25.0f, 1.0f},
      (vec3){0.0f, 0.0f, 0.0f},
      entity->lightComponent->active ? "true" : "false", lightPanel
  );
}

EntityRef ui_panels_createWindowPanel(AppState *app, float panelYstart, float panelHeight)
{
    EntityRef windowPanel = ui_createPanel(
        app,
        uiBoundingBoxMat,
        (vec3){545.0f, panelYstart, 3.0f},
        (vec3){250.0f, panelHeight, 1.0f},
        (vec3){0.0f, 0.0f, 0.0f},
        ENTITY_REF_NONE
    );

    EntityRef panelToggleBtn = ui_createButton(
        app,
        flatColorUiGrayMat,
        (vec3){545.0f, panelYstart, 0.0f},
        (vec3){250.0f, 20.0f, 1.0f},
        (vec3){0.0f, 0.0f, 0.0f},
        "Window",
        EVENT_TOGGLE_UI_PANEL,
        windowPanel
    );
    bind_entity_to_entity(app, windowPanel, panelToggleBtn, PROPERTY_UI_EXPAND);

    char* labels[] = {"uiScale", "canvasScale", "textScale"};
    float values[] = {
        app->windowState.uiScale,
        app->windowState.canvasScale,
        app->windowState.textScale
    };
    Bindings properties[] = {
        PROPERTY_WINDOW_UI_SCALE,
        PROPERTY_WINDOW_CANVAS_SCALE,
        PROPERTY_WINDOW_TEXT_SCALE
    };

    for(int i = 0; i < 3; i++)
    {
        float y = panelYstart + 30.0f + i * 25.0f;
        ui_createTextField(
            app,
            flatColorUiDarkGrayMat,
            (vec3){555.0f, y, 1.0f},
            (vec3){100.0f, 25.0f, 1.0f},
            (vec3){0.0f, 0.0f, 0.0f},
            labels[i],
            windowPanel
        );

        char valueText[32];
        snprintf(valueText, sizeof(valueText), "%.9g", values[i]);
        EntityRef input = ui_createTextInput(
            app,
            textInputUiMat,
            (vec3){680.0f, y, 1.0f},
            (vec3){100.0f, 25.0f, 1.0f},
            (vec3){0.0f, 0.0f, 0.0f},
            valueText,
            EVENT_NUMBER_INPUT,
            windowPanel
        );
        bind_entity_to_global(app, input, properties[i]);
    }

    return windowPanel;
}
