#include "stats.h"
#include "render.h"
#include "types.h"
#include "linmath.h"
#include "app.h"
#include "opengl.h"
#include "api.h"
#include "ecs.h"



/**
 * Draws a mesh line using GL_TRIANGLES
 * For now a segment only, so two vertices max
 */
void setupLine(Geometry geometry, LineComponent *lineComponent) {
    const float *vertices = geometry.vertices;
    size_t vertexCount = geometry.vertexCount;
    const unsigned int *indices = geometry.indices;
    size_t indexCount = geometry.indexCount;

    GpuData *buffer = lineComponent->gpuData;

    buffer->numIndicies = indexCount;
    buffer->drawMode = GL_TRIANGLES;
    buffer->vertexCount = vertexCount;
    glGenVertexArrays(1, &(buffer->VAO));
    glGenBuffers(1, &(buffer->VBO));
    glGenBuffers(1, &buffer->EBO);
    glBindVertexArray(buffer->VAO);

    // Bind/Activate VBO
    glBindBuffer(GL_ARRAY_BUFFER, buffer->VBO);

    // Copy vertices to buffer
    glBufferData(GL_ARRAY_BUFFER, vertexCount * 2 * sizeof(GLfloat), vertices, GL_STATIC_DRAW);

     // Bind/Activate EBO
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, buffer->EBO);

    // Copy indices to buffer
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indexCount * sizeof(unsigned int), indices, GL_STATIC_DRAW);
    
    // Position attribute
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(GLfloat), (GLvoid*)0);
    glEnableVertexAttribArray(0);

    // Unbind VBO/buffer
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    // Unbind VAO/vertex array
    glBindVertexArray(0);
}

/** 
 * @brief Setup buffer to render GL_POINTS. Very similar to setupMesh, 
 * only difference is that we only need position attributes & not prepared for indexed draws using a EBO.
*/
void setupPoints(GLfloat *positions, int numPoints, GpuData *buffer)
{
    buffer->numIndicies = 0;
    buffer->drawMode = GL_POINTS;
    buffer->vertexCount = numPoints;
    glGenVertexArrays(1, &(buffer->VAO));
    glGenBuffers(1, &(buffer->VBO));
    glGenBuffers(1, &buffer->EBO);
    glBindVertexArray(buffer->VAO);

    // Bind/Activate VBO
    glBindBuffer(GL_ARRAY_BUFFER, buffer->VBO);

    // Copy vertices/points to buffer
    glBufferData(GL_ARRAY_BUFFER, numPoints * sizeof(vec3), positions, GL_STATIC_DRAW);

    // Position attribute
    glVertexAttribPointer(0 , 3, GL_FLOAT, GL_FALSE, 3 * sizeof(GLfloat), (GLvoid*)0);
    glEnableVertexAttribArray(0);

    // Unbind VBO/buffer
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    // Unbind VAO/Vertex array
    glBindVertexArray(0);
}

void depthshadow_createFrameBuffer(GpuData *buffer)
{
    glGenFramebuffers(1, &buffer->FBO);
    glBindFramebuffer(GL_FRAMEBUFFER, buffer->FBO);
}

// Inspect GPU texture formats here; Stats only receives dimensions and bit counts.
static void addBoundTextureToStats(Stats *stats, GLenum target, bool hasMipmaps)
{
    GLint width = 0, height = 0;
    glGetTexLevelParameteriv(target, 0, GL_TEXTURE_WIDTH, &width);
    glGetTexLevelParameteriv(target, 0, GL_TEXTURE_HEIGHT, &height);

    GLenum components[] = {
        GL_TEXTURE_RED_SIZE, GL_TEXTURE_GREEN_SIZE,
        GL_TEXTURE_BLUE_SIZE, GL_TEXTURE_ALPHA_SIZE, GL_TEXTURE_DEPTH_SIZE
    };
    unsigned int bitsPerPixel = 0;
    for(size_t i = 0; i < sizeof(components) / sizeof(components[0]); i++)
    {
        GLint bits = 0;
        glGetTexLevelParameteriv(target, 0, components[i], &bits);
        bitsPerPixel += (unsigned int)bits;
    }

    stats_addTexture(stats, width, height, bitsPerPixel, hasMipmaps);
}

GLuint depthshadow_createDepthTexture(RenderState *renderState,Stats *stats)
{
    GLuint texture;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT, renderState->shadowWidth, renderState->shadowHeight, 0, GL_DEPTH_COMPONENT, GL_FLOAT, NULL);

    GLint depthBits = 0;
    // Read back the bits for stats
    glGetTexLevelParameteriv(
        GL_TEXTURE_2D,
        0,
        GL_TEXTURE_DEPTH_SIZE,
        &depthBits
    );

    stats_addTexture(stats, renderState->shadowWidth,
                     renderState->shadowHeight, (unsigned int)depthBits, false);

    printf(
        "Shadow texture: %d x %d, depth: %i bits\n",
        renderState->shadowWidth,
        renderState->shadowHeight,
        depthBits
    );

    //glTexParameteri ( GL_TEXTURE_2D,  GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE );
    //glTexParameteri ( GL_TEXTURE_2D,  GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL );
    glTexParameteri ( GL_TEXTURE_2D,  GL_TEXTURE_COMPARE_MODE, GL_NONE );
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER); // GL_CLAMP_TO_EDGE?
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER); // GL_CLAMP_TO_EDGE?
    float borderColor[] = {0.0f, 1.0f, 0.0f, 1.0f}; // RGBA: bright green
    glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, borderColor);

    return texture;
}

void depthshadow_createDepthCubemap(RenderState *renderState, Stats *stats)
{
    glGenTextures(1, &renderState->depthCubemap);
    glBindTexture(GL_TEXTURE_CUBE_MAP, renderState->depthCubemap);
    for (unsigned int i = 0; i < 6; ++i)
    {
        glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0, GL_DEPTH_COMPONENT, renderState->shadowWidth, renderState->shadowHeight, 0, GL_DEPTH_COMPONENT, GL_FLOAT, NULL);
        addBoundTextureToStats(stats, GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, false);
    }
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
}

