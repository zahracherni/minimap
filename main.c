#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <SDL2/SDL_mixer.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <math.h>
#include "minimap.h"

// --- Structure for NPC (Enemy) ---
typedef struct {
    SDL_Rect rect;
    int active;
    int direction;
    int frame;
    Uint32 lastMove;
    int health;
    int isHit;
    Uint32 hitTime;
} NPC;

// --- Structure for Mobile Platform ---
typedef struct {
    SDL_Rect rect;
    int active;
    int direction;
    int speed;
    int leftBound;
    int rightBound;
} MobilePlatform;

// --- Structure for Snow Effect ---
typedef struct {
    SDL_Texture* snowTexture;
    SDL_Rect position;
    double angle;
    int active;
    int timer;
} SnowEffect;

// --- GetPixel Function ---
SDL_Color GetPixel(SDL_Surface *pSurface, int x, int y) {
    SDL_Color color = {255, 255, 255, 255}; 
    if (pSurface && x >= 0 && y >= 0 && x < pSurface->w && y < pSurface->h) {
        Uint32 *pixels = (Uint32 *)pSurface->pixels;
        Uint32 pixel = pixels[(y * pSurface->w) + x];
        SDL_GetRGB(pixel, pSurface->format, &color.r, &color.g, &color.b);
    }
    return color;
}

// Perfect pixel collision function (walls) - BLACK = WALL
int collisionParfaite(SDL_Surface *mask, SDL_Rect pos) {
    if (!mask) return 0;
    
    if (pos.x < 0 || pos.y < 0 || pos.x + pos.w > 800 || pos.y + pos.h > 600) {
        return 1;
    }
    
    float scaleX = (float)mask->w / 800.0f;
    float scaleY = (float)mask->h / 600.0f;
    
    int sx = (int)(pos.x * scaleX);
    int sy = (int)(pos.y * scaleY);
    int sw = (int)(pos.w * scaleX);
    int sh = (int)(pos.h * scaleY);
    
    int px[8] = {sx, sx + sw/2, sx + sw, sx, sx + sw, sx, sx + sw/2, sx + sw};
    int py[8] = {sy, sy, sy, sy + sh/2, sy + sh/2, sy + sh, sy + sh, sy + sh};
    
    for (int i = 0; i < 8; i++) {
        if (px[i] >= 0 && px[i] < mask->w && py[i] >= 0 && py[i] < mask->h) {
            SDL_Color c = GetPixel(mask, px[i], py[i]);
            if (c.r == 0 && c.g == 0 && c.b == 0) return 1;
        }
    }
    return 0;
}

// Check collision between player and NPC
int collisionPlayerNPC(SDL_Rect player, SDL_Rect npc) {
    return (player.x < npc.x + npc.w &&
            player.x + player.w > npc.x &&
            player.y < npc.y + npc.h &&
            player.y + player.h > npc.y);
}

// Check collision between player and mobile platform
int collisionPlayerPlatform(SDL_Rect player, SDL_Rect platform) {
    return (player.x < platform.x + platform.w &&
            player.x + player.w > platform.x &&
            player.y < platform.y + platform.h &&
            player.y + player.h > platform.y);
}

// Initialize NPC
void initNPCs(NPC npcs[], int *count, int level) {
    if (level == 1) {
        npcs[0].rect = (SDL_Rect){300, 400, 60, 60};
        npcs[0].active = 1;
        npcs[0].direction = 1;
        npcs[0].frame = 0;
        npcs[0].lastMove = 0;
        npcs[0].health = 3;
        npcs[0].isHit = 0;
        npcs[0].hitTime = 0;
        
        npcs[1].rect = (SDL_Rect){550, 200, 60, 60};
        npcs[1].active = 1;
        npcs[1].direction = -1;
        npcs[1].frame = 0;
        npcs[1].lastMove = 0;
        npcs[1].health = 3;
        npcs[1].isHit = 0;
        npcs[1].hitTime = 0;
        *count = 2;
    } else {
        npcs[0].rect = (SDL_Rect){200, 300, 60, 60};
        npcs[0].active = 1;
        npcs[0].direction = 1;
        npcs[0].frame = 0;
        npcs[0].lastMove = 0;
        npcs[0].health = 5;
        npcs[0].isHit = 0;
        npcs[0].hitTime = 0;
        *count = 1;
    }
}

