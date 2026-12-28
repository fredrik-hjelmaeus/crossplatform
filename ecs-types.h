#ifndef ECS_TYPES_H
#define ECS_TYPES_H

#include "types.h"
#include <stdint.h>

typedef struct Entity Entity;
typedef int32_t EntityId;


typedef struct EntityRef {
    EntityId id;
    uint32_t generation;
} EntityRef;

#define ENTITY_REF_NONE ((EntityRef){ .id = -1, .generation = 0 })

typedef enum {
    PROPERTY_UI_EXPAND = 0,
    PROPERTY_MATERIAL_AMBIENT_RED = 1,
    PROPERTY_MATERIAL_AMBIENT_GREEN = 2,
    PROPERTY_MATERIAL_AMBIENT_BLUE = 3,
    PROPERTY_LIGHT_CAST_SHADOWS = 4,
    PROPERTY_MATERIAL_DIFFUSE_RED = 5,
    PROPERTY_MATERIAL_DIFFUSE_GREEN = 6,
    PROPERTY_MATERIAL_DIFFUSE_BLUE = 7,
    PROPERTY_MATERIAL_SPECULAR_RED = 8,
    PROPERTY_MATERIAL_SPECULAR_GREEN = 9,
    PROPERTY_MATERIAL_SPECULAR_BLUE = 10,
    PROPERTY_LIGHT_DIRECTION_X = 11,
    PROPERTY_LIGHT_DIRECTION_Y = 12,
    PROPERTY_LIGHT_DIRECTION_Z = 13,
    PROPERTY_LIGHT_INTENSITY = 14,
    PROPERTY_LIGHT_CONSTANT = 15,
    PROPERTY_LIGHT_LINEAR = 16,
    PROPERTY_LIGHT_QUADRATIC = 17,
    PROPERTY_LIGHT_CUT_OFF = 18,
    PROPERTY_LIGHT_OUTER_CUT_OFF = 19,
    PROPERTY_WINDOW_UI_SCALE = 20,
    PROPERTY_WINDOW_CANVAS_SCALE = 21,
    PROPERTY_WINDOW_TEXT_SCALE = 22,

} Bindings;

enum Tag {
    UNINITIALIZED = 0,
    MODEL = 1,
    BOUNDING_BOX = 2,
    TEXT = 3,
    LIGHT = 4,
    HELPER = 5,
};

typedef struct TransformComponent {
    bool active;
    bool modelNeedsUpdate;
    vec3 position;
    vec3 rotation;
    vec3 scale;
    mat4x4 transform;
} TransformComponent;

typedef struct GroupComponent {
    bool active;
    mat4x4 transform;
    //Entity* children
} GroupComponent;

typedef struct MeshComponent {
    bool active;
    bool drawIndexed;
    Vertex* vertices;
    size_t vertexCount;
    unsigned int* indices;
    size_t indexCount;
    GpuData* gpuData;
    bool castShadows;
} MeshComponent;

typedef struct LineComponent {
    bool active;
    vec3* points; // Owned copy in model space; released when the entity is deleted.
    int pointCount;
    //Vertex* vertices; 
    GpuData* gpuData;
    Color color;
    //int lineCount; see createPolyline 
    //vec3* linePositions; see createPolyline 
    float width;//(See OpenGL_ES_3.0_Programming_Guide page 205)
    // line type, dotted (GL_LINE_STIPPLE )
    // line dotted pattern ( glLineStipple)
    // line smooth? (GL_LINE_SMOOTH) seems unsupported by oges3.0
} LineComponent;

typedef struct PointComponent {
    bool active;
    GLfloat* points;
    float pointSize;
    GpuData* gpuData;
    Color color;
} PointComponent;

#define MAX_UI_CHILDREN 40
typedef struct UIComponent {
    bool active;
    bool hovered;
    bool clicked;
    EntityRef boundingBoxEntity;
    char* text;
    bool uiNeedsUpdate;
    EventType eventType;
    UiType type;
    EntityRef parent;
    int childCount;
    EntityRef children[MAX_UI_CHILDREN];
    float sliderRange;
    EntityRef sliderRangeEntity;
    float sliderValue;
    bool checked;
    EntityRef checkedEntity;
    // padding?
    // margin?
    // offset?
    // border?
    // font?
    // fontSize?
    // textAlign
    // textOverflow?
    // opacity?
    // visibility?
}  UIComponent;

typedef struct LightComponent {
    bool active;
    vec3 direction;
    Color ambient;
    Color diffuse;
    Color specular;
    float intensity;
    float constant;
    float linear;
    float quadratic;
    float cutOff;
    float outerCutOff;
    bool castShadows;
    LightType type;
} LightComponent;

typedef struct MaterialComponent {
    bool active;
    int materialIndex; // index in app->materials
    Color ambient;
    Color diffuse;
    Color specular;
    float shininess;
    GLuint diffuseMap;
    GLfloat diffuseMapOpacity;
    GLuint specularMap;
    unsigned int material_flags;
    bool isPostProcessMaterial;
  //  Texture* normalMap;
} MaterialComponent;

typedef struct BoundingBoxComponent {
    bool active;
    BoundingBox boundingBox;
} BoundingBoxComponent;

typedef struct HelperComponent {
    bool active;
    EntityId entityRefId;
    uint32_t entityRefGeneration;
} HelperComponent;

typedef struct InspectorComponent {
  bool active;
  bool shown;
  /**
   * When the inspector has been consumed to
   * build the ui, we have a panelEntity reference
   * and then we know we won't have to create
   * ui entities.
   */
  EntityRef panelEntity;
} InspectorComponent;

typedef struct BindingComponent {
    bool active;
    EntityRef propertyHolder;
    Bindings property;
} BindingComponent;

typedef struct Entity {
    EntityId id;
    uint32_t generation;
    bool alive;
    bool visible;
    int tag;
    // TODO: Remove these pointers.
    // Instead add the component arrays to app and access specific
    // component for the entity using transformComponent[entity->id]
    // This is a remnant of Array of structs we first had.
    TransformComponent* transformComponent;
    GroupComponent* groupComponent;
    MeshComponent* meshComponent;
    MaterialComponent* materialComponent;
    UIComponent* uiComponent;
    LightComponent* lightComponent;
    LineComponent* lineComponent;
    PointComponent* pointComponent;
    BoundingBoxComponent* boundingBoxComponent;
    HelperComponent* helperComponent;
    InspectorComponent* inspectorComponent;
    BindingComponent* bindingComponent;
} Entity;

#endif