void depthshadow_configureFrameBuffer(GpuData *buffer,GLenum textureTarget, GLuint depthMap)
{
    glBindFramebuffer(GL_FRAMEBUFFER, buffer->FBO);
    glFramebufferTexture2D( GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, textureTarget, depthMap, 0);
    //glDrawBuffer(GL_NONE);
   // glReadBuffer(GL_NONE);
    if(glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
    {
        printf("Error: Framebuffer is not complete!\n");
    }
}

void depthshadow_setViewportForDepthMapShadowRender(RenderState *renderState, View view){
   
    // Set the viewport
    glViewport(0, 0, renderState->shadowWidth, renderState->shadowHeight);

     // Set the clear color
    glClearColor(view.clearColor.r, view.clearColor.g, view.clearColor.b, view.clearColor.a);

    // Clear the viewport
    glClear(GL_DEPTH_BUFFER_BIT);
    
}

void renderShadows(RenderState *renderState, AppState *app, Stats *stats)
{
    for(int k = 0; k < app->lightsCount; k++)  // k is light
    {
        // Skip inactive lights
        if(app->entities[app->lights[k].entityId].alive != 1 || 
            !app->entities[app->lights[k].entityId].lightComponent->active ||
            !app->entities[app->lights[k].entityId].lightComponent->castShadows 
        ) continue;

        switch(app->lights[k].lightType)
         {
            case POINT:
                for(int j = 0; j < 6; j++) // j is cube-side texture
                {
                        // Set correct framebuffer texture
                        depthshadow_configureFrameBuffer(
                            &renderState->depthMapBuffer,
                            GL_TEXTURE_CUBE_MAP_POSITIVE_X + j,
                            renderState->depthCubemap
                        );
                        
                        // Clear the texture
                        depthshadow_setViewportForDepthMapShadowRender(renderState, app->views.full);
                        
                        // Set the light/render position
                        glUseProgram(renderState->depthMapBuffer.shaderProgram);
                        glUniformMatrix4fv(glGetUniformLocation(renderState->depthMapBuffer.shaderProgram, "lightSpaceMatrix"), 1, GL_FALSE, (const GLfloat*)&renderState->lightSpaceMatrix[app->lights[k].lightSpaceMatrixIndex[j]][0][0]);  
                        
                        for(int i = 0; i < MAX_ENTITIES; i++) // i is entity
                        {
                            if(app->entities[i].alive == 1) 
                            {
                                if(app->entities[i].meshComponent->active == 1 && app->entities[i].meshComponent->castShadows) {
                                    if(app->entities[i].uiComponent->active != 1){
                                        if(!app->entities[i].materialComponent->isPostProcessMaterial){

                                            // Set object position
                                            TransformComponent* transformComponent = app->entities[i].transformComponent;
                                            unsigned int modelLoc = glGetUniformLocation(renderState->depthMapBuffer.shaderProgram, "model");
                                            glUniformMatrix4fv(modelLoc, 1, GL_FALSE, &transformComponent->transform[0][0]);

                                            // Set object geometry
                                            GpuData* buffer = app->entities[i].meshComponent->gpuData;
                                            glBindVertexArray(buffer->VAO);

                                            // Draw
                                            if(buffer->numIndicies != 0)
                                            {
                                                glDrawElements(
                                                    buffer->drawMode, 
                                                    buffer->numIndicies,
                                                    GL_UNSIGNED_INT, 0);
                                            }
                                            else
                                            {
                                                glDrawArrays(buffer->drawMode, 0, buffer->vertexCount);
                                            }

                                            stats->frame.shadowDrawCalls++;

                                            // debug drawcalls
                                            if(renderState->debugDrawCalls){
                                                    captureDrawCalls(renderState->shadowWidth,renderState->shadowHeight, renderState->drawCallsCounter++);
                                            }

                                            glBindVertexArray(0);
                                            glBindTexture(GL_TEXTURE_2D, 0);
                                        }
                                    }
                                }
                            }
                        }
                    }
            break;

            case SPOT:
            case DIRECTIONAL:
                // Set correct framebuffer texture
                depthshadow_configureFrameBuffer(
                    &renderState->depthMapBuffer,
                    GL_TEXTURE_2D,
                    app->lights[k].shadowTexture
                );
                // Clear the texture
                depthshadow_setViewportForDepthMapShadowRender(renderState, app->views.full);

                // Set the light/render position
                glUseProgram(renderState->depthMapBuffer.shaderProgram);
                GLint sm = glGetUniformLocation(renderState->depthMapBuffer.shaderProgram, "lightSpaceMatrix");
                glUniformMatrix4fv(
                    sm,       // location id to update on gpu
                    1,        // uploading one matrix
                    GL_FALSE, // No transpose of matrix
                    (const GLfloat*)&renderState->lightSpaceMatrix[app->lights[k].lightSpaceMatrixIndex[0]][0][0]
                );

                 for(int i = 0; i < MAX_ENTITIES; i++) // i is entity
                    {
                            if(app->entities[i].alive == 1) 
                            {
                                if(app->entities[i].meshComponent->active == 1 && app->entities[i].meshComponent->castShadows) {
                                    if(app->entities[i].uiComponent->active != 1)
                                    {
                                        if(!app->entities[i].materialComponent->isPostProcessMaterial)
                                        {
                                            // Set object position
                                            TransformComponent* transformComponent = app->entities[i].transformComponent;
                                            unsigned int modelLoc = glGetUniformLocation(renderState->depthMapBuffer.shaderProgram, "model");
                                            glUniformMatrix4fv(modelLoc, 1, GL_FALSE, &transformComponent->transform[0][0]);

                                            // Set object geometry
                                            GpuData* buffer = app->entities[i].meshComponent->gpuData;
                                            glBindVertexArray(buffer->VAO);
                                            
                                            // Draw
                                            if(buffer->numIndicies != 0)
                                            {
                                                glDrawElements(
                                                    buffer->drawMode, 
                                                    buffer->numIndicies,
                                                    GL_UNSIGNED_INT, 0);
                                            }
                                            else
                                            {
                                                glDrawArrays(buffer->drawMode, 0, buffer->vertexCount);
                                            }

                                            stats->frame.shadowDrawCalls++;

                                              // debug drawcalls
                                            if(renderState->debugDrawCalls){
                                                captureDrawCalls(renderState->shadowWidth,renderState->shadowHeight, renderState->drawCallsCounter++);
                                            }

                                            glBindVertexArray(0);
                                            glBindTexture(GL_TEXTURE_2D, 0);
                                        }
                                    }
                                }
                            }
                    }
            break;

            default: 
                printf("Error: Unknown light type!\n");
            break;
        }
    }
}

/** 
 * @brief Setup buffer to render a mesh.
*/
void setupMesh(Vertex* vertices, int vertexCount, unsigned int* indices, int indexCount, GpuData* buffer) {

    buffer->numIndicies = indexCount;
    glGenVertexArrays(1, &(buffer->VAO));
    glGenBuffers(1, &(buffer->VBO));
    glGenBuffers(1, &buffer->EBO);
    glBindVertexArray(buffer->VAO);

    // Bind/Activate VBO
    glBindBuffer(GL_ARRAY_BUFFER, buffer->VBO);

    // Copy vertices to buffer
    glBufferData(GL_ARRAY_BUFFER, vertexCount * sizeof(Vertex), vertices, GL_STATIC_DRAW);

    // Bind/Activate EBO
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, buffer->EBO);

    // Copy indices to buffer
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indexCount * sizeof(unsigned int), indices, GL_STATIC_DRAW);

    // This line tells OpenGL how to interpret the vertex data
    // Position attribute
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 11 * sizeof(GLfloat), (GLvoid*)0);
    glEnableVertexAttribArray(0);

    // Color attribute
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 11 * sizeof(GLfloat), (GLvoid*)(3 * sizeof(GLfloat)));
    glEnableVertexAttribArray(1);
    
    // Texture attribute
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 11 * sizeof(GLfloat), (GLvoid*)(6 * sizeof(GLfloat)));
    glEnableVertexAttribArray(2);

    // Normal attribute
    glVertexAttribPointer(3, 3, GL_FLOAT, GL_FALSE, 11 * sizeof(GLfloat), (GLvoid*)(8 * sizeof(GLfloat)));
    glEnableVertexAttribArray(3);

    // Unbind VBO/buffer
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    // Unbind VAO/vertex array
    glBindVertexArray(0);
}

GLuint opengl_setupMaterial(const char* vertexPath,const char* fragmentPath)
{
    #ifdef __EMSCRIPTEN__
        char* vertexShaderSource = readFile("shaders/wasm/mesh_vertex_wasm.glsl"); // TODO: fix path
        char* fragmentShaderSource = readFile("shaders/wasm/mesh_fragment_wasm.glsl"); // TODO: fix path
    #else
        char* vertexShaderSource = readFile(vertexPath);
        char* fragmentShaderSource = readFile(fragmentPath);
    #endif
    GLuint vertexShader = 0, fragmentShader = 0, shader = 0;
    GLint success;
    GLchar infoLog[512];

    if (!vertexShaderSource || !fragmentShaderSource) {
        fprintf(stderr, "Error loading shaders: %s / %s\n", vertexPath, fragmentPath);
        goto failure;
    }

    // Compile shaders
    vertexShader = glCreateShader(GL_VERTEX_SHADER);
    if (!vertexShader) goto failure;
    glShaderSource(vertexShader, 1, (const GLchar* const*)&vertexShaderSource, NULL);
    glCompileShader(vertexShader);
    // Check for shader compile errors
    glGetShaderiv(vertexShader, GL_COMPILE_STATUS, &success);
    if (!success) {
        glGetShaderInfoLog(vertexShader, sizeof(infoLog), NULL, infoLog);
        fprintf(stderr, "ERROR::SHADER::VERTEX::COMPILATION_FAILED %s\n%s\n", vertexPath, infoLog);
        goto failure;
    }

    // Fragment shader
    fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    if (!fragmentShader) goto failure;
    glShaderSource(fragmentShader, 1, (const GLchar* const*)&fragmentShaderSource, NULL);
    glCompileShader(fragmentShader);
    // Check for shader compile errors
    glGetShaderiv(fragmentShader, GL_COMPILE_STATUS, &success);
    if (!success) {
        glGetShaderInfoLog(fragmentShader, sizeof(infoLog), NULL, infoLog);
        fprintf(stderr, "ERROR::SHADER::FRAGMENT::COMPILATION_FAILED %s\n%s\n", fragmentPath, infoLog);
        goto failure;
    }

    // Link shaders
    shader = glCreateProgram();
    if (!shader) goto failure;
    glAttachShader(shader, vertexShader);
    glAttachShader(shader, fragmentShader);
    glLinkProgram(shader);
    // Check for linking errors
    glGetProgramiv(shader, GL_LINK_STATUS, &success);
    if (!success) {
        glGetProgramInfoLog(shader, sizeof(infoLog), NULL, infoLog);
        fprintf(stderr, "ERROR::SHADER::PROGRAM::LINKING_FAILED %s / %s\n%s\n", vertexPath, fragmentPath, infoLog);
        goto failure;
    }

    // free memory of shader sources
    free(vertexShaderSource);
    free(fragmentShaderSource);
    glDetachShader(shader, vertexShader);
    glDetachShader(shader, fragmentShader);
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);
    return shader;

failure:
    free(vertexShaderSource);
    free(fragmentShaderSource);
    if (shader) glDeleteProgram(shader);
    if (vertexShader) glDeleteShader(vertexShader);
    if (fragmentShader) glDeleteShader(fragmentShader);
    return 0;
}

Shaders initShaders(void)
{
    Shaders shaders = {0};
    shaders.mesh  = opengl_setupMaterial("shaders/mesh_vertex.glsl", "shaders/mesh_fragment.glsl");
    shaders.bevel = opengl_setupMaterial("shaders/mesh_bevel_line_vertex.glsl","shaders/line_fragment.glsl");
    shaders.light = opengl_setupMaterial("shaders/light_vertex.glsl", "shaders/light_fragment.glsl");
    shaders.line  = opengl_setupMaterial("shaders/mesh_line_vertex.glsl", "shaders/line_fragment.glsl");
    shaders.ui    = opengl_setupMaterial("shaders/ui_vertex.glsl", "shaders/ui_fragment.glsl");
    shaders.text  = opengl_setupMaterial("shaders/text_vertex.glsl", "shaders/text_fragment.glsl");
    shaders.point = opengl_setupMaterial("shaders/point_vertex.glsl", "shaders/point_fragment.glsl");
    shaders.depth = opengl_setupMaterial("shaders/depthMapBuffer_vert.glsl", "shaders/depthMapBuffer_frag.glsl");
    ASSERT(shaders.mesh && shaders.bevel && shaders.light && shaders.line &&
           shaders.ui && shaders.text && shaders.point && shaders.depth,
           "Failed to initialize shared shader programs");
    return shaders;
}
   // printf("OpenGL ES version: %s\n", glGetString(GL_VERSION));
   // printf("Shader program: %d\n", buffer->shaderProgram);

/*
 * Renders a thick line with bevels.
 * Width is screen pixels adapted.
 * 
 * Missing: miter joins,close polyline, transparancy, aa-handling
 * Cons: separate drawcalls for segment & bevel = (not best performance)
 * 
 */