// Update NPC movement
void updateNPCs(NPC npcs[], int count, SDL_Surface *mask) {
    for (int i = 0; i < count; i++) {
        if (!npcs[i].active) continue;
        
        if (npcs[i].isHit && SDL_GetTicks() - npcs[i].hitTime > 200) {
            npcs[i].isHit = 0;
        }
        
        Uint32 now = SDL_GetTicks();
        if (now - npcs[i].lastMove > 500) {
            SDL_Rect nextPos = npcs[i].rect;
            nextPos.x += npcs[i].direction * 8;
            
            if (!collisionParfaite(mask, nextPos)) {
                npcs[i].rect = nextPos;
            } else {
                npcs[i].direction *= -1;
            }
            
            npcs[i].frame = (npcs[i].frame + 1) % 4;
            npcs[i].lastMove = now;
        }
    }
}

// Initialize mobile platforms (Level 1 AND Level 2)
void initMobilePlatforms(MobilePlatform platforms[], int *count, int level) {
    if (level == 1) {
        platforms[0].rect = (SDL_Rect){400, 500, 100, 20};
        platforms[0].active = 1;
        platforms[0].direction = 1;
        platforms[0].speed = 3;
        platforms[0].leftBound = 300;
        platforms[0].rightBound = 600;
        *count = 1;
    } else if (level == 2) {
        platforms[0].rect = (SDL_Rect){500, 450, 100, 20};
        platforms[0].active = 1;
        platforms[0].direction = 1;
        platforms[0].speed = 4;
        platforms[0].leftBound = 350;
        platforms[0].rightBound = 650;
        *count = 1;
    } else {
        *count = 0;
    }
}

// Update mobile platform
void updateMobilePlatforms(MobilePlatform platforms[], int count) {
    for (int i = 0; i < count; i++) {
        if (!platforms[i].active) continue;
        
        platforms[i].rect.x += platforms[i].direction * platforms[i].speed;
        if (platforms[i].rect.x <= platforms[i].leftBound) {
            platforms[i].rect.x = platforms[i].leftBound;
            platforms[i].direction = 1;
        } else if (platforms[i].rect.x + platforms[i].rect.w >= platforms[i].rightBound) {
            platforms[i].rect.x = platforms[i].rightBound - platforms[i].rect.w;
            platforms[i].direction = -1;
        }
    }
}

// Draw NPC health bar
void drawNPCHealth(SDL_Renderer* renderer, NPC npc, SDL_Rect pos) {
    if (npc.health < 3) {
        int barWidth = 60;
        int barHeight = 6;
        int healthWidth = (npc.health * barWidth) / 3;
        
        SDL_Rect bgBar = {pos.x, pos.y - 10, barWidth, barHeight};
        SDL_Rect healthBar = {pos.x, pos.y - 10, healthWidth, barHeight};
        
        SDL_SetRenderDrawColor(renderer, 255, 0, 0, 255);
        SDL_RenderFillRect(renderer, &bgBar);
        SDL_SetRenderDrawColor(renderer, 0, 255, 0, 255);
        SDL_RenderFillRect(renderer, &healthBar);
    }
}

SDL_Surface* LoadCorrectMask(const char* filename) {
    SDL_Surface* temp = SDL_LoadBMP(filename);
    if (!temp) {
        printf("Failed to load mask: %s\n", filename);
        return NULL;
    }
    SDL_Surface* optimized = SDL_ConvertSurfaceFormat(temp, SDL_PIXELFORMAT_RGBA8888, 0);
    SDL_FreeSurface(temp);
    printf("Mask loaded: %s (%dx%d)\n", filename, optimized->w, optimized->h);
    return optimized;
}

