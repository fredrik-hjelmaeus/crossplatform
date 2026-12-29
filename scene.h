#ifndef SCENE_H
#define SCENE_H

typedef struct RenderState RenderState;
typedef struct Stats Stats;
typedef struct AppState AppState;

typedef enum {
  SCENE_MODE_NONE, // No input,event or update occurs
  SCENE_MODE_NORMAL, // Input,event & update
  SCENE_MODE_LOADING, // No input or event, show loading dialog.Maybe update ?
  SCENE_MODE_COUNT,
} SceneMode;

void scene_changeMode(SceneMode mode,AppState *app);
void scene_init(RenderState *renderState, AppState *app,Stats *stats);

void randomizeSceneAmbientColor(AppState *app);

#endif // SCENE_H
