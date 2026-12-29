#include "app.h"
#include "render.h"
#include "input-state.h"
#include "stats.h"

int main(int argc, char **argv) {

    AppState appState = appDefaults();
    RenderState renderState = renderDefaults();
    InputState inputState = inputDefaults();
    Stats stats = initStats();

    appInit(&appState, &renderState, &stats);
    printf(
        "Tracked texture memory: %zu bytes (%.2f MiB)\n",
        stats.memory.textureBytes,
        (double)stats.memory.textureBytes / (1024.0 * 1024.0)
    );

    
    return appRun(&appState, &renderState, &inputState, &stats);

}
