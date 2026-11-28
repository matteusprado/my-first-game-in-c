#include "weapon.h"

// The rifle's sound has both shots of the burst in it, about 107 ms apart.
// Pulls 13 frames (216 ms) apart keep every shot evenly spaced, so holding the
// trigger sounds like one continuous automatic. The shotgun's sound ends with
// the pump, so its fireFrames lets it finish.
const Weapon WEAPONS[WEAPON_COUNT] = {
    [WEAPON_PISTOL] = {.name = "PISTOL",
                       .price = 0,
                       .damage = 20.0f,
                       .shotSpeed = 10.0f,
                       .pellets = 1,
                       .spread = 0.0f,
                       .fireFrames = 20,
                       .burst = 1,
                       .burstFrames = 0,
                       .sound = "assets/sounds/shot.mp3",
                       .volume = 1.0f},
    [WEAPON_SHOTGUN] = {.name = "SHOTGUN",
                        .price = 150,
                        .damage = 15.0f,
                        .shotSpeed = 9.0f,
                        .pellets = 5,
                        .spread = 8.0f,
                        .fireFrames = 60,
                        .burst = 1,
                        .burstFrames = 0,
                        .sound = "assets/sounds/shotgun-shot-and-cocking.mp3",
                        .volume = 0.8f},
    [WEAPON_RIFLE] = {.name = "RIFLE",
                      .price = 300,
                      .damage = 25.0f,
                      .shotSpeed = 14.0f,
                      .pellets = 1,
                      .spread = 0.0f,
                      .fireFrames = 13,
                      .burst = 2,
                      .burstFrames = 6,
                      .sound = "assets/sounds/M4A1-Rifle-Two-Shot-Burst.wav",
                      .volume = 0.5f},
};