void renderLine(
    RenderState* renderState,
    TransformComponent* transformComponent, 
    LineComponent* lineComponent, 
    Camera* camera, 
    AppState *app
){
    // Check if camera is NULL
    if (camera == NULL) {
        fprintf(stderr, "Error: camera is NULL\n");
        return;
    }

    GpuData* buffer = lineComponent->gpuData;
     
   // Set shader
   glUseProgram(buffer->shaderProgram);

   // Set uniforms
   GLint lineWidth = glGetUniformLocation(buffer->shaderProgram, "lineWidth");
   glUniform1f(lineWidth, lineComponent->width);

   GLint viewport[4];
   glGetIntegerv(GL_VIEWPORT, viewport);

   GLint viewportSize = glGetUniformLocation(buffer->shaderProgram, "viewportSize");
   glUniform2f(viewportSize, (float)viewport[2], (float)viewport[3]);

   GLint lineStartLoc = glGetUniformLocation(buffer->shaderProgram, "lineStart");
   GLint lineEndLoc = glGetUniformLocation(buffer->shaderProgram, "lineEnd");

   GLint lineColorLoc = glGetUniformLocation(buffer->shaderProgram, "lineColor");
   glUniform4f(lineColorLoc, lineComponent->color.r,lineComponent->color.g,lineComponent->color.b,lineComponent->color.a);
   
   GLint modelLoc = glGetUniformLocation(buffer->shaderProgram, "model");
   GLint viewLoc =  glGetUniformLocation(buffer->shaderProgram, "view");
   GLint projLoc =  glGetUniformLocation(buffer->shaderProgram, "projection");

   glUniformMatrix4fv(modelLoc,1,GL_FALSE,&transformComponent->transform[0][0]);
   glUniformMatrix4fv(viewLoc, 1,GL_FALSE,&camera->view[0][0]);
   glUniformMatrix4fv(projLoc, 1, GL_FALSE,&camera->projection[0][0]);

  // Bind buffer
  glBindVertexArray(buffer->VAO);

  GLint capStartLoc = glGetUniformLocation(buffer->shaderProgram, "capStart");
  GLint capEndLoc = glGetUniformLocation(buffer->shaderProgram, "capEnd");
  
  for (int i = 0; i < lineComponent->pointCount - 1; i++) {
      // Start cap
      glUniform1i(capStartLoc, i == 0);

      // End cap
      glUniform1i(capEndLoc, i == lineComponent->pointCount - 2);

      // Segment points
      glUniform3fv(lineStartLoc, 1, lineComponent->points[i]);
      glUniform3fv(lineEndLoc, 1, lineComponent->points[i + 1]);
      
      // Draw
      glDrawElements(GL_TRIANGLES, buffer->numIndicies, GL_UNSIGNED_INT, (void*)0);
  }

    // Render a bevel triangle at each interior point.
    if (lineComponent->pointCount >= 3) {
        GLuint program = renderState->shaders.bevel;
        glUseProgram(program);

        glUniformMatrix4fv(glGetUniformLocation(program, "model"),
        1, GL_FALSE,&transformComponent->transform[0][0]);
        glUniformMatrix4fv(glGetUniformLocation(program, "view"), 1, GL_FALSE, &camera->view[0][0]);
        glUniformMatrix4fv(glGetUniformLocation(program, "projection"),1, GL_FALSE, &camera->projection[0][0]);
        
        glUniform1f(glGetUniformLocation(program, "lineWidth"), lineComponent->width);

        glUniform2f(glGetUniformLocation(program, "viewportSize"), (float)viewport[2], (float)viewport[3]);

      
        Color color = lineComponent->color;

        glUniform4f(glGetUniformLocation(program, "lineColor"),
                    color.r, color.g, color.b, color.a);
        
      

     
        GLint pointALoc = glGetUniformLocation(program, "pointA");
        GLint pointBLoc = glGetUniformLocation(program, "pointB");
        GLint pointCLoc = glGetUniformLocation(program, "pointC");

        for (int i = 1; i < lineComponent->pointCount - 1; i++) {
            glUniform3fv(pointALoc, 1, lineComponent->points[i - 1]);
            glUniform3fv(pointBLoc, 1, lineComponent->points[i]);
            glUniform3fv(pointCLoc, 1, lineComponent->points[i + 1]);
            // Draw
            glDrawArrays(GL_TRIANGLES, 0, 3);
        }

        /* if (depthWasEnabled) {
            glEnable(GL_DEPTH_TEST);
        } */
    }


  // Unbind buffer
  glBindVertexArray(0);
}

void renderPoints(GpuData *buffer, TransformComponent *transformComponent, Camera *camera, Color pointColor, float pointSize)
{
    // Check if camera is NULL
    if(camera == NULL){
        fprintf(stderr, "Error: camera is NULL\n");
        return;
    }

    // Set shader
    glUseProgram(buffer->shaderProgram);

    // Set uniforms
    GLint pointColorLoc = glGetUniformLocation(buffer->shaderProgram, "pointColor");
    glUniform4f(pointColorLoc, pointColor.r,pointColor.g,pointColor.b,pointColor.a);

    GLint pointSizeLoc = glGetUniformLocation(buffer->shaderProgram, "pointSize");
    glUniform1f(pointSizeLoc, pointSize);

    GLint modelLoc = glGetUniformLocation(buffer->shaderProgram, "model");
    GLint viewLoc =  glGetUniformLocation(buffer->shaderProgram, "view");
    GLint projLoc =  glGetUniformLocation(buffer->shaderProgram, "projection");

    glUniformMatrix4fv(modelLoc,1,GL_FALSE,&transformComponent->transform[0][0]);
    glUniformMatrix4fv(viewLoc, 1,GL_FALSE,&camera->view[0][0]);
    glUniformMatrix4fv(projLoc, 1, GL_FALSE,&camera->projection[0][0]);

     // Bind buffer
    glBindVertexArray(buffer->VAO);
  
    glDrawArrays(buffer->drawMode,0,buffer->vertexCount);

    // Unbind buffer
    glBindVertexArray(0);
}

/**
 * @brief Render a mesh
 * Further optimizations:
 * Cache Uniform Locations: Cache the uniform locations during shader initialization to avoid querying them every frame.
 * Update Uniforms Only When Necessary: Track changes to uniform values and update them only when they change.
 * Use Uniform Buffer Objects (UBOs): For frequently changing uniforms, consider using UBOs to batch updates and reduce the number of API calls.
 * Minimize State Changes: Reduce the number of state changes (e.g., binding textures, shaders) by grouping draw calls that use the same state.
 * Ex of caching uniform locations:
 * typedef struct {
    GLuint shaderProgram;
    GLint modelLoc;
    GLint viewLoc;
    GLint projectionLoc;
    GLint colorLoc;
    GLint ambientLoc;
    GLint useDiffuseMapLoc;
    GLint texture1Loc;
} ShaderProgram;

void initializeShaderProgram(ShaderProgram* shaderProgram, const char* vertexPath, const char* fragmentPath) {
    // Compile and link shaders (not shown)
    shaderProgram->shaderProgram = compileAndLinkShaders(vertexPath, fragmentPath);

    // Cache uniform locations
    shaderProgram->modelLoc = glGetUniformLocation(shaderProgram->shaderProgram, "model");
    shaderProgram->viewLoc = glGetUniformLocation(shaderProgram->shaderProgram, "view");
    shaderProgram->projectionLoc = glGetUniformLocation(shaderProgram->shaderProgram, "projection");
    shaderProgram->colorLoc = glGetUniformLocation(shaderProgram->shaderProgram, "color");
    shaderProgram->ambientLoc = glGetUniformLocation(shaderProgram->shaderProgram, "ambient");
    shaderProgram->useDiffuseMapLoc = glGetUniformLocation(shaderProgram->shaderProgram, "useDiffuseMap");
    shaderProgram->texture1Loc = glGetUniformLocation(shaderProgram->shaderProgram, "texture1");
}
 */
