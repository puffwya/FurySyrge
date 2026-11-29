#include "Engine/Renderer.h"
#include "Engine/GameSession.h"
#include "Engine/GameState.h"
#include "Engine/TextureManager.h"

#include "Menu/MainMenu.h"
#include "Menu/PauseMenu.h"
#include "Menu/GameOver.h"
#include "Menu/LevelEnd.h"
#include "Intro/StudioIntro.h"

#include "audio/AudioManager.h"

#include "Utils/PathUtils.h"

#include <SDL2/SDL.h>
#include <cstdio>
#include <iostream>
#include <memory>
#include <string>

int SCREEN_WIDTH = 1200;
int SCREEN_HEIGHT = 900;

int main(int argc, char** argv) {
    // Get Base base
    initBasePath();

    Renderer renderer(SCREEN_WIDTH, SCREEN_HEIGHT);

    // UI / Engine lifetime
    MainMenu mainMenu;
    mainMenu.init(renderer.getSDLRenderer(), SCREEN_WIDTH, SCREEN_HEIGHT);

    PauseMenu pauseMenu;
    pauseMenu.init(renderer.getSDLRenderer(), SCREEN_WIDTH, SCREEN_HEIGHT);

    StudioIntro studioIntro;
    studioIntro.init(renderer.getSDLRenderer(), SCREEN_WIDTH, SCREEN_HEIGHT);

    GameOver gameOver;
    gameOver.init(renderer.getSDLRenderer(), SCREEN_WIDTH, SCREEN_HEIGHT);

    LevelEnd levelEnd;
    levelEnd.init(renderer.getSDLRenderer(), SCREEN_WIDTH, SCREEN_HEIGHT);

    AudioManager audio;
    audio.init();

    audio.loadSFX("menu_up", "Assets/audio/menu_up.mp3");
    audio.loadSFX("menu_enter", "Assets/audio/menu_enter.mp3");

    audio.loadSFX("lvlEnd_wordsCollide", "Assets/audio/lvlEnd_wordsCollide.mp3");
    audio.loadSFX("GameOverOOF", "Assets/audio/GameOverOOF.mp3");

    audio.loadSFX("wall_slide", "Assets/audio/wall_slide.mp3");
    audio.loadSFX("walk", "Assets/audio/walk1.mp3");
    audio.loadSFX("jump", "Assets/audio/jump.mp3");

    audio.loadSFX("gun_pickup", "Assets/audio/gun_pickup.mp3");
    audio.loadSFX("heal_pickup", "Assets/audio/heal_pickup.mp3");
    audio.loadSFX("armor_pickup", "Assets/audio/armor_pickup.mp3");
    audio.loadSFX("ammo_pickup", "Assets/audio/ammo_pickup.mp3");

    audio.loadSFX("gun_click", "Assets/audio/gun_click.mp3");
    audio.loadSFX("item_swap", "Assets/audio/item_swap.mp3");
    audio.loadSFX("pistol_shoot", "Assets/audio/pistol_shoot.mp3");
    audio.loadSFX("pistol_reload", "Assets/audio/pistol_reload.mp3");
    audio.loadSFX("shotgun_shoot", "Assets/audio/shotgun_shoot.mp3");
    audio.loadSFX("shotgun_reload", "Assets/audio/shotgun_reload.mp3");
    audio.loadSFX("mg_shoot", "Assets/audio/mg_shoot.mp3");
    audio.loadSFX("mg_reload", "Assets/audio/mg_reload.mp3");

    audio.loadSFX("base_attack", "Assets/audio/base_attack.mp3");
    audio.loadSFX("tank_attack", "Assets/audio/tank_attack.mp3");
    audio.loadSFX("shooter_attack", "Assets/audio/shooter_attack.mp3");
    audio.loadSFX("fast_attack", "Assets/audio/fast_attack.mp3");
    audio.loadSFX("lava_burn", "Assets/audio/lava_burn.mp3");

    audio.loadSFX("zombie_dead_base", "Assets/audio/zombie_dead_base.mp3");
    audio.loadSFX("zombie_dead_fast", "Assets/audio/zombie_dead_fast.mp3");
    audio.loadSFX("zombie_dead_shooter", "Assets/audio/zombie_dead_shooter.mp3");
    audio.loadSFX("zombie_dead_tank", "Assets/audio/zombie_dead_tank.mp3");

    audio.loadSFX("zombie_idle_base", "Assets/audio/zombie_idle_base.mp3");
    audio.loadSFX("zombie_idle_fast", "Assets/audio/zombie_idle_fast.mp3");
    audio.loadSFX("zombie_idle_shooter", "Assets/audio/zombie_idle_shooter.mp3");
    audio.loadSFX("zombie_idle_tank", "Assets/audio/zombie_idle_tank.mp3");

    audio.loadSFX("zombie_chase_base", "Assets/audio/zombie_chase_base.mp3");
    audio.loadSFX("zombie_chase_fast", "Assets/audio/zombie_chase_fast.mp3");
    audio.loadSFX("zombie_chase_shooter", "Assets/audio/zombie_chase_shooter.mp3");
    audio.loadSFX("zombie_chase_tank", "Assets/audio/zombie_chase_tank.mp3");

    // Load geometry textures
    TextureManager textures;

    textures.load("floor1", "Assets/geometry_textures/floor1.png");
    textures.load("wall1", "Assets/geometry_textures/wall1.png");
    textures.load("wallSliding", "Assets/geometry_textures/wallSliding.png");
    textures.load("wallDoor", "Assets/geometry_textures/wallDoor.png");
    textures.load("lava1", "Assets/geometry_textures/lava1.png");
    textures.load("wallTop1", "Assets/geometry_textures/wallTop1.png");

    uint32_t* pixels = new uint32_t[SCREEN_WIDTH * SCREEN_HEIGHT];

    // Game state
    GameState gameState = GameState::StudioIntro;
    std::unique_ptr<GameSession> session = nullptr;

    // Game Difficulty
    Difficulty difficulty = Difficulty::Medium;

    // Debug: --dump <outdir> <tag> [level] renders a yaw x pitch grid of
    // world-only frames to <outdir>/<tag>_yawNNN_pNN.ppm and exits, so
    // projection changes can be eyeballed without playtesting. The optional
    // level index advances the session first (e.g. 1 = level 2). See
    // GameSession::dumpWorldFrame.
    if (argc >= 4 && std::string(argv[1]) == "--dump") {
        const std::string outDir = argv[2];
        const std::string tag = argv[3];
        auto dumpSession = std::make_unique<GameSession>(
            renderer, SCREEN_WIDTH, SCREEN_HEIGHT, difficulty);
        if (argc >= 5) {
            const int wantLevel = std::atoi(argv[4]);
            for (int i = 0; i < wantLevel; ++i)
                if (!dumpSession->advanceLevel()) break;
        }
        static const float kYaws[]     = { 0.0f, 90.0f, 180.0f, 270.0f };
        static const float kPitches[]  = { 0.0f, 20.0f, -20.0f, 40.0f, -40.0f };
        int written = 0;
        for (float yaw : kYaws) {
            for (float pitch : kPitches) {
                char name[128];
                std::snprintf(name, sizeof(name), "/%s_yaw%03d_p%+03d.ppm",
                              tag.c_str(), int(yaw), int(pitch));
                dumpSession->dumpWorldFrame(pixels, SCREEN_WIDTH, SCREEN_HEIGHT,
                                            textures, yaw, pitch, outDir + name);
                ++written;
            }
        }
        std::cout << "dumped " << written << " frames to " << outDir << "\n";
        return 0;
    }

    bool running = true;
    bool mainRun = true;

    Uint32 last = SDL_GetTicks();
    float pauseT = 0.0f;

    // Mouse capture: relative mode while playing (hidden cursor, motion
    // deltas for mouselook), free cursor for menus/pause. Idempotent so
    // it is safe to call every frame; re-capturing flushes stale deltas
    // so menu cursor motion can't whip the view around on resume.
    auto setMouseCapture = [](bool capture) {
        if ((SDL_GetRelativeMouseMode() == SDL_TRUE) == capture) return;
        SDL_SetRelativeMouseMode(capture ? SDL_TRUE : SDL_FALSE);
        if (capture) {
            int flushX = 0, flushY = 0;
            SDL_GetRelativeMouseState(&flushX, &flushY);
        }
    };

    // =========================
    // Main game loop
    // =========================
    while (mainRun) {
        running = true;

        // -------------------------
        // INTRO
        // -------------------------
        if (gameState == GameState::StudioIntro) {

            audio.stopMusic();
            audio.playMusic(resolvePath("Assets/audio/IntroJingle.mp3"), false);

            studioIntro.start();

            while (running && gameState == GameState::StudioIntro) {
                setMouseCapture(false);
                Uint32 now = SDL_GetTicks();
                float dt = (now - last) / 1000.f;
                last = now;

                SDL_Event e;
                while (SDL_PollEvent(&e)) {
                    if (e.type == SDL_QUIT) {
                        running = false;
                        mainRun = false;
                    }
                    studioIntro.handleEvent(e, gameState);
                }

                studioIntro.update(dt, gameState);
                studioIntro.render(renderer.getSDLRenderer());
                renderer.present();
            }
        }

        // -------------------------
        // MAIN MENU
        // -------------------------
        if (gameState == GameState::MainMenu) {

            audio.stopMusic();
            audio.playMusic(resolvePath("Assets/audio/FurySyrgeMainTheme.mp3"), true);

            while (running && gameState == GameState::MainMenu) {
                setMouseCapture(false);
                Uint32 now = SDL_GetTicks();
                float dt = (now - last) / 1000.f;
                last = now;

                SDL_Event e;
                while (SDL_PollEvent(&e)) {
                    if (e.type == SDL_QUIT) {
                        running = false;
                        mainRun = false;
                    }

                    mainMenu.handleInput(e, gameState, running, mainRun, difficulty, audio);
                }

                // Start game and create new game session
                if (gameState == GameState::Playing && !session) {
                    session = std::make_unique<GameSession>(
                        renderer,
                        SCREEN_WIDTH,
                        SCREEN_HEIGHT,
                        difficulty
                    );
                }

                mainMenu.updateCursor(dt);
                mainMenu.render(renderer.getSDLRenderer(), difficulty);
                renderer.present();
            }
        }

        // -------------------------
        // GAMEPLAY
        // -------------------------
        else if (gameState == GameState::Playing && session) {

            audio.stopMusic();
            audio.playMusic(resolvePath("Assets/audio/FurySyrgeLVL1Theme.mp3"), true);

            while (running && gameState != GameState::MainMenu) {
                Uint32 now = SDL_GetTicks();
                float dt = (now - last) / 1000.f;
                last = now;

                // -------------------------
                // LEVEL END
                // -------------------------
                if (gameState == GameState::LevelEnd) {
                    setMouseCapture(false);
                    if (!levelEnd.startedMusic) {
                        audio.stopMusic();   
                        audio.playMusic(resolvePath("Assets/audio/FurySyrgeLvlComplete.mp3"), false);
                        levelEnd.startedMusic = true;
                    }

                    SDL_Event e;
                    while (SDL_PollEvent(&e)) {
                        if (e.type == SDL_QUIT) {
                            running = false;
                            mainRun = false;
                        }
                        levelEnd.handleInput(e, gameState, running);
                    }

                    levelEnd.update(dt, gameState, audio);

                    // `running` guards ESC (which also lands on MainMenu but
                    // means "quit", not "advance").
                    if (gameState == GameState::MainMenu && running && session) {
                        if (session->advanceLevel()) {
                            // Campaign continues: resume play on the next level.
                            levelEnd.startedMusic = false;
                            levelEnd.resetAnimation();
                            audio.stopMusic();
                            audio.playMusic(
                                resolvePath("Assets/audio/FurySyrgeLVL1Theme.mp3"), true);
                            gameState = GameState::Playing;
                        } else {
                            session.reset();
                            levelEnd.startedMusic = false;
                            levelEnd.resetAnimation();
                            break;
                        }
                    }

                    // Skip the stats redraw on the frame the level advances,
                    // so the transition goes straight to the new level.
                    if (gameState == GameState::LevelEnd) {
                        levelEnd.render(renderer.getSDLRenderer(), session->player, session->enemyManager);
                        renderer.present();
                    }
                }

                // ======================
                // PLAYER DIE
                // ======================
                // NOTE: chained with `else` so the GAME RUNNING branch below
                // never runs while the LevelEnd stats screen is up -- it used
                // to re-render/re-simulate the world behind the stats screen
                // (flicker, mouse re-capture, player could even die mid-stats).
                else if (gameState == GameState::PlayerDead)
                {
                    setMouseCapture(false);
                    if (!gameOver.startedMusic) {
                        audio.stopMusic();
                        audio.playMusic(resolvePath("Assets/audio/GameOver.mp3"), false);
                        audio.playSFX("GameOverOOF");
                        gameOver.startedMusic = true;
                    }

                    SDL_Event e;
                    while (SDL_PollEvent(&e)) {
                        if (e.type == SDL_QUIT)
                        {
                            running = false;
                            mainRun = false;
                        }
                        gameOver.handleInput(e, gameState, running);
                    }

                    gameOver.update(dt, gameState);

                    if (gameState == GameState::MainMenu && session) {
                        session.reset();
                        gameOver.startedMusic = false;
                        gameOver.reset();
                        break;
                    }
                    if (session) {
                        session->render(renderer, pixels, SCREEN_WIDTH, SCREEN_HEIGHT, textures);
                    }

                    gameOver.render(renderer.getSDLRenderer());
                    renderer.present();
                }

                // ======================
                // PAUSED
                // ======================
                else if (gameState == GameState::Paused) {
                    setMouseCapture(false);
                    pauseT = std::min(pauseT + 0.1f, 1.0f);

                    // Render frozen world
                    session->renderPaused(
                        renderer,
                        pixels,
                        SCREEN_WIDTH,
                        SCREEN_HEIGHT,
                        pauseT,
                        textures
                    );

                    SDL_Renderer* sdl = renderer.getSDLRenderer();
                    SDL_Texture* screen = renderer.getScreenTexture();

                    SDL_SetTextureBlendMode(screen, SDL_BLENDMODE_BLEND);

                    int blurRadius = (int)(pauseT * 3);
                    Uint8 blurAlpha = (Uint8)(pauseT * 12);

                    for (int x = -blurRadius; x <= blurRadius; x += 2) {
                        for (int y = -blurRadius; y <= blurRadius; y += 2) {
                            if (x == 0 && y == 0) continue;
                            SDL_Rect dst = { x, y, SCREEN_WIDTH, SCREEN_HEIGHT };
                            SDL_SetTextureAlphaMod(screen, blurAlpha);
                            SDL_RenderCopy(sdl, screen, nullptr, &dst);
                        }
                    }

                    SDL_SetTextureAlphaMod(screen, 255);

                    Uint8 dimAlpha = (Uint8)(pauseT * 120);
                    SDL_SetRenderDrawBlendMode(sdl, SDL_BLENDMODE_BLEND);
                    SDL_SetRenderDrawColor(sdl, 0, 0, 0, dimAlpha);
                    SDL_RenderFillRect(sdl, nullptr);

                    SDL_Event e;
                    while (SDL_PollEvent(&e)) {
                        if (e.type == SDL_QUIT) {
                            running = false;
                            mainRun = false;
                        }
                        pauseMenu.handleInput(e, gameState, running, audio);
                    }

                    // Exit to menu, destroy current game session
                    if (gameState == GameState::MainMenu) {
                        session.reset();
                        pauseT = 0.0f;

                        // Restore clean renderer state
                        SDL_Renderer* sdl = renderer.getSDLRenderer();
                    
                        SDL_SetRenderDrawBlendMode(sdl, SDL_BLENDMODE_NONE);
                        SDL_SetRenderDrawColor(sdl, 0, 0, 0, 255);
   
                        SDL_Texture* screen = renderer.getScreenTexture();
                        SDL_SetTextureBlendMode(screen, SDL_BLENDMODE_NONE);
                        SDL_SetTextureAlphaMod(screen, 255);

                        break;
                    }

                    pauseMenu.updateCursor();
                    pauseMenu.render(renderer.getSDLRenderer());
                    renderer.present();

                    // Restore clean renderer state                        
                    SDL_SetRenderDrawBlendMode(sdl, SDL_BLENDMODE_NONE);
                    SDL_SetRenderDrawColor(sdl, 0, 0, 0, 255);
                            
                    SDL_SetTextureBlendMode(screen, SDL_BLENDMODE_NONE);
                    SDL_SetTextureAlphaMod(screen, 255);
                }

                // ======================
                // GAME RUNNING
                // ======================
                else {
                    pauseT = 0.0f;
                    setMouseCapture(true);

                    SDL_Event e;
                    while (SDL_PollEvent(&e)) {
                        if (e.type == SDL_QUIT) {
                            running = false;
                            mainRun = false;
                        }
                    }

                    const Uint8* keys = SDL_GetKeyboardState(nullptr);

                    session->update(dt, keys, gameState, audio);
                    session->render(renderer, pixels, SCREEN_WIDTH, SCREEN_HEIGHT, textures);
                }
            }
        }
    }
    delete[] pixels;
    audio.shutdown();
    studioIntro.cleanup();
    return 0;
}
