// The guns the player can use and buy between levels.
#ifndef WEAPON_H
#define WEAPON_H

typedef enum WeaponId {
  WEAPON_PISTOL,
  WEAPON_SHOTGUN,
  WEAPON_RIFLE,
  WEAPON_COUNT
} WeaponId;

typedef struct Weapon {
  const char *name;
  int price;       // in points
  float damage;    // enemy health lost per pellet
  float shotSpeed;
  int pellets;     // shots per trigger pull
  float spread;    // degrees between pellets
  int fireFrames;  // frames between trigger pulls
  int burst;       // volleys per trigger pull
  int burstFrames; // frames between volleys of a burst
  const char *sound; // played once per trigger pull, relative to the game
  float volume;
} Weapon;

extern const Weapon WEAPONS[WEAPON_COUNT];

#endif