void renderMesh(
    RenderState *renderState, 
    AppState *app, 
    GpuData* buffer,
    TransformComponent* transformComponent, 
    Camera* camera,
    MaterialComponent* material
) 
{
 
    // Check if camera is NULL
    if (camera == NULL) {
        fprintf(stderr, "Error: camera is NULL\n");
        return;
    }
     
    // Set shader
    glUseProgram(buffer->shaderProgram);

    // Assign diffuseMap to texture1 slot
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, material->diffuseMap);
    glUniform1i(glGetUniformLocation(buffer->shaderProgram, "material.diffuse"), 0);

    GLint hasDiffuseMapLocation = glGetUniformLocation(buffer->shaderProgram, "material.hasDiffuseMap");
    if(material->isPostProcessMaterial){
        if(!renderState->showDepthMap) return;
        
        material->diffuseMap = renderState->depthMap;
    }
    if (material->material_flags & MATERIAL_DIFFUSEMAP_ENABLED) {
        glUniform1i(hasDiffuseMapLocation, 1);
    }else{
        glUniform1i(hasDiffuseMapLocation, 0);
    }
    GLint isBlinnLocation = glGetUniformLocation(buffer->shaderProgram, "blinn");
    if(material->material_flags & MATERIAL_BLINN_ENABLED || renderState->blinnMode){
        glUniform1i(isBlinnLocation,1);
    }else {
        glUniform1i(isBlinnLocation,0);    
    }
    GLint gammaLocation = glGetUniformLocation(buffer->shaderProgram, "gamma");
    if(renderState->gamma){
        glUniform1i(gammaLocation,1);
    }else {
        glUniform1i(gammaLocation,0);    
    }
  

    // Assign specularMap to texture2 slot
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, material->specularMap);
    glUniform1i(glGetUniformLocation(buffer->shaderProgram, "material.specular"), 1);

    // Assign cubeDepthMap to texture4 slot
    glActiveTexture(GL_TEXTURE3);
    glBindTexture(GL_TEXTURE_CUBE_MAP, renderState->depthCubemap);
    glUniform1i(glGetUniformLocation(buffer->shaderProgram, "cubeShadowMap"), 3);

    // Set far plane uniform
    glUniform1f(glGetUniformLocation(buffer->shaderProgram, "far_plane"), camera->far); // TODO, use projCoord.z instead and remove this?

    // Set diffuseMapOpacity uniform
    glUniform1f(glGetUniformLocation(buffer->shaderProgram, "material.diffuseMapOpacity"), material->diffuseMapOpacity);

    // Set the diffuseColor uniform
    GLint diffuseColorLocation = glGetUniformLocation(buffer->shaderProgram, "material.diffuseColor");
    glUniform4f(diffuseColorLocation, material->diffuse.r, material->diffuse.g, material->diffuse.b, material->diffuse.a);

    // Set the ambient uniform
    GLint ambientLocation = glGetUniformLocation(buffer->shaderProgram, "ambient");
    glUniform4f(ambientLocation, material->ambient.r, material->ambient.g, material->ambient.b, material->ambient.a);

    // Set the shininess uniform
    GLint shininessLocation = glGetUniformLocation(buffer->shaderProgram, "material.shininess");
    glUniform1f(shininessLocation, material->shininess);

    // Set the specular uniform
    GLint specularLocation = glGetUniformLocation(buffer->shaderProgram, "specular");
    glUniform4f(specularLocation, material->specular.r, material->specular.g, material->specular.b, material->specular.a);

        int spotLightCount = 0;
        int directionalLightCount = 0;
        int pointLightCount = 0;
        char uniformName[64];
    for(int i = 0; i < app->lightsCount; i++){
        int lightType = app->lights[i].lightType;
        Entity* lightEntity =  &app->entities[app->lights[i].entityId];
        LightComponent* light = lightEntity->lightComponent;
        // Scale copies for GPU upload; keep the editable colors unchanged.
        Color lightDiffuse = light->diffuse;
        Color lightSpecular = light->specular;
        lightDiffuse.r *= light->intensity;
        lightDiffuse.g *= light->intensity;
        lightDiffuse.b *= light->intensity;
        lightSpecular.r *= light->intensity;
        lightSpecular.g *= light->intensity;
        lightSpecular.b *= light->intensity;


      //  printf("lightEntity->lightComponent->castShadows %d %d \n",lightEntity->id,lightEntity->lightComponent->castShadows);
        
       // GLint castShadowLocation = glGetUniformLocation(buffer->shaderProgram, "castShadows");
       // glUniform1i(castShadowLocation,lightEntity->lightComponent->castShadows); 
        
        
        if(lightType == SPOT && spotLightCount < 1){
            // Set lightColor uniform
            GLint lightColorLocation = glGetUniformLocation(buffer->shaderProgram, "lightColor");
            glUniform3f(lightColorLocation, 1.0f,1.0f,0.0f);

            // Set the light ambient uniform 
            sprintf(uniformName, "spotLights[%d].ambient", spotLightCount);
            GLint lightAmbientLocation = glGetUniformLocation(buffer->shaderProgram, uniformName);
            glUniform3f(lightAmbientLocation, lightEntity->lightComponent->ambient.r, lightEntity->lightComponent->ambient.g, lightEntity->lightComponent->ambient.b);

            // Set the light diffuse uniform
            sprintf(uniformName, "spotLights[%d].diffuse", spotLightCount);
            GLint lightDiffuseLocation = glGetUniformLocation(buffer->shaderProgram, uniformName);
            glUniform3f(lightDiffuseLocation, lightDiffuse.r, lightDiffuse.g, lightDiffuse.b);

            // Set the light specular uniform
            sprintf(uniformName, "spotLights[%d].specular", spotLightCount);
            GLint lightSpecularLocation = glGetUniformLocation(buffer->shaderProgram, uniformName);
            glUniform3f(lightSpecularLocation, lightSpecular.r, lightSpecular.g, lightSpecular.b);

            // Set the light position uniform
            sprintf(uniformName, "spotLights[%d].position", spotLightCount);
            GLint lightPositionLocation = glGetUniformLocation(buffer->shaderProgram,uniformName);
            glUniform3f(lightPositionLocation, lightEntity->transformComponent->position[0], lightEntity->transformComponent->position[1], lightEntity->transformComponent->position[2]);
        
            // Set the light direction uniform
            sprintf(uniformName, "spotLights[%d].direction", spotLightCount);
            GLint lightDirLocation = glGetUniformLocation(buffer->shaderProgram, uniformName);
            glUniform3f(lightDirLocation, lightEntity->lightComponent->direction[0], lightEntity->lightComponent->direction[1], lightEntity->lightComponent->direction[2]);

            // Set the light constant uniform
            sprintf(uniformName, "spotLights[%d].constant", spotLightCount);
            GLint lightConstantLocation = glGetUniformLocation(buffer->shaderProgram, uniformName);
            glUniform1f(lightConstantLocation, lightEntity->lightComponent->constant);

            // Set the light linear uniform
            sprintf(uniformName, "spotLights[%d].linear", spotLightCount);
            GLint lightLinearLocation = glGetUniformLocation(buffer->shaderProgram, uniformName);
            glUniform1f(lightLinearLocation, lightEntity->lightComponent->linear);

            // Set the light quadratic uniform
            sprintf(uniformName, "spotLights[%d].quadratic", spotLightCount);
            GLint lightQuadraticLocation = glGetUniformLocation(buffer->shaderProgram, uniformName);
            glUniform1f(lightQuadraticLocation, lightEntity->lightComponent->quadratic);

            // Set the light cutOff uniform
            sprintf(uniformName, "spotLights[%d].cutOff", spotLightCount);
            GLint lightCutOffLocation = glGetUniformLocation(buffer->shaderProgram, uniformName);
            glUniform1f(lightCutOffLocation, lightEntity->lightComponent->cutOff);

            // Set the light outerCutOff uniform
            sprintf(uniformName, "spotLights[%d].outerCutOff", spotLightCount);
            GLint lightOuterCutOffLocation = glGetUniformLocation(buffer->shaderProgram, uniformName);
            glUniform1f(lightOuterCutOffLocation, lightEntity->lightComponent->outerCutOff);

            spotLightCount++;
        }
        if(lightType == DIRECTIONAL && directionalLightCount < 2)
        {
            // Where to read the texture from
            int textureUnit = 4 + directionalLightCount;

            glActiveTexture(GL_TEXTURE0 + textureUnit);
            glBindTexture(GL_TEXTURE_2D, app->lights[i].shadowTexture); // id for the texture

            snprintf(
                uniformName, sizeof(uniformName),
                "shadowMaps[%d]", directionalLightCount // place in shader samplerarray
            );

            glUniform1i(
                glGetUniformLocation(buffer->shaderProgram, uniformName),
                textureUnit
            );

            // Set cast shadows uniform
            snprintf(uniformName, sizeof(uniformName),"dirLights[%d].castShadows", directionalLightCount);
            GLint castShadowLocation = glGetUniformLocation(buffer->shaderProgram, uniformName);
            glUniform1i(castShadowLocation,lightEntity->lightComponent->castShadows); 

            // Set space index uniform
            snprintf(uniformName, sizeof(uniformName),"dirLights[%d].lightSpaceIndex", directionalLightCount);
            GLint lightSpaceIndexLocation = glGetUniformLocation(buffer->shaderProgram, uniformName);
            glUniform1i(lightSpaceIndexLocation, app->lights[i].lightSpaceMatrixIndex[0]);

             // Set lightColor uniform
            GLint lightColorLocation = glGetUniformLocation(buffer->shaderProgram, "lightColor");
            glUniform3f(lightColorLocation, 1.0f,0.0f,0.0f);

            // Set the light ambient uniform
            snprintf(uniformName, sizeof(uniformName),"dirLights[%d].ambient", directionalLightCount);
            GLint lightAmbientLocation = glGetUniformLocation(buffer->shaderProgram, uniformName);
            glUniform3f(lightAmbientLocation, 
                lightEntity->lightComponent->ambient.r, 
                lightEntity->lightComponent->ambient.g, 
                lightEntity->lightComponent->ambient.b); 

            // Set the light diffuse uniform
            snprintf(uniformName, sizeof(uniformName),"dirLights[%d].diffuse", directionalLightCount);
            GLint lightDiffuseLocation = glGetUniformLocation(buffer->shaderProgram, uniformName);
            glUniform3f(lightDiffuseLocation, lightDiffuse.r, lightDiffuse.g, lightDiffuse.b);

            // Set the light specular uniform
            snprintf(uniformName, sizeof(uniformName),"dirLights[%d].specular", directionalLightCount);
            GLint lightSpecularLocation = glGetUniformLocation(buffer->shaderProgram, uniformName);
            glUniform3f(lightSpecularLocation, lightSpecular.r, lightSpecular.g, lightSpecular.b);

            // Set the light direction uniform
            snprintf(uniformName, sizeof(uniformName),"dirLights[%d].direction", directionalLightCount);
            GLint lightDirLocation = glGetUniformLocation(buffer->shaderProgram, uniformName);
           // glUniform3f(lightDirLocation, lightEntity->lightComponent->direction[0], lightEntity->lightComponent->direction[1], lightEntity->lightComponent->direction[2]);
            glUniform3f(lightDirLocation, lightEntity->lightComponent->direction[0], lightEntity->lightComponent->direction[1], lightEntity->lightComponent->direction[2]);
            directionalLightCount++;
        }
        if(lightType == POINT && pointLightCount < 1){
            // Set lightColor uniform
            GLint lightColorLocation = glGetUniformLocation(buffer->shaderProgram, "lightColor");
            glUniform3f(lightColorLocation, 0.0f,1.0f,0.0f);

            // Set the light ambient uniform
            sprintf(uniformName, "pointLights[%d].ambient", pointLightCount);
            GLint plAmbientLoc = glGetUniformLocation(buffer->shaderProgram, uniformName);
            glUniform3f(plAmbientLoc, lightEntity->lightComponent->ambient.r, lightEntity->lightComponent->ambient.g, lightEntity->lightComponent->ambient.b);

            // Set the light diffuse uniform
            sprintf(uniformName, "pointLights[%d].diffuse", pointLightCount);
            GLint plDiffuseLoc = glGetUniformLocation(buffer->shaderProgram, uniformName);
            glUniform3f(plDiffuseLoc, lightDiffuse.r, lightDiffuse.g, lightDiffuse.b);

            // Set the light specular uniform
            sprintf(uniformName, "pointLights[%d].specular", pointLightCount);
            GLint plSpecularLoc = glGetUniformLocation(buffer->shaderProgram, uniformName);
            glUniform3f(plSpecularLoc, lightSpecular.r, lightSpecular.g, lightSpecular.b);

            // Set the light position uniform
            sprintf(uniformName, "pointLights[%d].position", pointLightCount);
            GLint plPositionLoc = glGetUniformLocation(buffer->shaderProgram, uniformName);
            glUniform3f(plPositionLoc, lightEntity->transformComponent->position[0], lightEntity->transformComponent->position[1], lightEntity->transformComponent->position[2]);

            // Set the light constant uniform
            sprintf(uniformName, "pointLights[%d].constant", pointLightCount);
            GLint plConstantLoc = glGetUniformLocation(buffer->shaderProgram, uniformName);
            glUniform1f(plConstantLoc, lightEntity->lightComponent->constant);

            // Set the light linear uniform
            sprintf(uniformName, "pointLights[%d].linear", pointLightCount);
            GLint plLinearLoc = glGetUniformLocation(buffer->shaderProgram, uniformName);
            glUniform1f(plLinearLoc, lightEntity->lightComponent->linear);

            // Set the light quadratic uniform
            sprintf(uniformName, "pointLights[%d].quadratic", pointLightCount);
            GLint plQuadraticLoc = glGetUniformLocation(buffer->shaderProgram, uniformName);
            glUniform1f(plQuadraticLoc, lightEntity->lightComponent->quadratic);
            
            pointLightCount++;
        }
    } 
    glUniform1i(glGetUniformLocation(buffer->shaderProgram, "pointLightCount"), pointLightCount);
    glUniform1i(glGetUniformLocation(buffer->shaderProgram, "spotLightCount"), spotLightCount);
    glUniform1i(glGetUniformLocation(buffer->shaderProgram, "directionalLightCount"), directionalLightCount);



   // Spotlights
   /* Entity spotLightEntityOne_ = app->entities[app->lights[4].entityId];
   Entity* spotLightEntityOne = &spotLightEntityOne_;
    if(spotLightEntityOne != NULL && spotLightEntityOne->lightComponent != NULL){
 
        // Set lightColor uniform
        GLint lightColorLocation = glGetUniformLocation(buffer->shaderProgram, "lightColor");
        glUniform3f(lightColorLocation, 1.0f,1.0f,0.0f);

        // Set the light ambient uniform 
        GLint lightAmbientLocation = glGetUniformLocation(buffer->shaderProgram, "spotLights[0].ambient");
        glUniform3f(lightAmbientLocation, spotLightEntityOne->lightComponent->ambient.r, spotLightEntityOne->lightComponent->ambient.g, spotLightEntityOne->lightComponent->ambient.b);

        // Set the light diffuse uniform
        GLint lightDiffuseLocation = glGetUniformLocation(buffer->shaderProgram, "spotLights[0].diffuse");
        glUniform3f(lightDiffuseLocation, spotLightEntityOne->lightComponent->diffuse.r, spotLightEntityOne->lightComponent->diffuse.g, spotLightEntityOne->lightComponent->diffuse.b);

        // Set the light specular uniform
        GLint lightSpecularLocation = glGetUniformLocation(buffer->shaderProgram, "spotLights[0].specular");
        glUniform3f(lightSpecularLocation, spotLightEntityOne->lightComponent->specular.r, spotLightEntityOne->lightComponent->specular.g, spotLightEntityOne->lightComponent->specular.b);

        // Set the light position uniform
        GLint lightPositionLocation = glGetUniformLocation(buffer->shaderProgram, "spotLights[0].position");
        glUniform3f(lightPositionLocation, spotLightEntityOne->transformComponent->position[0], spotLightEntityOne->transformComponent->position[1], spotLightEntityOne->transformComponent->position[2]);
      
        // Set the light direction uniform
        GLint lightDirLocation = glGetUniformLocation(buffer->shaderProgram, "spotLights[0].direction");
        glUniform3f(lightDirLocation, spotLightEntityOne->lightComponent->direction[0], spotLightEntityOne->lightComponent->direction[1], spotLightEntityOne->lightComponent->direction[2]);

        // Set the light constant uniform
        GLint lightConstantLocation = glGetUniformLocation(buffer->shaderProgram, "spotLights[0].constant");
        glUniform1f(lightConstantLocation, spotLightEntityOne->lightComponent->constant);

        // Set the light linear uniform
        GLint lightLinearLocation = glGetUniformLocation(buffer->shaderProgram, "spotLights[0].linear");
        glUniform1f(lightLinearLocation, spotLightEntityOne->lightComponent->linear);

        // Set the light quadratic uniform
        GLint lightQuadraticLocation = glGetUniformLocation(buffer->shaderProgram, "spotLights[0].quadratic");
        glUniform1f(lightQuadraticLocation, spotLightEntityOne->lightComponent->quadratic);

        // Set the light cutOff uniform
        GLint lightCutOffLocation = glGetUniformLocation(buffer->shaderProgram, "spotLights[0].cutOff");
        glUniform1f(lightCutOffLocation, spotLightEntityOne->lightComponent->cutOff);

        // Set the light outerCutOff uniform
        GLint lightOuterCutOffLocation = glGetUniformLocation(buffer->shaderProgram, "spotLights[0].outerCutOff");
        glUniform1f(lightOuterCutOffLocation, spotLightEntityOne->lightComponent->outerCutOff);
    }
  Entity spotLightEntityTwo_ = app->entities[app->lights[1].entityId];
   Entity* spotLightEntityTwo = &spotLightEntityTwo_;
    if(spotLightEntityTwo != NULL && spotLightEntityTwo->lightComponent != NULL){
 
        // Set lightColor uniform
        GLint lightColorLocation = glGetUniformLocation(buffer->shaderProgram, "lightColor");
        glUniform3f(lightColorLocation, 0.0f,0.0f,1.0f);

        // Set the light ambient uniform 
        GLint lightAmbientLocation = glGetUniformLocation(buffer->shaderProgram, "spotLights[1].ambient");
        glUniform3f(lightAmbientLocation, spotLightEntityTwo->lightComponent->ambient.r, spotLightEntityTwo->lightComponent->ambient.g, spotLightEntityTwo->lightComponent->ambient.b);

        // Set the light diffuse uniform
        GLint lightDiffuseLocation = glGetUniformLocation(buffer->shaderProgram, "spotLights[1].diffuse");
        glUniform3f(lightDiffuseLocation, spotLightEntityTwo->lightComponent->diffuse.r, spotLightEntityTwo->lightComponent->diffuse.g, spotLightEntityTwo->lightComponent->diffuse.b);

        // Set the light specular uniform
        GLint lightSpecularLocation = glGetUniformLocation(buffer->shaderProgram, "spotLights[1].specular");
        glUniform3f(lightSpecularLocation, spotLightEntityTwo->lightComponent->specular.r, spotLightEntityTwo->lightComponent->specular.g, spotLightEntityTwo->lightComponent->specular.b);

        // Set the light position uniform
        GLint lightPositionLocation = glGetUniformLocation(buffer->shaderProgram, "spotLights[1].position");
        glUniform3f(lightPositionLocation, spotLightEntityTwo->transformComponent->position[0], spotLightEntityTwo->transformComponent->position[1], spotLightEntityTwo->transformComponent->position[2]);
      
        // Set the light direction uniform
        GLint lightDirLocation = glGetUniformLocation(buffer->shaderProgram, "spotLights[1].direction");
        glUniform3f(lightDirLocation, spotLightEntityTwo->lightComponent->direction[0], spotLightEntityTwo->lightComponent->direction[1], spotLightEntityTwo->lightComponent->direction[2]);

        // Set the light constant uniform
        GLint lightConstantLocation = glGetUniformLocation(buffer->shaderProgram, "spotLights[1].constant");
        glUniform1f(lightConstantLocation, spotLightEntityTwo->lightComponent->constant);

        // Set the light linear uniform
        GLint lightLinearLocation = glGetUniformLocation(buffer->shaderProgram, "spotLights[1].linear");
        glUniform1f(lightLinearLocation, spotLightEntityTwo->lightComponent->linear);

        // Set the light quadratic uniform
        GLint lightQuadraticLocation = glGetUniformLocation(buffer->shaderProgram, "spotLights[1].quadratic");
        glUniform1f(lightQuadraticLocation, spotLightEntityTwo->lightComponent->quadratic);

        // Set the light cutOff uniform
        GLint lightCutOffLocation = glGetUniformLocation(buffer->shaderProgram, "spotLights[1].cutOff");
        glUniform1f(lightCutOffLocation, spotLightEntityTwo->lightComponent->cutOff);

        // Set the light outerCutOff uniform
        GLint lightOuterCutOffLocation = glGetUniformLocation(buffer->shaderProgram, "spotLights[1].outerCutOff");
        glUniform1f(lightOuterCutOffLocation, spotLightEntityTwo->lightComponent->outerCutOff);
    }
   Entity spotLightEntityThree_ = app->entities[app->lights[2].entityId];
   Entity* spotLightEntityThree = &spotLightEntityThree_;
    if(spotLightEntityThree != NULL && spotLightEntityThree->lightComponent != NULL){
 
        // Set lightColor uniform
        GLint lightColorLocation = glGetUniformLocation(buffer->shaderProgram, "lightColor");
        glUniform3f(lightColorLocation, 0.0f,0.0f,1.0f);

        // Set the light ambient uniform 
        GLint lightAmbientLocation = glGetUniformLocation(buffer->shaderProgram, "spotLights[2].ambient");
        glUniform3f(lightAmbientLocation, spotLightEntityThree->lightComponent->ambient.r, spotLightEntityThree->lightComponent->ambient.g, spotLightEntityThree->lightComponent->ambient.b);

        // Set the light diffuse uniform
        GLint lightDiffuseLocation = glGetUniformLocation(buffer->shaderProgram, "spotLights[2].diffuse");
        glUniform3f(lightDiffuseLocation, spotLightEntityThree->lightComponent->diffuse.r, spotLightEntityThree->lightComponent->diffuse.g, spotLightEntityThree->lightComponent->diffuse.b);

        // Set the light specular uniform
        GLint lightSpecularLocation = glGetUniformLocation(buffer->shaderProgram, "spotLights[2].specular");
        glUniform3f(lightSpecularLocation, spotLightEntityThree->lightComponent->specular.r, spotLightEntityThree->lightComponent->specular.g, spotLightEntityThree->lightComponent->specular.b);

        // Set the light position uniform
        GLint lightPositionLocation = glGetUniformLocation(buffer->shaderProgram, "spotLights[2].position");
        glUniform3f(lightPositionLocation, spotLightEntityThree->transformComponent->position[0], spotLightEntityThree->transformComponent->position[1], spotLightEntityThree->transformComponent->position[2]);
      
        // Set the light direction uniform
        GLint lightDirLocation = glGetUniformLocation(buffer->shaderProgram, "spotLights[2].direction");
        glUniform3f(lightDirLocation, spotLightEntityThree->lightComponent->direction[0], spotLightEntityThree->lightComponent->direction[1], spotLightEntityThree->lightComponent->direction[2]);

        // Set the light constant uniform
        GLint lightConstantLocation = glGetUniformLocation(buffer->shaderProgram, "spotLights[2].constant");
        glUniform1f(lightConstantLocation, spotLightEntityThree->lightComponent->constant);

        // Set the light linear uniform
        GLint lightLinearLocation = glGetUniformLocation(buffer->shaderProgram, "spotLights[2].linear");
        glUniform1f(lightLinearLocation, spotLightEntityThree->lightComponent->linear);

        // Set the light quadratic uniform
        GLint lightQuadraticLocation = glGetUniformLocation(buffer->shaderProgram, "spotLights[2].quadratic");
        glUniform1f(lightQuadraticLocation, spotLightEntityThree->lightComponent->quadratic);

        // Set the light cutOff uniform
        GLint lightCutOffLocation = glGetUniformLocation(buffer->shaderProgram, "spotLights[2].cutOff");
        glUniform1f(lightCutOffLocation, spotLightEntityThree->lightComponent->cutOff);

        // Set the light outerCutOff uniform
        GLint lightOuterCutOffLocation = glGetUniformLocation(buffer->shaderProgram, "spotLights[2].outerCutOff");
        glUniform1f(lightOuterCutOffLocation, spotLightEntityThree->lightComponent->outerCutOff);
    }
   Entity spotLightEntityFour_ = app->entities[app->lights[3].entityId];
   Entity* spotLightEntityFour = &spotLightEntityFour_;
    if(spotLightEntityFour != NULL && spotLightEntityFour->lightComponent != NULL){
 
        // Set lightColor uniform
        GLint lightColorLocation = glGetUniformLocation(buffer->shaderProgram, "lightColor");
        glUniform3f(lightColorLocation, 0.0f,0.0f,1.0f);

        // Set the light ambient uniform 
        GLint lightAmbientLocation = glGetUniformLocation(buffer->shaderProgram, "spotLights[3].ambient");
        glUniform3f(lightAmbientLocation, spotLightEntityFour->lightComponent->ambient.r, spotLightEntityFour->lightComponent->ambient.g, spotLightEntityFour->lightComponent->ambient.b);

        // Set the light diffuse uniform
        GLint lightDiffuseLocation = glGetUniformLocation(buffer->shaderProgram, "spotLights[3].diffuse");
        glUniform3f(lightDiffuseLocation, spotLightEntityFour->lightComponent->diffuse.r, spotLightEntityFour->lightComponent->diffuse.g, spotLightEntityFour->lightComponent->diffuse.b);

        // Set the light specular uniform
        GLint lightSpecularLocation = glGetUniformLocation(buffer->shaderProgram, "spotLights[3].specular");
        glUniform3f(lightSpecularLocation, spotLightEntityFour->lightComponent->specular.r, spotLightEntityFour->lightComponent->specular.g, spotLightEntityFour->lightComponent->specular.b);

        // Set the light position uniform
        GLint lightPositionLocation = glGetUniformLocation(buffer->shaderProgram, "spotLights[3].position");
        glUniform3f(lightPositionLocation, spotLightEntityFour->transformComponent->position[0], spotLightEntityFour->transformComponent->position[1], spotLightEntityFour->transformComponent->position[2]);
      
        // Set the light direction uniform
        GLint lightDirLocation = glGetUniformLocation(buffer->shaderProgram, "spotLights[3].direction");
        glUniform3f(lightDirLocation, spotLightEntityFour->lightComponent->direction[0], spotLightEntityFour->lightComponent->direction[1], spotLightEntityFour->lightComponent->direction[2]);

        // Set the light constant uniform
        GLint lightConstantLocation = glGetUniformLocation(buffer->shaderProgram, "spotLights[3].constant");
        glUniform1f(lightConstantLocation, spotLightEntityFour->lightComponent->constant);

        // Set the light linear uniform
        GLint lightLinearLocation = glGetUniformLocation(buffer->shaderProgram, "spotLights[3].linear");
        glUniform1f(lightLinearLocation, spotLightEntityFour->lightComponent->linear);

        // Set the light quadratic uniform
        GLint lightQuadraticLocation = glGetUniformLocation(buffer->shaderProgram, "spotLights[3].quadratic");
        glUniform1f(lightQuadraticLocation, spotLightEntityFour->lightComponent->quadratic);

        // Set the light cutOff uniform
        GLint lightCutOffLocation = glGetUniformLocation(buffer->shaderProgram, "spotLights[3].cutOff");
        glUniform1f(lightCutOffLocation, spotLightEntityFour->lightComponent->cutOff);

        // Set the light outerCutOff uniform
        GLint lightOuterCutOffLocation = glGetUniformLocation(buffer->shaderProgram, "spotLights[3].outerCutOff");
        glUniform1f(lightOuterCutOffLocation, spotLightEntityFour->lightComponent->outerCutOff);
    }  */
 
    // Directional light
 /*   Entity directionalLightEntity_ = app->entities[app->lights[0].entityId];
   Entity* directionalLightEntity = &directionalLightEntity_;
    if(directionalLightEntity != NULL && directionalLightEntity->lightComponent != NULL){

         // Set lightColor uniform
        GLint lightColorLocation = glGetUniformLocation(buffer->shaderProgram, "lightColor");
        glUniform3f(lightColorLocation, 1.0f,0.0f,0.0f);

        // Set the light ambient uniform
        GLint lightAmbientLocation = glGetUniformLocation(buffer->shaderProgram, "dirLight.ambient");
        glUniform3f(lightAmbientLocation, directionalLightEntity->lightComponent->ambient.r, directionalLightEntity->lightComponent->ambient.g, directionalLightEntity->lightComponent->ambient.b); 

        // Set the light diffuse uniform
        GLint lightDiffuseLocation = glGetUniformLocation(buffer->shaderProgram, "dirLight.diffuse");
        glUniform3f(lightDiffuseLocation, directionalLightEntity->lightComponent->diffuse.r, directionalLightEntity->lightComponent->diffuse.g, directionalLightEntity->lightComponent->diffuse.b);

        // Set the light specular uniform
        GLint lightSpecularLocation = glGetUniformLocation(buffer->shaderProgram, "dirLight.specular");
        glUniform3f(lightSpecularLocation, directionalLightEntity->lightComponent->specular.r, directionalLightEntity->lightComponent->specular.g, directionalLightEntity->lightComponent->specular.b);

        // Set the light direction uniform
        GLint lightDirLocation = glGetUniformLocation(buffer->shaderProgram, "dirLight.direction");
        glUniform3f(lightDirLocation, directionalLightEntity->lightComponent->direction[0], directionalLightEntity->lightComponent->direction[1], directionalLightEntity->lightComponent->direction[2]);
    } */

   /*  Entity pointLightEntityOne_ = app->entities[app->lights[5].entityId];
    Entity* pointLightEntityOne = &pointLightEntityOne_;
    if(pointLightEntityOne != NULL && pointLightEntityOne->lightComponent != NULL){

        // Set lightColor uniform
        GLint lightColorLocation = glGetUniformLocation(buffer->shaderProgram, "lightColor");
        glUniform3f(lightColorLocation, 0.0f,1.0f,0.0f);

        // Set the light ambient uniform
        GLint plAmbientLoc = glGetUniformLocation(buffer->shaderProgram, "pointLights[0].ambient");
        glUniform3f(plAmbientLoc, pointLightEntityOne->lightComponent->ambient.r, pointLightEntityOne->lightComponent->ambient.g, pointLightEntityOne->lightComponent->ambient.b);

        // Set the light diffuse uniform
        GLint plDiffuseLoc = glGetUniformLocation(buffer->shaderProgram, "pointLights[0].diffuse");
        glUniform3f(plDiffuseLoc, pointLightEntityOne->lightComponent->diffuse.r, pointLightEntityOne->lightComponent->diffuse.g, pointLightEntityOne->lightComponent->diffuse.b);

        // Set the light specular uniform
        GLint plSpecularLoc = glGetUniformLocation(buffer->shaderProgram, "pointLights[0].specular");
        glUniform3f(plSpecularLoc, pointLightEntityOne->lightComponent->specular.r, pointLightEntityOne->lightComponent->specular.g, pointLightEntityOne->lightComponent->specular.b);

        // Set the light position uniform
        GLint plPositionLoc = glGetUniformLocation(buffer->shaderProgram, "pointLights[0].position");
        glUniform3f(plPositionLoc, pointLightEntityOne->transformComponent->position[0], pointLightEntityOne->transformComponent->position[1], pointLightEntityOne->transformComponent->position[2]);

        // Set the light constant uniform
        GLint plConstantLoc = glGetUniformLocation(buffer->shaderProgram, "pointLights[0].constant");
        glUniform1f(plConstantLoc, pointLightEntityOne->lightComponent->constant);

        // Set the light linear uniform
        GLint plLinearLoc = glGetUniformLocation(buffer->shaderProgram, "pointLights[0].linear");
        glUniform1f(plLinearLoc, pointLightEntityOne->lightComponent->linear);

        // Set the light quadratic uniform
        GLint plQuadraticLoc = glGetUniformLocation(buffer->shaderProgram, "pointLights[0].quadratic");
        glUniform1f(plQuadraticLoc, pointLightEntityOne->lightComponent->quadratic);
        
    }
    Entity pointLightEntityTwo_ = app->entities[app->lights[6].entityId];
    Entity* pointLightEntityTwo = &pointLightEntityTwo_;
    if(pointLightEntityTwo != NULL && pointLightEntityTwo->lightComponent != NULL){

        // Set lightColor uniform
        GLint lightColorLocation = glGetUniformLocation(buffer->shaderProgram, "lightColor");
        glUniform3f(lightColorLocation, 0.0f,1.0f,0.0f);

        // Set the light ambient uniform
        GLint plAmbientLoc = glGetUniformLocation(buffer->shaderProgram, "pointLights[1].ambient");
        glUniform3f(plAmbientLoc, pointLightEntityOne->lightComponent->ambient.r, pointLightEntityOne->lightComponent->ambient.g, pointLightEntityOne->lightComponent->ambient.b);

        // Set the light diffuse uniform
        GLint plDiffuseLoc = glGetUniformLocation(buffer->shaderProgram, "pointLights[1].diffuse");
        glUniform3f(plDiffuseLoc, pointLightEntityOne->lightComponent->diffuse.r, pointLightEntityOne->lightComponent->diffuse.g, pointLightEntityOne->lightComponent->diffuse.b);

        // Set the light specular uniform
        GLint plSpecularLoc = glGetUniformLocation(buffer->shaderProgram, "pointLights[1].specular");
        glUniform3f(plSpecularLoc, pointLightEntityOne->lightComponent->specular.r, pointLightEntityOne->lightComponent->specular.g, pointLightEntityOne->lightComponent->specular.b);

        // Set the light position uniform
        GLint plPositionLoc = glGetUniformLocation(buffer->shaderProgram, "pointLights[1].position");
        glUniform3f(plPositionLoc, pointLightEntityOne->transformComponent->position[0], pointLightEntityOne->transformComponent->position[1], pointLightEntityOne->transformComponent->position[2]);

        // Set the light constant uniform
        GLint plConstantLoc = glGetUniformLocation(buffer->shaderProgram, "pointLights[1].constant");
        glUniform1f(plConstantLoc, pointLightEntityOne->lightComponent->constant);

        // Set the light linear uniform
        GLint plLinearLoc = glGetUniformLocation(buffer->shaderProgram, "pointLights[1].linear");
        glUniform1f(plLinearLoc, pointLightEntityOne->lightComponent->linear);

        // Set the light quadratic uniform
        GLint plQuadraticLoc = glGetUniformLocation(buffer->shaderProgram, "pointLights[1].quadratic");
        glUniform1f(plQuadraticLoc, pointLightEntityOne->lightComponent->quadratic);
    }
    Entity pointLightEntityThree_ = app->entities[app->lights[7].entityId];
    Entity* pointLightEntityThree = &pointLightEntityThree_;
    if(pointLightEntityThree != NULL && pointLightEntityThree->lightComponent != NULL){

        // Set lightColor uniform
        GLint lightColorLocation = glGetUniformLocation(buffer->shaderProgram, "lightColor");
        glUniform3f(lightColorLocation, 1.0f,1.0f,0.0f);

        // Set the light ambient uniform
        GLint plAmbientLoc = glGetUniformLocation(buffer->shaderProgram, "pointLights[2].ambient");
        glUniform3f(plAmbientLoc, pointLightEntityOne->lightComponent->ambient.r, pointLightEntityOne->lightComponent->ambient.g, pointLightEntityOne->lightComponent->ambient.b);

        // Set the light diffuse uniform
        GLint plDiffuseLoc = glGetUniformLocation(buffer->shaderProgram, "pointLights[2].diffuse");
        glUniform3f(plDiffuseLoc, pointLightEntityOne->lightComponent->diffuse.r, pointLightEntityOne->lightComponent->diffuse.g, pointLightEntityOne->lightComponent->diffuse.b);

        // Set the light specular uniform
        GLint plSpecularLoc = glGetUniformLocation(buffer->shaderProgram, "pointLights[2].specular");
        glUniform3f(plSpecularLoc, pointLightEntityOne->lightComponent->specular.r, pointLightEntityOne->lightComponent->specular.g, pointLightEntityOne->lightComponent->specular.b);

        // Set the light position uniform
        GLint plPositionLoc = glGetUniformLocation(buffer->shaderProgram, "pointLights[2].position");
        glUniform3f(plPositionLoc, pointLightEntityOne->transformComponent->position[0], pointLightEntityOne->transformComponent->position[1], pointLightEntityOne->transformComponent->position[2]);

        // Set the light constant uniform
        GLint plConstantLoc = glGetUniformLocation(buffer->shaderProgram, "pointLights[2].constant");
        glUniform1f(plConstantLoc, pointLightEntityOne->lightComponent->constant);

        // Set the light linear uniform
        GLint plLinearLoc = glGetUniformLocation(buffer->shaderProgram, "pointLights[2].linear");
        glUniform1f(plLinearLoc, pointLightEntityOne->lightComponent->linear);

        // Set the light quadratic uniform
        GLint plQuadraticLoc = glGetUniformLocation(buffer->shaderProgram, "pointLights[2].quadratic");
        glUniform1f(plQuadraticLoc, pointLightEntityOne->lightComponent->quadratic);
    }
    Entity pointLightEntityFour_ = app->entities[app->lights[8].entityId];
    Entity* pointLightEntityFour = &pointLightEntityFour_;
    if(pointLightEntityFour != NULL && pointLightEntityFour->lightComponent != NULL){

        // Set lightColor uniform
        GLint lightColorLocation = glGetUniformLocation(buffer->shaderProgram, "lightColor");
        glUniform3f(lightColorLocation, 0.0f,1.0f,1.0f);

        // Set the light ambient uniform
        GLint plAmbientLoc = glGetUniformLocation(buffer->shaderProgram, "pointLights[3].ambient");
        glUniform3f(plAmbientLoc, pointLightEntityOne->lightComponent->ambient.r, pointLightEntityOne->lightComponent->ambient.g, pointLightEntityOne->lightComponent->ambient.b);

        // Set the light diffuse uniform
        GLint plDiffuseLoc = glGetUniformLocation(buffer->shaderProgram, "pointLights[3].diffuse");
        glUniform3f(plDiffuseLoc, pointLightEntityOne->lightComponent->diffuse.r, pointLightEntityOne->lightComponent->diffuse.g, pointLightEntityOne->lightComponent->diffuse.b);

        // Set the light specular uniform
        GLint plSpecularLoc = glGetUniformLocation(buffer->shaderProgram, "pointLights[3].specular");
        glUniform3f(plSpecularLoc, pointLightEntityOne->lightComponent->specular.r, pointLightEntityOne->lightComponent->specular.g, pointLightEntityOne->lightComponent->specular.b);

        // Set the light position uniform
        GLint plPositionLoc = glGetUniformLocation(buffer->shaderProgram, "pointLights[3].position");
        glUniform3f(plPositionLoc, pointLightEntityOne->transformComponent->position[0], pointLightEntityOne->transformComponent->position[1], pointLightEntityOne->transformComponent->position[2]);

        // Set the light constant uniform
        GLint plConstantLoc = glGetUniformLocation(buffer->shaderProgram, "pointLights[3].constant");
        glUniform1f(plConstantLoc, pointLightEntityOne->lightComponent->constant);

        // Set the light linear uniform
        GLint plLinearLoc = glGetUniformLocation(buffer->shaderProgram, "pointLights[3].linear");
        glUniform1f(plLinearLoc, pointLightEntityOne->lightComponent->linear);

        // Set the light quadratic uniform
        GLint plQuadraticLoc = glGetUniformLocation(buffer->shaderProgram, "pointLights[3].quadratic");
        glUniform1f(plQuadraticLoc, pointLightEntityOne->lightComponent->quadratic);
    } */

    // Set light space matrix uniform
    glUniformMatrix4fv(glGetUniformLocation(buffer->shaderProgram, "lightSpaceMatrix"), 9, GL_FALSE, &renderState->lightSpaceMatrix[0][0][0]);
      
    // Set viewPos uniform
    GLint viewPosLocation = glGetUniformLocation(buffer->shaderProgram, "viewPos");
    glUniform3f(viewPosLocation, camera->position[0], camera->position[1], camera->position[2]);

    // retrieve the matrix uniform locations
    unsigned int modelLoc = glGetUniformLocation(buffer->shaderProgram, "model");
    unsigned int viewLoc  = glGetUniformLocation(buffer->shaderProgram, "view");

    // pass them to the shaders 
    glUniformMatrix4fv(modelLoc, 1, GL_FALSE, &transformComponent->transform[0][0]);
    glUniformMatrix4fv(viewLoc, 1, GL_FALSE, &camera->view[0][0]);

    glUniformMatrix4fv(glGetUniformLocation(buffer->shaderProgram, "projection"), 1, GL_FALSE, &camera->projection[0][0]);
      
    glBindVertexArray(buffer->VAO);
   if(buffer->numIndicies != 0) {
        glDrawElements(buffer->drawMode ,buffer->numIndicies,GL_UNSIGNED_INT,0);
    }else {
        glDrawArrays(buffer->drawMode, 0, buffer->vertexCount);
   }

   // debug drawcalls
   if(renderState->debugDrawCalls){
        captureDrawCalls(app->views.full.rect.width,app->views.full.rect.height, renderState->drawCallsCounter++);
   }

   glBindVertexArray(0);
   glBindTexture(GL_TEXTURE_2D, 0);
}

