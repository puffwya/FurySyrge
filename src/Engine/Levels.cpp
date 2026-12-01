// Level definitions: one self-contained LevelDef per level.
//
// The ASCII grid is the whole layout -- every tile, height, flag and spawn
// point is visible in one picture. Cell ceilings are derived by the loader
// (Map::loadLevel): h<0 => 10 (open above), 0<h<1 => h+1, h==0 => 1.0,
// walls => wallCH.
//
// Legend:
//   #  wall at wallHeight       S  sliding wall (opens when its wave starts)
//   E  exit door wall           W  crate block   (wall, h=0.5)
//   C  low cover (wall, h=0.25) ~  lava rim      (wall, h=-0.25, burns)
//   .  floor h=0                x/X escape tile, flat / raised floor
//                               (step off => level complete)
//   s  enemy spawn point        1/2/3  step h=0.25/0.5/0.75 (walkable floor)
//   4  raised floor h=0.9       !  lava pit     (floor, h=-0.5, burns)
//
// Waves, per-wave sliding doors, wave rewards, the final corridor doors,
// the starting pickups, the player spawn and the spawn-room exit line are
// all level data -- adding a level means adding one entry here, no engine
// code.
//
// Round-trip verified: gen_grid encodes the live Map state back to these
// chars and dumps every cell field; the output must match the pre-migration
// golden snapshot (single known deviation: level 2's spawn tile now also
// occupies rawMap, so bullets stop on it like level 1's spawn tiles).
#include "LevelDef.h"

