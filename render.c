#include "render.h"
#include "stats.h"
#include "app.h"
#include "opengl.h"
#include "ecs.h"
#include "fh-sdl.h"
#include "viewport.h"
#include "lighting.h"
#include "utils.h"

//------------------------------------------------------
// Render variables / Initialization
//------------------------------------------------------
RenderState renderDefaults(void) {
    return (RenderState){
    
    .renderer=NULL,
    .gl_context=NULL,
    .overideDrawMode=GL_TRIANGLES,
    .overrideDrawModeBool=0,

    .drawBoundingBoxes=false,
    .render=true,
    .gpuFontData={0,0,0,0,0,0,GL_TRIANGLES},
    .culling=false,
    .drawCallsCounter=0,
    .debugDrawCalls=false,

    .blinnMode=false,
    .gamma=false,
    .depthMapBuffer={0},
    .frameBuffer={0},
    .depthMap=0,
    .depthCubemap=0,
    .lightSpaceMatrix={{0}},
    .postProcessBuffer={0},
    .showDepthMap=false,
    .shadowWidth=1024,
    .shadowHeight=1024,
    .shadows = true,
    .shaders = {0},
    };
}

void render(RenderState *renderState, AppState *app,Stats *stats){

    stats->frame.meshDrawCalls = 0;
    stats->frame.uiMeshDrawCalls = 0;
    stats->frame.textDrawCalls = 0;
    stats->frame.shadowDrawCalls = 0;

    double gpuMilliseconds;

    if(opengl_tryGetGpuMilliseconds(&gpuMilliseconds))
    {
        stats->gpu.totalMilliseconds += gpuMilliseconds;
        stats->gpu.sampleCount++;
    }

    stats->gpu.elapsedSeconds += app->delta_time;

    if(stats->gpu.elapsedSeconds >= 1.0)
    {
        if(stats->gpu.sampleCount > 0)
        {
            printf(
                "GPU render average: %.3f ms (%u samples)\n",
                stats->gpu.totalMilliseconds / stats->gpu.sampleCount,
                stats->gpu.sampleCount
            );
        }

        stats->gpu = (GpuStats){0};
    }


    // Start timer
    static Measurement measurement = { .name = "render" };
    measureStart(&measurement);
    bool measuringGpu = opengl_beginGpuMeasurement();

    // Clear the entire window
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glEnable(GL_DEPTH_TEST);

    // Set culling
     if(renderState->culling){
        glEnable(GL_CULL_FACE);
        glCullFace(GL_FRONT);
        glFrontFace(GL_CCW);
    }else {
        glDisable(GL_CULL_FACE);
    } 

    // Render without ui on wasm
    #ifdef __EMSCRIPTEN__
    setViewport(app, app->views.full);
     for(int i = 0; i < MAX_ENTITIES; i++) {
        if(app->entities[i].alive == 1) {
            if(app->entities[i].meshComponent->active == 1) { // && app->entities[i].uiComponent->active == 0
                Color* diff = &app->entities[i].materialComponent->diffuse;
                Color* amb = &app->entities[i].materialComponent->ambient;
                Color* spec = &app->entities[i].materialComponent->specular;
                GLfloat shin = app->entities[i].materialComponent->shininess;
                GLuint diffMap = app->entities[i].materialComponent->diffuseMap;
                bool useDiffMap = app->entities[i].materialComponent->useDiffuseMap;
                renderMesh(
                    renderState, 
                    app, 
                    app->entities[i].meshComponent->gpuData,
                    app->entities[i].transformComponent,
                    diff,amb,spec,shin,diffMap,
                    app->views.main.camera,
                    useDiffMap
                );
            }
        }
    }
    #else
   // Native/Desktop
   
   // Render depth map
   // TODO: GL_CULL_FACE to avoid Peter panning?
   if(renderState->shadows){
    createLightSpace(renderState, app);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, renderState->depthMapBuffer.FBO);
    
    glEnable(GL_DEPTH_TEST);
    renderShadows(renderState, app, stats);

    // Enable color buffer writes again
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
   }
  
   // Render main view & 3d objects
   setViewportAndClear(app, app->views.full);
   setFontProjection(&renderState->gpuFontData,app->views.full);
    for(int i = 0; i < MAX_ENTITIES; i++) {
        if(app->entities[i].alive == 1 && app->entities[i].visible) {
            if(app->entities[i].meshComponent->active == 1) {
                if(app->entities[i].uiComponent->active != 1){
                   if(!app->entities[i].materialComponent->isPostProcessMaterial){
                     app->entities[i].meshComponent->gpuData->shaderProgram =
                         app->entities[i].lightComponent->active ? renderState->shaders.light : renderState->shaders.mesh;
                     renderMesh(
                        renderState, 
                        app,  
                        app->entities[i].meshComponent->gpuData, 
                        app->entities[i].transformComponent, 
                        app->views.main.camera,
                        app->entities[i].materialComponent
                    );
                    stats->frame.meshDrawCalls++;
                   }
                    
                }
            }
        }
    } 
    
    // Render GL_LINES & GL_POINTS(particles)
    GLboolean cullingWasEnabled = glIsEnabled(GL_CULL_FACE);
    glDisable(GL_CULL_FACE);
    for(int i = 0; i < MAX_ENTITIES; i++){
        if((app->entities[i].alive == 1 && app->entities[i].lineComponent->active == 1 && app->entities[i].visible) 
        || (app->entities[i].alive == 1 && app->entities[i].pointComponent->active == 1 && app->entities[i].visible)){
            if(app->entities[i].lineComponent->active == 1){
                app->entities[i].lineComponent->gpuData->shaderProgram = renderState->shaders.line;
                renderLine(
                    renderState,
                    app->entities[i].transformComponent,
                    app->entities[i].lineComponent,
                    app->views.main.camera,
                    app
                );
            }
            if(app->entities[i].pointComponent->active == 1){
                // NOTE: point Size is not drawing anything else than 1.0 in windows/wsl2.
                // Get point size range ( use this to debug pointSize or later at init to tell support or not of pointsize )
                //GLfloat    pointSizeRange[2];
                //glGetFloatv ( GL_ALIASED_POINT_SIZE_RANGE, pointSizeRange );
                // Print the point size range
                //printf("Point size range: min = %f, max = %f\n", pointSizeRange[0], pointSizeRange[1]);
                app->entities[i].pointComponent->gpuData->shaderProgram = renderState->shaders.point;
                renderPoints(
                    app->entities[i].pointComponent->gpuData,
                    app->entities[i].transformComponent, 
                    app->views.main.camera, 
                    app->entities[i].pointComponent->color,
                    app->entities[i].pointComponent->pointSize
                );
            }
             
               
            
        }
    }
    if(cullingWasEnabled){
        glEnable(GL_CULL_FACE);
    }

    // Render ui scene & ui objects
    if(app->showUI){
        for(int i = 0; i < MAX_ENTITIES; i++) {
            if(app->entities[i].alive == 1 && app->entities[i].visible) {
                if(app->entities[i].meshComponent->active == 1) {
                            app->entities[i].meshComponent->gpuData->shaderProgram = renderState->shaders.ui;
                            // render ui, could be overhead with switching viewports?. profile.    
                            if(renderState->drawBoundingBoxes){
                                if(app->entities[i].tag == BOUNDING_BOX){
                                    renderMesh(renderState, app, app->entities[i].meshComponent->gpuData,app->entities[i].transformComponent,app->views.ui.camera, app->entities[i].materialComponent);

                                    stats->frame.uiMeshDrawCalls++;
                                }
                            }else {
                                if(app->entities[i].uiComponent->active == 1 && app->entities[i].tag != BOUNDING_BOX){
                                    renderMesh(renderState, app, app->entities[i].meshComponent->gpuData,app->entities[i].transformComponent,app->views.ui.camera, app->entities[i].materialComponent);

                                    stats->frame.uiMeshDrawCalls++;
                                }
                            }
                }
            }
        }
        
        // render ui text
        setFontProjection(&renderState->gpuFontData,app->views.ui);
        glDisable(GL_DEPTH_TEST);
         for(int i = 0; i < MAX_ENTITIES; i++) 
         {
            if(app->entities[i].alive == 1 && app->entities[i].visible) 
            {
                    if(app->entities[i].uiComponent->active == 1)
                    {
                        if(strlen(app->entities[i].uiComponent->text) > 0)
                        {
                            // convert transform position to viewport space
                            vec2 result;
                            convertUIcoordinateToWindowcoordinates(
                                app->views.ui,
                                app->entities[i].transformComponent,
                                app->views.full.rect.height,
                                app->views.full.rect.width,
                                result
                            );
                        
                            // align text center vertically
                            result[1] -= (float)app->characters[0].Size[1] / 4.0;
                            
                            renderText(
                                app, 
                                &renderState->gpuFontData, 
                                app->entities[i].uiComponent->text, 
                                result[0],
                                result[1],
                                (app->charScale * app->windowState.textScale),
                                app->textColor
                            ); 

                            stats->frame.textDrawCalls++;
                        }
                    }
            }
        }  
     }

   
    #endif

    if(measuringGpu)
    {
        opengl_endGpuMeasurement();
    }
    measureEnd(app,&measurement);

    // Swap the window buffers to show the new frame
    static Measurement swapMeasurement = { .name = "swap" };
    measureStart(&swapMeasurement);
    swapWindow(app);
    measureEnd(app, &swapMeasurement);

    showMeshDrawCalls(stats,app);
    showUiMeshDrawCalls(stats,app);
    showTextDrawCalls(stats,app);
    showShadowDrawCalls(stats,app);
}