GLuint setupTexture(RenderState *renderState, TextureData textureData, Stats *stats){
    GLuint texture;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    // set the texture wrapping/filtering options (on the currently bound texture object)
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);	
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR); 
    
    // Use tightly packed data , this necessary?
  //   glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    

   /*  printf("Texture width: %d\n", textureData.width);
    printf("Texture height: %d\n", textureData.height);
    printf("Texture channels: %d\n", textureData.channels); */
    if(textureData.data == NULL){
        printf("Error: Texture data is null\n");
        return 0;
    }
    if(textureData.channels < 3){
        printf("Error: Texture must have at least 3 channels\n");
        return 0;
    }
    if(textureData.channels == 4){
        glTexImage2D(GL_TEXTURE_2D, 0, renderState->gamma ? GL_SRGB8_ALPHA8 : GL_RGBA, textureData.width, textureData.height, 0, GL_RGBA, GL_UNSIGNED_BYTE, textureData.data);
    }
    if(textureData.channels == 3){
        glTexImage2D(GL_TEXTURE_2D, 0, renderState->gamma ? GL_SRGB : GL_RGB, textureData.width, textureData.height, 0, GL_RGB, GL_UNSIGNED_BYTE, textureData.data);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, textureData.width, textureData.height, 0, GL_RGB, GL_UNSIGNED_BYTE, textureData.data);
    }
    glGenerateMipmap(GL_TEXTURE_2D);
    addBoundTextureToStats(stats, GL_TEXTURE_2D, true);

    stbi_image_free(textureData.data);
    return texture;
}