static const LevelDef LEVELS[] = {
    {  // ---- Level 1: arena -- crate cover, lava rim, sliding wave rooms, south exit ----
        {  // ASCII grid
            "##############################",  // y=00
            "#####...####......####...#####",  // y=01
            "####......................####",  // y=02
            "#####...####......####...#####",  // y=03
            "##############SS##############",  // y=04
            "##############SS##############",  // y=05
            "######..................######",  // y=06
            "###..S..WWW........WWW..S..###",  // y=07
            "###..S..WWW.s......WWW.sS..###",  // y=08
            "###..S..WWW........WWW..S..###",  // y=09
            "######..................######",  // y=10
            "######..................######",  // y=11
            "######...C.~~~~~~~~.C...######",  // y=12
            "######.....~......~.....######",  // y=13
            "######.....~......~.....######",  // y=14
            "######.....~......~.....######",  // y=15
            "######.....~......~.....######",  // y=16
            "######...C.~~~~~~~~.C...######",  // y=17
            "######..................######",  // y=18
            "######..................######",  // y=19
            "###..S..WWW........WWW..S..###",  // y=20
            "###..Ss.WWW..#..#s.WWW..S..###",  // y=21
            "###..S..WWW........WWW..S..###",  // y=22
            "######..................######",  // y=23
            "##############SS##############",  // y=24
            "#############....#############",  // y=25
            "#############....#############",  // y=26
            "##############xx##############",  // y=27
            "##############EE##############",  // y=28
            "##############################",  // y=29
        },
        1.0f, 1.0f,  // wallHeight, wallCH
        14.5f, 2.5f, 0.0f, 10.0f,  // playerSpawnX/Y, angle, spawnExitY
        {  // waves (spawnPoints left empty = all "s" tiles)
        {  // wave 1: opening rush from the start room
            6.0f,
            { EnemyType::Base, EnemyType::Base, EnemyType::Base,
              EnemyType::Fast, EnemyType::Base, EnemyType::Fast },
            { {14,4}, {14,5}, {15,4}, {15,5} },
            {}
        },
        {  // wave 2: east door opens, shotgun behind it
            5.0f,
            { EnemyType::Base, EnemyType::Fast, EnemyType::Base,
              EnemyType::Fast, EnemyType::Base, EnemyType::Shooter,
              EnemyType::Base, EnemyType::Shooter },
            { {24,7}, {24,8}, {24,9} },
            { {25.5f, 8.5f, PickupType::Weapon, WeaponType::Shotgun} }
        },
        {  // wave 3: south-east door, health + armor reward
            5.0f,
            { EnemyType::Base, EnemyType::Shooter, EnemyType::Fast,
              EnemyType::Fast, EnemyType::Shooter, EnemyType::Base,
              EnemyType::Shooter, EnemyType::Base, EnemyType::Base,
              EnemyType::Fast },
            { {24,20}, {24,21}, {24,22} },
            { {25.0f, 21.5f, PickupType::Health, WeaponType::None},
              {26.0f, 21.5f, PickupType::Armor,  WeaponType::None} }
        },
        {  // wave 4: west door opens, MG behind it
            5.0f,
            { EnemyType::Fast, EnemyType::Shooter, EnemyType::Base,
              EnemyType::Shooter, EnemyType::Shooter, EnemyType::Base,
              EnemyType::Shooter, EnemyType::Base, EnemyType::Shooter,
              EnemyType::Fast, EnemyType::Shooter, EnemyType::Fast },
            { {5,7}, {5,8}, {5,9} },
            { {4.5f, 8.5f, PickupType::Weapon, WeaponType::Mg} }
        },
        {  // wave 5: tank finale, south-west door, health + armor reward
            5.0f,
            { EnemyType::Tank, EnemyType::Tank, EnemyType::Tank },
            { {5,20}, {5,21}, {5,22} },
            { {5.0f, 21.5f, PickupType::Health, WeaponType::None},
              {4.0f, 21.5f, PickupType::Armor,  WeaponType::None} }
        },
        },
        { {14,24}, {15,24} },  // finalWalls: corridor to the exit, opens after the last wave
        {  // initialPickups
            { 23.5f, 2.5f, PickupType::Health, WeaponType::None },
            { 5.5f, 2.5f, PickupType::Weapon, WeaponType::Pistol },
        },
        0.88f,  // defaultLight
    },
    {  // ---- Level 2: ruined city -- NW safehouse, burning crater, overpass exit ----
        {  // ASCII grid
            "##############################",  // y=00
            "#.....#..###......##..###..###",  // y=01
            "#.....#s.###......##..###..###",  // y=02
            "#.....#..###......##..###..###",  // y=03
            "##SS###..###......##..###..###",  // y=04
            "##SS###..#####SS####..###SS###",  // y=05
            "#..........WW...........Cs...#",  // y=06
            "#.........s......C...........#",  // y=07
            "#......................#######",  // y=08
            "#.....................#44444##",  // y=09
            "#.....................#44444##",  // y=10
            "#..........~~~~~~~....#44444##",  // y=11
            "#..........~!!!!!~....#4444XE#",  // y=12
            "#..........~!!!!!~....#4444XE#",  // y=13
            "#..........~!!!!!~WW..#44444##",  // y=14
            "#..........~!!!!!~C...#44444##",  // y=15
            "#..........~~~~~~~....#44444##",  // y=16
            "#...WW............s...#44444##",  // y=17
            "#.....................#3333###",  // y=18
            "#.........s...........#2222###",  // y=19
            "#......CC.............#1111###",  // y=20
            "#......................SSSS..#",  // y=21
            "#........s...WW..............#",  // y=22
            "##SS###......................#",  // y=23
            "#.....#......##S##........C..#",  // y=24
            "#.....#......#...#...........#",  // y=25
            "#.....#......#...#......WW...#",  // y=26
            "#.....#......#####...........#",  // y=27
            "#######...C.......s..........#",  // y=28
            "##############################",  // y=29
        },
        1.9f, 2.9f,  // wallHeight, wallCH
        3.5f, 2.5f, 1.5708f, 8.0f,  // spawn NW safehouse, facing the door; spawnExitY closes it behind you
        {  // waves (spawnPoints left empty = all "s" tiles)
        {  // wave 1: safehouse door opens, rush from alley and streets
            5.0f,
            { EnemyType::Base, EnemyType::Base, EnemyType::Base,
              EnemyType::Fast, EnemyType::Fast, EnemyType::Base },
            { {2,4}, {3,4}, {2,5}, {3,5} },
            {}, {}
        },
        {  // wave 2: garage cache opens, shotgun inside
            5.0f,
            { EnemyType::Base, EnemyType::Base, EnemyType::Fast,
              EnemyType::Fast, EnemyType::Shooter, EnemyType::Shooter,
              EnemyType::Base, EnemyType::Fast },
            { {2,23}, {3,23} },
            { {3.5f, 26.0f, PickupType::Weapon, WeaponType::Shotgun} }, {}
        },
        {  // wave 3: courtyard cache opens, health + armor
            5.0f,
            { EnemyType::Base, EnemyType::Shooter, EnemyType::Fast,
              EnemyType::Shooter, EnemyType::Base, EnemyType::Fast,
              EnemyType::Shooter, EnemyType::Base, EnemyType::Fast,
              EnemyType::Base },
            { {14,5}, {15,5} },
            { {14.5f, 2.5f, PickupType::Health, WeaponType::None},
              {16.5f, 2.5f, PickupType::Armor,  WeaponType::None} }, {}
        },
        {  // wave 4: kiosk cache opens, MG
            5.0f,
            { EnemyType::Fast, EnemyType::Shooter, EnemyType::Fast,
              EnemyType::Shooter, EnemyType::Base, EnemyType::Shooter,
              EnemyType::Fast, EnemyType::Base, EnemyType::Shooter,
              EnemyType::Fast, EnemyType::Base, EnemyType::Base },
            { {15,24} },
            { {15.5f, 25.5f, PickupType::Weapon, WeaponType::Mg} }, {}
        },
        {  // wave 5: tank finale, alley ammo cache opens
            5.5f,
            { EnemyType::Tank, EnemyType::Tank, EnemyType::Tank,
              EnemyType::Shooter, EnemyType::Shooter, EnemyType::Base },
            { {25,5}, {26,5} },
            { {25.5f, 2.5f, PickupType::Ammo, WeaponType::Shotgun},
              {26.5f, 3.5f, PickupType::Ammo, WeaponType::Mg} }, {}
        },
        },
        { {23,21}, {24,21}, {25,21}, {26,21} },  // finalWalls: ramp gate to the overpass, opens after the last wave
        {  // initialPickups: stocked safehouse -- gear up before the door opens
            { 1.5f, 1.5f, PickupType::Health, WeaponType::None },   // NW corner
            { 5.5f, 1.5f, PickupType::Armor,  WeaponType::None },   // NE corner
            { 1.5f, 3.5f, PickupType::Ammo,   WeaponType::Pistol }, // SW corner
            { 5.5f, 3.5f, PickupType::Ammo,   WeaponType::Shotgun },// SE corner
            { 3.5f, 3.5f, PickupType::Ammo,   WeaponType::Mg },     // on the way out the door
        },
        0.92f,  // defaultLight
    },
};

const LevelDef& getLevel(int index) {
    if (index < 0) index = 0;
    if (index >= (int)(sizeof(LEVELS) / sizeof(LEVELS[0])))
        index = (int)(sizeof(LEVELS) / sizeof(LEVELS[0])) - 1;
    return LEVELS[index];
}

int levelCount() {
    return (int)(sizeof(LEVELS) / sizeof(LEVELS[0]));
}
