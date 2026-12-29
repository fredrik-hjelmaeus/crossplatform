#ifndef OPENGL_H   // If OPENGL_H isn't defined...
#define OPENGL_H   // Define it (with no particular value)

#define MAX_TEXT_CHARS 256

typedef struct RenderState RenderState;


typedef struct AppState AppState;

#include <stdio.h>
#include <stdlib.h>
#include "linmath.h"
#include "opengl_types.h"
#include "ecs-types.h"
#include "geometry.h"
#include "utils.h"


Shaders initShaders(void);
void renderMesh(RenderState *renderState, AppState *app, GpuData* buffer,TransformComponent* transformComponent, Camera* camera,MaterialComponent* material);

GLuint opengl_setupMaterial(const char* vertexPath,const char* fragmentPath);
void setupMesh(Vertex* vertices, int vertexCount, unsigned int* indices, int indexCount, GpuData* buffer);
GLuint setupTexture(RenderState *renderState, TextureData textureData, Stats *stats);

void setupFontTextures(AppState *app, char* fontPath,int fontSize, Stats *stats);
GLuint setupFontAtlas(Stats *stats);
void setupFontMesh(GpuData *buffer);
void renderText(AppState *app, GpuData *buffer, char *text, float x, float y, float scale, Color color);
void renderLine(RenderState* renderState, TransformComponent* transformComponent,LineComponent* lineComponent, Camera* camera,AppState *app);
void renderPoints(GpuData* buffer, TransformComponent* transformComponent, Camera* camera, Color pointColor,float pointSize);
void setupLine(Geometry geometry, LineComponent* lineComponent);
void setupPoints(GLfloat* positions,int numPoints, GpuData* buffer);

// Shadow maps
void depthshadow_createFrameBuffer(GpuData* buffer);
GLuint depthshadow_createDepthTexture(RenderState *renderState,Stats *stats);
void depthshadow_createDepthCubemap(RenderState *renderState, Stats *stats);
void depthshadow_setViewportForDepthMapShadowRender(RenderState *renderState, View view);
void depthshadow_configureFrameBuffer(GpuData* buffer, GLenum textureTarget, GLuint depthMap);

/**
 * @brief Generally called when view are switched
 * buffer is font gpu data
 */
void setFontProjection(GpuData *buffer,View view);
void renderShadows(RenderState *renderState, AppState *app, Stats *stats);
void opengl_printInfo(void);
void opengl_initGpuMeasurement(void);
bool opengl_beginGpuMeasurement(void);
void opengl_endGpuMeasurement(void);
bool opengl_tryGetGpuMilliseconds(double* milliseconds);

#endif // End of the OPENGL_H definition
