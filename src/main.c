// Top-down shooter: window setup and the main loop (input -> update -> draw).
#include <math.h>

#include "config.h"
#include "game.h"
#include "hud.h"
#include "menu.h"
#include "ranking.h"
#include "raylib.h"
#include "raymath.h"
#include "settings.h"

// The only place that reads the keyboard and mouse. 'aim' is the crosshair,
// in pixels of the picture the camera draws.
static GameInput ReadInput(const Game *game, Vector2 aim, Vector2 frame) {
  GameInput input = {0};

  if (IsKeyDown(KEY_W))
    input.move.y -= 1;
  if (IsKeyDown(KEY_S))
    input.move.y += 1;
  if (IsKeyDown(KEY_A))
    input.move.x -= 1;
  if (IsKeyDown(KEY_D))
    input.move.x += 1;

  // The crosshair is on the screen; the game needs where it points in the map
  input.mouse = GetScreenToWorld2D(aim, GameCamera(game, frame));
  input.fire = IsMouseButtonDown(MOUSE_BUTTON_LEFT); // the gun sets the rate
  input.pause = IsKeyPressed(KEY_P);
  input.restart = IsKeyPressed(KEY_ENTER);
  input.next = IsKeyPressed(KEY_ENTER);
  for (int i = 0; i < WEAPON_COUNT; i++) {
    if (IsKeyPressed(KEY_ONE + i))
      input.buy = i + 1;
  }
  input.typed = GetCharPressed(); // the game keeps only letters, digits, space
  input.erase = IsKeyPressed(KEY_BACKSPACE);
  return input;
}

static MenuInput ReadMenuInput(void) {
  return (MenuInput){
      .up = IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W),
      .down = IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S),
      .left = IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A),
      .right = IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D),
      .confirm = IsKeyPressed(KEY_ENTER),
      .back = IsKeyPressed(KEY_ESCAPE),
  };
}

// Load a gun sound plus aliases of it, so shots can overlap instead of
// cutting each other off. If the file is missing, the voices stay empty and
// the gun is just silent.
static void LoadGunSound(Sound voices[SHOOT_SOUND_VOICES], const char *path,
                         float volume) {
  voices[0] = LoadSound(path);
  if (!IsSoundValid(voices[0]))
    return;
  for (int i = 1; i < SHOOT_SOUND_VOICES; i++)
    voices[i] = LoadSoundAlias(voices[0]);
  for (int i = 0; i < SHOOT_SOUND_VOICES; i++)
    SetSoundVolume(voices[i], volume);
}

static void UnloadGunSound(Sound voices[SHOOT_SOUND_VOICES]) {
  if (!IsSoundValid(voices[0]))
    return;
  for (int i = 1; i < SHOOT_SOUND_VOICES; i++)
    UnloadSoundAlias(voices[i]);
  UnloadSound(voices[0]); // the aliases share its data, so it goes last
}

// Play the next voice. When all are busy, the oldest restarts, which only
// cuts the end of its echo.
static void PlayGunSound(Sound voices[SHOOT_SOUND_VOICES], int *next) {
  if (!IsSoundValid(voices[*next]))
    return;
  PlaySound(voices[*next]);
  *next = (*next + 1) % SHOOT_SOUND_VOICES;
}

// Where the picture goes in the window: as big as fits, with black bars only
// if the window has a different shape.
static Rectangle GameArea(Vector2 frame) {
  float scale = fminf((float)GetScreenWidth() / frame.x,
                      (float)GetScreenHeight() / frame.y);
  float width = frame.x * scale;
  float height = frame.y * scale;
  return (Rectangle){(GetScreenWidth() - width) / 2,
                     (GetScreenHeight() - height) / 2, width, height};
}

// Resize the window (or cover the monitor) and recreate the picture the game
// draws into at the chosen resolution, so it stays sharp.
static void ApplySettings(const Settings *settings, RenderTexture2D *frame) {
  Resolution r = settings->resolution;
  if (settings->fullscreen != IsWindowState(FLAG_BORDERLESS_WINDOWED_MODE))
    ToggleBorderlessWindowed(); // covers the monitor, whatever its size
  if (!settings->fullscreen) {
    int monitor = GetCurrentMonitor();
    Vector2 corner = GetMonitorPosition(monitor);
    SetWindowSize(r.width, r.height);
    SetWindowPosition((int)corner.x + (GetMonitorWidth(monitor) - r.width) / 2,
                      (int)corner.y +
                          (GetMonitorHeight(monitor) - r.height) / 2);
  }

  UnloadRenderTexture(*frame);
  *frame = LoadRenderTexture(r.width, r.height);
  SetTextureFilter(frame->texture, TEXTURE_FILTER_BILINEAR);
}

// Draw a crosshair centered on 'position'.
static void DrawCrosshair(Vector2 position, float scale) {
  float gap = 4 * scale, arm = 10 * scale, thick = 2 * scale;
  Color color = Fade(WHITE, 0.9f);
  DrawRectangleV((Vector2){position.x - gap - arm, position.y - thick / 2},
                 (Vector2){arm, thick}, color);
  DrawRectangleV((Vector2){position.x + gap, position.y - thick / 2},
                 (Vector2){arm, thick}, color);
  DrawRectangleV((Vector2){position.x - thick / 2, position.y - gap - arm},
                 (Vector2){thick, arm}, color);
  DrawRectangleV((Vector2){position.x - thick / 2, position.y + gap},
                 (Vector2){thick, arm}, color);
}

