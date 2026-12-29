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
    
    return appRun(&appState, &renderState, &inputState, &stats);

}
