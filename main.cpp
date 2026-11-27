#include "game_state.h"
#include "renderer.h"

int main() {
    initConsole();

    GameState state;
    initGameState(state);
    runGameLoop(state);

    cleanupConsole();
    return 0;
}
