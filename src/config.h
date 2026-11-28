// Tuning values for the whole game. Change the numbers here to rebalance it.
// The speed of each level lives in level.c, the layouts in assets/maps/.
#ifndef CONFIG_H
#define CONFIG_H

// The part of the world the maps are built for: each one is at least 5 of
// these big and every zombie starts outside it (checked by TestLevelFiles).
// Any resolution is zoomed to fill the screen without showing more than this.
// The HUD is laid out for a screen SCREEN_HEIGHT tall.
#define SCREEN_WIDTH 1920
#define SCREEN_HEIGHT 1080
#define TARGET_FPS 60

// Mouse sensitivity, set in the options menu
#define SENSITIVITY_MIN 0.25f
#define SENSITIVITY_MAX 3.0f
#define SENSITIVITY_STEP 0.25f

// Map
#define TILE_SIZE 64
#define MAP_MAX_WIDTH 64 // in tiles
#define MAP_MAX_HEIGHT 64

// Player
#define PLAYER_SPEED 6.0f
#define PLAYER_RADIUS 16.0f
#define PLAYER_MAX_HEALTH 100.0f
#define PLAYER_INVINCIBLE_FRAMES 120 // 1 second of invincibility after a hit

// Player shots. Damage, speed and fire rate of each gun live in weapon.c.
#define MAX_SHOOTS 32
#define SHOOT_RADIUS 3.0f
#define SHOOT_SOUND_VOICES 8 // copies of each gun sound that can overlap

// Enemies. All zombies are the same size; big ones are tougher.
#define MAX_ENEMIES 32
#define ENEMY_RADIUS 18.0f

#define SMALL_ENEMY_HEALTH 120.0f // 6 pistol shots
#define SMALL_ENEMY_SPEED 2.5f
#define SMALL_ENEMY_CONTACT_DAMAGE 10.0f // player health lost on contact
#define SMALL_ENEMY_SHOT_DAMAGE 5.0f     // player health lost per enemy shot
#define SMALL_ENEMY_FIRE_FRAMES 30       // frames between shots
#define SMALL_ENEMY_POINTS 10            // player points for killing one

#define BIG_ENEMY_HEALTH 280.0f // 14 pistol shots
#define BIG_ENEMY_SPEED 1.5f
#define BIG_ENEMY_CONTACT_DAMAGE 20.0f
#define BIG_ENEMY_SHOT_DAMAGE 12.0f
#define BIG_ENEMY_FIRE_FRAMES 10
#define BIG_ENEMY_POINTS 25

// Enemy shots
#define MAX_ENEMY_SHOOTS 32
#define ENEMY_SHOOT_SPEED 6.0f // slower than the player's, so you can dodge
#define ENEMY_REACTION_FRAMES                                                  \
  30 // delay before the first shot after spotting you

// Enemy hearing
#define HEARING_RANGE 480.0f // hears a gunshot this far away; half behind walls

// Enemy vision
#define VISION_RANGE 320.0f
#define VISION_HALF_ANGLE 35.0f   // degrees to each side of where it faces
#define VISION_RAYS 24            // more rays = smoother cone
#define IDLE_LOOK_ANGLE 45.0f     // idle enemies look this far left and right
#define IDLE_LOOK_SPEED 0.02f     // how fast they look around
#define SEARCH_GIVE_UP_FRAMES 180 // stop searching after 3 seconds stuck

// Levels
#define MAX_LEVELS 5
#define CLEAR_BONUS 100    // every zombie dead when you reach the exit
#define FLAWLESS_BONUS 200 // ...and you never got hit (adds to CLEAR_BONUS)
#define LEVEL_BANNER_FRAMES 120 // "LEVEL N" message shown for 2 seconds

#endif
