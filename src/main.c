// Top-down shooter: window setup and the main loop (input -> update -> draw).
#include "config.h"
#include "game.h"
#include "raylib.h"

// The only place that reads the keyboard and mouse.
static GameInput ReadInput(const Game *game) {
  GameInput input = {0};

  if (IsKeyDown(KEY_W))
    input.move.y -= 1;
  if (IsKeyDown(KEY_S))
    input.move.y += 1;
  if (IsKeyDown(KEY_A))
    input.move.x -= 1;
  if (IsKeyDown(KEY_D))
    input.move.x += 1;

  // The mouse is on the screen; the game needs where it points in the map
  input.mouse = GetScreenToWorld2D(GetMousePosition(), GameCamera(game));
  input.fire = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
  input.pause = IsKeyPressed(KEY_P);
  input.restart = IsKeyPressed(KEY_ENTER);
  return input;
}

int main(void) {
  InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "top-down shooter");
  InitAudioDevice();
  SetTargetFPS(TARGET_FPS);

  // Load assets relative to the executable, so it works from any directory
  ChangeDirectory(GetApplicationDirectory());
  Assets assets = {
      .player = LoadTexture("assets/player.png"),
      .zombie = LoadTexture("assets/zombie.png"),
      .doorOpen = LoadSound("assets/sounds/door.wav"),
      .tiles =
          {
              .wood = LoadTexture("assets/tiles/floor_wood.png"),
              .concrete = LoadTexture("assets/tiles/floor_concrete.png"),
              .grass = LoadTexture("assets/tiles/grass.png"),
              .door = LoadTexture("assets/tiles/door.png"),
              .crate = LoadTexture("assets/tiles/crate.png"),
          },
  };
  assets.shots[0] = LoadSound("assets/sounds/shot.mp3");
  for (int i = 1; i < SHOOT_SOUND_VOICES; i++) {
    assets.shots[i] = LoadSoundAlias(assets.shots[0]);
  }

  static Game game; // static: the map makes it too big for the stack
  InitGame(&game);

  int nextShot = 0;
  while (!WindowShouldClose()) { // window close button or ESC
    UpdateGame(&game, ReadInput(&game));
    if (game.doorOpened) {
      PlaySound(assets.doorOpen);
    } 
    if (game.shotFired) { 
      PlaySound(assets.shots[nextShot]);
      nextShot = (nextShot + 1) % SHOOT_SOUND_VOICES;
    }

    BeginDrawing();
    DrawGame(&game, assets);
    EndDrawing();
  }

  UnloadTexture(assets.player);
  UnloadTexture(assets.zombie);
  UnloadTexture(assets.tiles.wood);
  UnloadTexture(assets.tiles.concrete);
  UnloadTexture(assets.tiles.grass);
  UnloadTexture(assets.tiles.door);
  UnloadTexture(assets.tiles.crate);
  UnloadSound(assets.doorOpen);
  for (int i = 1; i < SHOOT_SOUND_VOICES; i++)
    UnloadSoundAlias(assets.shots[i]);
  UnloadSound(assets.shots[0]);
  CloseAudioDevice();
  CloseWindow();
  return 0;
}