void showMeshDrawCalls(Stats *stats,AppState *app)
{
    static double drawCallsElapsedSeconds = 0.0;

    drawCallsElapsedSeconds += app->delta_time;

    if(drawCallsElapsedSeconds >= 1.0)
    {
        printf("3D mesh draw calls: %u\n", stats->frame.meshDrawCalls);
        drawCallsElapsedSeconds = 0.0;
    }
}

void showUiMeshDrawCalls(Stats *stats,AppState *app)
{
    static double drawCallsElapsedSeconds = 0.0;

    drawCallsElapsedSeconds += app->delta_time;

    if(drawCallsElapsedSeconds >= 1.0)
    {
        printf("UI mesh draw calls: %u\n", stats->frame.uiMeshDrawCalls);
        drawCallsElapsedSeconds = 0.0;
    }
}

void showTextDrawCalls(Stats *stats,AppState *app)
{
    static double drawCallsElapsedSeconds = 0.0;

    drawCallsElapsedSeconds += app->delta_time;

    if(drawCallsElapsedSeconds >= 1.0)
    {
        printf("text draw calls: %u\n", stats->frame.textDrawCalls);
        drawCallsElapsedSeconds = 0.0;
    }
}

void showShadowDrawCalls(Stats *stats,AppState *app)
{
    static double drawCallsElapsedSeconds = 0.0;

    drawCallsElapsedSeconds += app->delta_time;

    if(drawCallsElapsedSeconds >= 1.0)
    {
        printf("shadow draw calls: %u\n", stats->frame.shadowDrawCalls);
        drawCallsElapsedSeconds = 0.0;
    }
}

