#ifndef APP_H
#define APP_H

#include <SDL2/SDL.h>
#include "ecs-types.h"
#include "scene.h"

#if defined(__linux__)
    #define PLATFORM "Linux"
#elif defined(_WIN32)
    #define PLATFORM "Windows"
#elif defined(__APPLE__)
    #define PLATFORM "macOS"
#elif defined(__EMSCRIPTEN__)
    #define PLATFORM "WebAssembly"
#else
    #define PLATFORM "Unknown"
#endif

#define MAX_LIGHTS 10

// Window dimensions
static const int width = 800;  // If these change, the views defaults should be changed aswell.
static const int height = 600; // If these change, the views defaults should be changed aswell.

typedef struct AppState {
    SDL_Window* window;
    WindowState windowState;
    int running;
    Entity* entities;
    int vertex_count;
    float delta_time;
    Uint32 last_frame_time;
    SceneMode currentSceneMode;
    Views views;
    Character characters[128];
    int fontSize;
    Color textColor;
    float unitScale;
    // For now, scene lights stay here: entity creation and UI editing use them too.
    Light lights[MAX_LIGHTS];
    int lightsCount;
    Arena assetArena;
    Arena uiArena;
    Arena meshArena;
    Arena eventArena;
    
    // For now, asset materials stay here: loading and entity creation own this catalog.
    Material* materials;
    int materialsCount;
    int materialsCapacity;
    int objDataCapacity;
    
    // UI focus and text selection stay here for now; they describe editing state.
    EntityId focusedEntityId;
    float charScale;

    // Interact
    EntityId underMouseId;
    
    EntityId hoveredId;
    EntityId prevHoveredId;
    EntityId wasHoveredThisFrameId;
    EntityId wasUnhoveredThisFrameId;
    
    EntityId prevPressedId;
    EntityId pressedId;
    EntityId wasPressedThisFrameId;
    EntityId wasUnPressedThisFrameId;

    // Cursor
    EntityId cursorEntityId;
    float cursorBlinkTime;
    bool cursorSelectionActive;
    bool deselectCondition;
    float cursorDragStart;
    unsigned int cursorTextSelection[2];

    int frameCount;
    Uint32 prevTick;
    bool showUI;

} AppState;

typedef struct InputState InputState;
typedef struct RenderState RenderState;
typedef struct Stats Stats;

AppState appDefaults(void);
void update(InputState *inputState, RenderState *renderState, AppState *app,Stats *stats);

void initProgram(AppState *app);
void appInit(AppState *app, RenderState *renderState,Stats *stats);
int appRun(AppState *app, RenderState *renderState, InputState *inputState,Stats *stats);

#define ASSET_MEMORY_SIZE 5000000
#define UI_MEMORY_SIZE 5000000
#define MESH_MEMORY_SIZE 5000000

#ifdef DEV_MODE
 /*    #define ASSERT(Expression,message) if (!(Expression)) { fprintf(stderr, "\x1b[31mAssertion failed: %s\x1b[0m\n", message); *(int *)0 = 0; }
    #else  // Tell compiler to do nothing in release mode
     */
    #define ASSERT(Expression, message) \
    if (!(Expression)) { \
        fprintf(stderr, "\x1b[31mAssertion failed: %s\x1b[0m\n", message); \
        abort(); \
    }
#else
    #define ASSERT(Expression, message) ((void)0)
#endif 

#endif // APP_H end