int main(int argc, char* argv[]) {
    (void)argc; (void)argv;
    
    srand(time(NULL));
    
    if (SDL_Init(SDL_INIT_VIDEO) < 0) return 1;
    if (IMG_Init(IMG_INIT_PNG) == 0) return 1;
    
    // Initialize SDL_mixer for music
    if (Mix_OpenAudio(44100, MIX_DEFAULT_FORMAT, 2, 2048) < 0) {
        printf("SDL_mixer could not initialize! SDL_mixer Error: %s\n", Mix_GetError());
    } else {
        Mix_Music *music = Mix_LoadMUS("music.mp3");
        if (music == NULL) {
            printf("Failed to load music! SDL_mixer Error: %s\n", Mix_GetError());
        } else {
            Mix_PlayMusic(music, -1);
            printf("🎵 Music started! Press M to mute/unmute 🎵\n");
        }
    }

    SDL_Window* window = SDL_CreateWindow("Maze Runner", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 800, 600, 0);
    if (!window) return 1;
    
    SDL_Renderer* renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);
    if (!renderer) return 1;

    int currentLevel = 1;
    SDL_Rect posJoueur = {100, 450, 80, 80};
    int curFrame = 0, isMoving = 0;
    SDL_RendererFlip flip = SDL_FLIP_NONE;
    int collisionCooldown = 0;
    int screenShakeTimer = 0;
    int screenShakeIntensity = 0;
    SDL_Rect originalCamera = {0, 0, 800, 600};
    SDL_Rect camera = {0, 0, 800, 600};
    int wallHitCooldown = 0;
    int playerHealth = 5;
    int playerScore = 0;
    Uint32 gameStartTime = SDL_GetTicks();
    
    // Variables for platform collision
    int onPlatform = 0;
    int platformShakeTimer = 0;
    
    // Snow effect variables - load snow.png from the same directory
    SnowEffect snow;
    snow.snowTexture = IMG_LoadTexture(renderer, "snow.png");
    snow.position = (SDL_Rect){0, 0, 800, 600};
    snow.angle = 0;
    snow.active = 0;
    snow.timer = 0;
    
    if (snow.snowTexture == NULL) {
        printf("⚠️ Warning: snow.png not found! Snow effect disabled.\n");
        printf("Please put snow.png in the same directory as the game.\n");
    } else {
        printf("❄️ Snow texture loaded successfully! ❄️\n");
    }
    
    SDL_Surface* maskSurf = LoadCorrectMask("mask1.bmp");
    SDL_Texture* backTex = IMG_LoadTexture(renderer, "background1.png");
    SDL_Texture* playerSheet = IMG_LoadTexture(renderer, "gp.png");
    SDL_Texture* npcSheet = IMG_LoadTexture(renderer, "ennemi.png");
    SDL_Texture* platformTex = IMG_LoadTexture(renderer, "platform.png");
    
    NPC npcs[10];
    int npcCount = 0;
    initNPCs(npcs, &npcCount, currentLevel);
    
    MobilePlatform platforms[5];
    int platformCount = 0;
    initMobilePlatforms(platforms, &platformCount, currentLevel);
    
    Minimap m;
    m.backgroundTexture = IMG_LoadTexture(renderer, "minimap1.png");
    m.playerTexture = IMG_LoadTexture(renderer, "gp.png");
    m.minimapPosition = (SDL_Rect){580, 20, 200, 150};
    m.originalPosition = (SDL_Rect){580, 20, 200, 150};
    m.playerPosition = (SDL_Rect){0, 0, 10, 10};
    m.shakeTimer = 0;
    m.shakeIntensity = 5;

    int continuer = 1;
    SDL_Event event;
    Uint32 lastAnimTime = 0;
    
    printf("=== GAME STARTED ===\n");
    printf("Use ARROW KEYS to move\n");
    printf("Press SPACE to attack\n");
    printf("Press SHIFT to run\n");
    printf("Press M to mute/unmute music\n");
    printf("Stand on GREEN platform -> SNOW effect appears and rotates!\n");
    printf("========================================\n");
    
    while (continuer) {
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) continuer = 0;
            if (event.type == SDL_KEYDOWN) {
                if (event.key.keysym.sym == SDLK_ESCAPE) continuer = 0;
                if (event.key.keysym.sym == SDLK_m) {
                    if (Mix_PausedMusic()) {
                        Mix_ResumeMusic();
                        printf("🎵 Music resumed 🎵\n");
                    } else {
                        Mix_PauseMusic();
                        printf("🔇 Music paused 🔇\n");
                    }
                }
            }
        }

        const Uint8 *state = SDL_GetKeyboardState(NULL);
        SDL_Rect nextPos = posJoueur;
        isMoving = 0;
        int speed = 5;
        
        if (state[SDL_SCANCODE_LSHIFT] || state[SDL_SCANCODE_RSHIFT]) {
            speed = 8;
        }
        
        if (state[SDL_SCANCODE_RIGHT]) { 
            nextPos.x += speed; 
            flip = SDL_FLIP_NONE; 
            isMoving = 1; 
        }
        if (state[SDL_SCANCODE_LEFT]) { 
            nextPos.x -= speed; 
            flip = SDL_FLIP_HORIZONTAL; 
            isMoving = 1; 
        }
        if (state[SDL_SCANCODE_UP]) { 
            nextPos.y -= speed; 
            isMoving = 1; 
        }
        if (state[SDL_SCANCODE_DOWN]) { 
            nextPos.y += speed; 
            isMoving = 1; 
        }

        int wallCollision = collisionParfaite(maskSurf, nextPos);
        
        if (wallCollision && wallHitCooldown <= 0 && isMoving) {
            startShakeMinimap(&m, 8, 5);
            wallHitCooldown = 10;
            printf("🌲 Hit obstacle! MINIMAP shaking! 🌲\n");
        }
        
        if (!wallCollision) {
            posJoueur = nextPos;
        }
        
        // Check if player is on platform (WORKS IN BOTH LEVELS)
        int wasOnPlatform = onPlatform;
        onPlatform = 0;
        
        for (int i = 0; i < platformCount; i++) {
            if (platforms[i].active && 
                collisionPlayerPlatform(posJoueur, platforms[i].rect)) {
                onPlatform = 1;
                
                if (!wasOnPlatform) {
                    platformShakeTimer = 20;
                    screenShakeTimer = 15;
                    screenShakeIntensity = 8;
                    startShakeMinimap(&m, 10, 5);
                    
                    // Activate snow effect
                    if (snow.snowTexture) {
                        snow.active = 1;
                        snow.timer = 60;  // Snow effect lasts 60 frames (about 1 second)
                        snow.angle = 0;
                        printf("❄️ Player landed on platform! SNOW effect activated! (Level %d) ❄️\n", currentLevel);
                    }
                }
                break;
            }
        }
        
        if (wasOnPlatform && !onPlatform) {
            platformShakeTimer = 0;
            screenShakeTimer = 0;
            printf("💚 Player left platform. Effects stopped. 💚\n");
        }
        
        // Update snow effect
        if (snow.active) {
            snow.angle += 15;  // Rotate snow image
            if (snow.angle >= 360) {
                snow.angle = 0;
            }
            snow.timer--;
            if (snow.timer <= 0) {
                snow.active = 0;
                printf("❄️ Snow effect ended ❄️\n");
            }
        }
        
        if (platformShakeTimer > 0 && onPlatform) {
            platformShakeTimer--;
            if (platformShakeTimer > 0) {
                screenShakeTimer = 5;
                screenShakeIntensity = 5;
            }
        }
        
        updateMobilePlatforms(platforms, platformCount);
        
        if (screenShakeTimer > 0) {
            int offsetX = (rand() % (screenShakeIntensity * 2 + 1)) - screenShakeIntensity;
            int offsetY = (rand() % (screenShakeIntensity * 2 + 1)) - screenShakeIntensity;
            camera.x = originalCamera.x + offsetX;
            camera.y = originalCamera.y + offsetY;
            screenShakeTimer--;
            if (screenShakeTimer <= 0) {
                camera = originalCamera;
            }
        }
        
        if (isMoving) {
            Uint32 now = SDL_GetTicks();
            if (now - lastAnimTime > 90) { 
                curFrame = (curFrame + 1) % 5; 
                lastAnimTime = now; 
            }
        } else { 
            curFrame = 0; 
        }
        
        if (state[SDL_SCANCODE_SPACE]) {
            for (int i = 0; i < npcCount; i++) {
                if (npcs[i].active) {
                    SDL_Rect attackArea = posJoueur;
                    if (flip == SDL_FLIP_NONE) {
                        attackArea.x += 50;
                    } else {
                        attackArea.x -= 40;
                    }
                    attackArea.w = 40;
                    
                    if (collisionPlayerNPC(attackArea, npcs[i].rect)) {
                        npcs[i].health--;
                        npcs[i].isHit = 1;
                        npcs[i].hitTime = SDL_GetTicks();
                        if (npcs[i].health <= 0) {
                            npcs[i].active = 0;
                            playerScore += 100;
                            printf("Enemy defeated! Score: %d\n", playerScore);
                        }
                    }
                }
            }
        }
        
        updateNPCs(npcs, npcCount, maskSurf);
        
        int npcCollision = 0;
        for (int i = 0; i < npcCount; i++) {
            if (npcs[i].active && collisionPlayerNPC(posJoueur, npcs[i].rect)) {
                npcCollision = 1;
                break;
            }
        }
        
        if (npcCollision && collisionCooldown <= 0) {
            startShakeMinimap(&m, 12, 6);
            screenShakeTimer = 10;
            screenShakeIntensity = 6;
            collisionCooldown = 25;
            playerHealth--;
            printf("💥 Enemy hit! Health: %d | Score: %d 💥\n", playerHealth, playerScore);
            
            if (playerHealth <= 0) {
                printf("GAME OVER! Final Score: %d\n", playerScore);
                continuer = 0;
            }
            
            if (flip == SDL_FLIP_NONE) {
                posJoueur.x -= 40;
            } else {
                posJoueur.x += 40;
            }
        }
        
        if (!npcCollision && m.shakeTimer > 0 && wallHitCooldown <= 0 && !onPlatform) {
            m.shakeTimer = 0;
            m.minimapPosition = m.originalPosition;
        }
        
        if (collisionCooldown > 0) collisionCooldown--;
        if (wallHitCooldown > 0) wallHitCooldown--;

        MAJMinimap(posJoueur, &m, (SDL_Rect){0,0,0,0}, 25);

        if (posJoueur.x >= 700 && currentLevel == 1) {
            currentLevel = 2; 
            posJoueur.x = 40;
            posJoueur.y = 350;
            printf("=== LEVEL 2 REACHED! ===\n");
            
            if (maskSurf) SDL_FreeSurface(maskSurf);
            if (backTex) SDL_DestroyTexture(backTex);
            if (m.backgroundTexture) SDL_DestroyTexture(m.backgroundTexture);

            maskSurf = LoadCorrectMask("mask2.bmp");
            backTex = IMG_LoadTexture(renderer, "background2.png");
            m.backgroundTexture = IMG_LoadTexture(renderer, "minimap2.png");
            
            m.minimapPosition = (SDL_Rect){580, 20, 200, 150};
            m.originalPosition = (SDL_Rect){580, 20, 200, 150};
            m.shakeTimer = 0;
            
            initNPCs(npcs, &npcCount, 2);
            initMobilePlatforms(platforms, &platformCount, 2);
            
            onPlatform = 0;
            platformShakeTimer = 0;
            screenShakeTimer = 0;
            snow.active = 0;
        }

        // --- RENDER ---
        SDL_RenderClear(renderer);
        
        // Draw background with screen shake
        if (backTex) {
            SDL_RenderCopy(renderer, backTex, NULL, &camera);
        }
        
        // Draw mobile platform
        for (int i = 0; i < platformCount; i++) {
            if (platforms[i].active) {
                if (platformTex) {
                    SDL_RenderCopy(renderer, platformTex, NULL, &platforms[i].rect);
                } else {
                    SDL_SetRenderDrawColor(renderer, 0, 255, 0, 255);
                    SDL_RenderFillRect(renderer, &platforms[i].rect);
                }
            }
        }
        
        // Draw NPCs
        for (int i = 0; i < npcCount; i++) {
            if (npcs[i].active && npcSheet) {
                SDL_Rect srcNPC;
                if (npcs[i].isHit) {
                    srcNPC = (SDL_Rect){2 * 60, 0, 60, 60};
                } else {
                    srcNPC = (SDL_Rect){npcs[i].frame * 60, 0, 60, 60};
                }
                SDL_RenderCopy(renderer, npcSheet, &srcNPC, &npcs[i].rect);
                drawNPCHealth(renderer, npcs[i], npcs[i].rect);
            }
        }

        // Draw player - ONLY LINE 3 (STAR 3)
        SDL_Rect srcPlayer;
        if (isMoving) {
            srcPlayer = (SDL_Rect){curFrame * 51 + 2, (3 * 42) + 3, 47, 38};
        } else {
            srcPlayer = (SDL_Rect){0 * 51 + 2, (3 * 42) + 3, 47, 38};
        }
        
        if (playerSheet) {
            SDL_RenderCopyEx(renderer, playerSheet, &srcPlayer, &posJoueur, 0, NULL, flip);
        }

        // Draw SNOW EFFECT (rotating) - draws OVER everything
        if (snow.active && snow.snowTexture) {
            SDL_RenderCopyEx(renderer, snow.snowTexture, NULL, &snow.position, snow.angle, NULL, SDL_FLIP_NONE);
        }

        // Draw minimap
        afficherMinimap(renderer, &m);
        
        // Draw player on minimap
        float rX = (float)m.minimapPosition.w / 800.0f;
        float rY = (float)m.minimapPosition.h / 600.0f;
        SDL_Rect miniP = {
            m.minimapPosition.x + (int)(posJoueur.x * rX), 
            m.minimapPosition.y + (int)(posJoueur.y * rY), 
            15, 15
        };
        if (m.playerTexture) {
            SDL_RenderCopyEx(renderer, m.playerTexture, &srcPlayer, &miniP, 0, NULL, flip);
        }
        
        // Draw UI: Hearts (NO RED SQUARES ANYMORE)
        for (int i = 0; i < playerHealth; i++) {
            SDL_Rect heart = {750 - i * 25, 10, 20, 20};
            SDL_SetRenderDrawColor(renderer, 255, 0, 0, 255);
            SDL_RenderFillRect(renderer, &heart);
        }

        SDL_RenderPresent(renderer);
        SDL_Delay(16);
    }
    
    printf("\n=== GAME OVER ===\n");
    printf("Final Score: %d\n", playerScore);
    printf("Time: %u seconds\n", (SDL_GetTicks() - gameStartTime) / 1000);
    
    FILE* scoreFile = fopen("scores.txt", "a");
    if (scoreFile) {
        fprintf(scoreFile, "Score: %d | Time: %u s | Level: %d\n", playerScore, (SDL_GetTicks() - gameStartTime) / 1000, currentLevel);
        fclose(scoreFile);
    }
    
    Mix_CloseAudio();
    
    if (snow.snowTexture) SDL_DestroyTexture(snow.snowTexture);
    if (maskSurf) SDL_FreeSurface(maskSurf);
    if (backTex) SDL_DestroyTexture(backTex);
    if (playerSheet) SDL_DestroyTexture(playerSheet);
    if (npcSheet) SDL_DestroyTexture(npcSheet);
    if (platformTex) SDL_DestroyTexture(platformTex);
    libererMinimap(&m);
    
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    IMG_Quit();
    SDL_Quit();
    
    return 0;
}