void setupFontMesh(GpuData *buffer){
    glGenVertexArrays(1, &buffer->VAO);
    glGenBuffers(1, &buffer->VBO);
    glBindVertexArray(buffer->VAO);
    glBindBuffer(GL_ARRAY_BUFFER, buffer->VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(float) * MAX_TEXT_CHARS * 6 * 4, NULL, GL_STREAM_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, 4 * sizeof(float), 0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);  
}
void setFontProjection(GpuData *buffer,View view){
    glUseProgram(buffer->shaderProgram);

    mat4x4 projection;
    mat4x4_ortho(projection, 0.0f, view.rect.width, 0.0f, view.rect.height, -1.0f, 1.0f);
    glUniformMatrix4fv(glGetUniformLocation(buffer->shaderProgram, "projection"), 1, GL_FALSE, &projection[0][0]);
}

void renderText(AppState *app, GpuData *buffer, char *text, float x, float y, float scale, Color color)
{
    size_t charCount = strlen(text);
    if(charCount == 0) return;

    // Only 256 char on stack
    if(charCount > MAX_TEXT_CHARS)
    {
        fprintf(stderr, "renderText: %zu characters exceeds the limit of %d\n", charCount, MAX_TEXT_CHARS);
        exit(1);
    }

    // CPU workspace for the complete string: six vertices of four floats per character.
    float textVertices[MAX_TEXT_CHARS * 6][4];

    glEnable(GL_CULL_FACE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glActiveTexture(GL_TEXTURE0);
    glUniform3f(glGetUniformLocation(buffer->shaderProgram, "textColor"), color.r, color.g, color.b);
    glBindVertexArray(buffer->VAO);

    // iterate through all characters
    for (size_t c = 0; c < charCount; c++) 
    {
        unsigned char charCode = (unsigned char)text[c];
        if(charCode >= sizeof(app->characters) / sizeof(app->characters[0]))
        {
            fprintf(stderr, "renderText: unsupported character byte %u\n", (unsigned int)charCode);
            exit(1);
        }
        Character ch = app->characters[charCode];
        
        float xpos = x + (float)ch.Bearing[0] * scale;
        float ypos = y - ((float)ch.Size[1] - (float)ch.Bearing[1]) * scale;

        float w = (float)ch.Size[0] * scale;
        float h = (float)ch.Size[1] * scale;    

        // Build this character's vertices using its atlas UVs.
        float vertices[6][4] = {
            { xpos,     ypos + h,   ch.u0, ch.v0 },            
            { xpos,     ypos,       ch.u0, ch.v1 },
            { xpos + w, ypos,       ch.u1, ch.v1 },

            { xpos,     ypos + h,   ch.u0, ch.v0 },
            { xpos + w, ypos,       ch.u1, ch.v1 },
            { xpos + w, ypos + h,   ch.u1, ch.v0 }           
        };
        memcpy(&textVertices[c * 6], vertices, sizeof(vertices));
        // now advance cursors for next glyph (note that advance is number of 1/64 pixels)
        x += (float)(ch.Advance >> 6) * scale; // bitshift by 6 to get value in pixels (2^6 = 64 (divide amount of 1/64th pixels by 64 to get amount of pixels))
   }  
    // All characters share the atlas, so upload and draw the complete string once.
    glBindTexture(GL_TEXTURE_2D, app->characters[(unsigned char)text[0]].TextureID);
    glBindBuffer(GL_ARRAY_BUFFER, buffer->VBO);
    // Offer fresh storage so an earlier string's draw can keep using its old data.
    glBufferData(GL_ARRAY_BUFFER, sizeof(textVertices), NULL, GL_STREAM_DRAW);
    glBufferSubData(GL_ARRAY_BUFFER, 0, charCount * 6 * sizeof(textVertices[0]), textVertices);
    glDrawArrays(GL_TRIANGLES, 0, (GLsizei)(charCount * 6));
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    glBindVertexArray(0);
    glBindTexture(GL_TEXTURE_2D, 0);

    // return opengl state to default
    glDisable(GL_CULL_FACE);
    glDisable(GL_BLEND);
    glBlendFunc(GL_ONE, GL_ZERO);
}

void setupFontTextures(AppState *app, char* fontPath,int fontSize, Stats *stats)
{
    
    // Start the library
    FT_Library ft;
    if(FT_Init_FreeType(&ft)) {
        printf("ERROR::FREETYPE: Could not init FreeType Library\n");
        exit(1);
    }

    // Load font
    FT_Face face;
    if (FT_New_Face(ft, fontPath, 0, &face))
    {
        printf("ERROR::FREETYPE: Failed to load font\n");
        exit(1);
    }

    // Set font size
    // The function sets the font's width and height parameters. 
    // Setting the width to 0 lets the face dynamically calculate the width based on the given height.
    FT_Set_Pixel_Sizes(face, 0, fontSize);

    // Calc width & height of atlas
    unsigned int atlasWidth = 0;
    unsigned int atlasLargestHeight = 0;
    for (unsigned char char_code = 0; char_code < 128; char_code++) 
    {
        // Fill char_code pixels into cpu bitmap.buffer
        if (FT_Load_Char(face, char_code, FT_LOAD_RENDER))
        {
            printf("ERROR::FREETYPE: Failed to load Glyph\n");
            exit(1);
        }
        atlasWidth += face->glyph->bitmap.width;
        atlasLargestHeight = atlasLargestHeight > face->glyph->bitmap.rows 
            ? atlasLargestHeight 
            : face->glyph->bitmap.rows;
    }

    printf("atlas w %i \n", atlasWidth );
    printf("atlas h %i \n", atlasLargestHeight );

    // Setup the texture buffer
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1); // disable byte-alignment restriction
    GLuint texture;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);

    // Copy pixel buffer to gpu as a texture
    glTexImage2D(
        GL_TEXTURE_2D,
        0,
        GL_RED,
        atlasWidth,
        atlasLargestHeight,
        0,
        GL_RED,
        GL_UNSIGNED_BYTE,
        NULL // here is the pixel buffer on cpu
    );
    addBoundTextureToStats(stats, GL_TEXTURE_2D, false);
    // set texture options
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    // A FreeType face hosts a collection of glyphs. 
    // We can set one of those glyphs as the active glyph by calling FT_Load_Char. 
    // load first 128 characters of ASCII set
    unsigned int glyphX = 0;
    for (unsigned char char_code = 0; char_code < 128; char_code++) 
    {

        // Fill char_code pixels into cpu bitmap.buffer
        if (FT_Load_Char(face, char_code, FT_LOAD_RENDER))
        {
            printf("ERROR::FREETYPE: Failed to load Glyph\n");
            exit(1);
        }

        // Copy pixel buffer to gpu as a texture
        glTexSubImage2D(
            GL_TEXTURE_2D,
            0,
            glyphX,
            0,
            face->glyph->bitmap.width,
            face->glyph->bitmap.rows,
            GL_RED,
            GL_UNSIGNED_BYTE,
            face->glyph->bitmap.buffer // here is the pixel buffer on cpu
        );

        app->characters[char_code] = (Character)
        {
            texture, 
            {
                face->glyph->bitmap.width,
                face->glyph->bitmap.rows
            }, 
            {
                face->glyph->bitmap_left,
                face->glyph->bitmap_top
            }, 
            face->glyph->advance.x,
            glyphX,
            (float)glyphX / atlasWidth,
            (float)(glyphX + face->glyph->bitmap.width) / atlasWidth,
            0.0,
            (float)face->glyph->bitmap.rows / atlasLargestHeight,
        };

        glyphX += face->glyph->bitmap.width;
    }

    glBindTexture(GL_TEXTURE_2D, 0);

    // Clean up FreeType library
    FT_Done_Face(face);
    FT_Done_FreeType(ft);

}