int main(void) {
  InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "top-down shooter");
  SetExitKey(KEY_NULL); // Esc opens the menu; the close button still quits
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
  for (int w = 0; w < WEAPON_COUNT; w++)
    LoadGunSound(assets.gunShots[w], WEAPONS[w].sound, WEAPONS[w].volume);

  static Game game; // static: the map makes it too big for the stack
  InitGame(&game);

  int monitor = GetCurrentMonitor();
  int monitorWidth = GetMonitorWidth(monitor);
  int monitorHeight = GetMonitorHeight(monitor);
  Settings settings = DefaultSettings(monitorWidth, monitorHeight);
  LoadSettings(&settings, SETTINGS_PATH); // keeps the defaults if missing
  Resolution resolutions[MAX_RESOLUTIONS];
  int resolutionCount =
      AvailableResolutions(monitorWidth, monitorHeight, resolutions);

  // The game draws a picture of the chosen resolution here, which is then
  // fitted to the window
  RenderTexture2D frame = {0};
  ApplySettings(&settings, &frame);
  Menu menu = {0};
  Vector2 crosshair = {settings.resolution.width / 2.0f,
                       settings.resolution.height / 2.0f};
  DisableCursor(); // the crosshair takes its place while playing

  int nextShot[WEAPON_COUNT] = {0};
  bool quit = false;
  while (!WindowShouldClose() && !quit) { // window close button
    Vector2 frameSize = {(float)frame.texture.width,
                         (float)frame.texture.height};
    Rectangle area = GameArea(frameSize);

    if (menu.open) {
      switch (UpdateMenu(&menu, ReadMenuInput())) {
      case MENU_RESUME:
        menu.open = false;
        DisableCursor();
        break;
      case MENU_APPLY:
        settings = menu.saved;
        ApplySettings(&settings, &frame);
        SaveSettings(&settings, SETTINGS_PATH);
        crosshair = (Vector2){settings.resolution.width / 2.0f,
                              settings.resolution.height / 2.0f};
        break;
      case MENU_QUIT:
        quit = true;
        break;
      case MENU_NONE:
        break;
      }
    } else if (IsKeyPressed(KEY_ESCAPE)) {
      OpenMenu(&menu, settings, resolutions, resolutionCount);
      EnableCursor();
    } else {
      // The mouse moves the crosshair; a window pixel is frame/area pixels
      Vector2 delta = GetMouseDelta();
      float scale = settings.sensitivity * frameSize.x / area.width;
      crosshair.x = Clamp(crosshair.x + delta.x * scale, 0, frameSize.x);
      crosshair.y = Clamp(crosshair.y + delta.y * scale, 0, frameSize.y);

      UpdateGame(&game, ReadInput(&game, crosshair, frameSize));
      if (game.doorOpened)
        PlaySound(assets.doorOpen);
      if (game.playerFired)
        PlayGunSound(assets.gunShots[game.weapon], &nextShot[game.weapon]);
      if (game.enemyFired) // enemies carry pistols
        PlayGunSound(assets.gunShots[WEAPON_PISTOL], &nextShot[WEAPON_PISTOL]);
      if (game.rankingChanged)
        SaveRanking(&game.ranking, RankingPath(game.level));
    }
    // The menu may have changed the resolution
    frameSize = (Vector2){(float)frame.texture.width,
                          (float)frame.texture.height};
    area = GameArea(frameSize);

    // The HUD and menu are laid out for a screen SCREEN_HEIGHT tall
    float uiScale = frameSize.y / SCREEN_HEIGHT;
    Camera2D ui = {.zoom = uiScale};

    BeginTextureMode(frame);
    DrawGame(&game, assets, frameSize);
    BeginMode2D(ui);
    DrawHud(&game, frameSize.x / uiScale);
    DrawMenu(&menu, frameSize.x / uiScale);
    EndMode2D();
    if (!menu.open && !game.gameOver)
      DrawCrosshair(crosshair, uiScale);
    EndTextureMode();

    BeginDrawing();
    ClearBackground(BLACK);
    // Render textures are stored upside down, hence the negative height
    DrawTexturePro(frame.texture,
                   (Rectangle){0, 0, frameSize.x, -frameSize.y}, area,
                   (Vector2){0, 0}, 0.0f, WHITE);
    EndDrawing();
  }

  UnloadRenderTexture(frame);

  UnloadTexture(assets.player);
  UnloadTexture(assets.zombie);
  UnloadTexture(assets.tiles.wood);
  UnloadTexture(assets.tiles.concrete);
  UnloadTexture(assets.tiles.grass);
  UnloadTexture(assets.tiles.door);
  UnloadTexture(assets.tiles.crate);
  UnloadSound(assets.doorOpen);
  for (int w = 0; w < WEAPON_COUNT; w++)
    UnloadGunSound(assets.gunShots[w]);
  CloseAudioDevice();
  CloseWindow();
  return 0;
}