GLuint setupFontAtlas(Stats *stats)
{
    // Clear background by giving pixels with null, meaning nothing
    unsigned char* pixels = calloc((size_t)width * height, sizeof(*pixels));

    if(pixels == NULL)
    {
        printf("Failed to allocate font atlas pixels\n");
        exit(1);
    }

    GLint previousAlignment;
    glGetIntegerv(GL_UNPACK_ALIGNMENT, &previousAlignment);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    GLuint texture;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);

    glTexImage2D(
        GL_TEXTURE_2D,
        0,
        GL_R8, // 8 bits per pixel
        width,
        height,
        0,
        GL_RED,
        GL_UNSIGNED_BYTE,
        pixels
    );
    addBoundTextureToStats(stats, GL_TEXTURE_2D, false);

    // We have transfered values over to gpu, sowe  are done with cpu memory
    free(pixels);

    glPixelStorei(GL_UNPACK_ALIGNMENT, previousAlignment);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    glBindTexture(GL_TEXTURE_2D, 0);
    return texture;
}

void opengl_printInfo(void)
{
    printf("GPU: %s\n", (const char*)glGetString(GL_RENDERER));
    printf("OpenGL: %s\n", (const char*)glGetString(GL_VERSION));
    printf("GLSL: %s\n", (const char*)glGetString(GL_SHADING_LANGUAGE_VERSION));

    GLint timerBits = 0;

    glGetQueryiv(
        GL_TIME_ELAPSED,
        GL_QUERY_COUNTER_BITS,
        &timerBits
    );

    printf("GPU elapsed timer: %d bits\n", timerBits);
}

static GLuint gpuRenderQuery = 0;
static bool gpuMeasurementPending = false;

void opengl_initGpuMeasurement(void)
{
    glGenQueries(1, &gpuRenderQuery);
}

bool opengl_beginGpuMeasurement(void)
{
    if(gpuRenderQuery == 0 || gpuMeasurementPending) return false;

    glBeginQuery(GL_TIME_ELAPSED, gpuRenderQuery);
    gpuMeasurementPending = true;
    return true;
}

void opengl_endGpuMeasurement(void)
{
    glEndQuery(GL_TIME_ELAPSED);
}

bool opengl_tryGetGpuMilliseconds(double* milliseconds)
{
    if(!gpuMeasurementPending) return false;

    GLint available = GL_FALSE;
    glGetQueryObjectiv(
        gpuRenderQuery, GL_QUERY_RESULT_AVAILABLE, &available
    );

    if(!available) return false;

    GLuint64 nanoseconds = 0;
    glGetQueryObjectui64v(
        gpuRenderQuery, GL_QUERY_RESULT, &nanoseconds
    );

    *milliseconds = (double)nanoseconds / 1000000.0;
    gpuMeasurementPending = false;
    return true;
}





