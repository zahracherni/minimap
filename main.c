#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <SDL2/SDL_mixer.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <math.h>
#include "minimap.h"

typedef struct {
    SDL_Rect rect;
    int active;
    int direction;
    int frame;
    Uint32 lastMove;
} NPC;

typedef struct {
    SDL_Rect rect;
    int active;
    int direction;
    int speed;
    int leftBound;
    int rightBound;
} MobilePlatform;

SDL_Color GetPixel(SDL_Surface *pSurface, int x, int y) {
    SDL_Color color = {255, 255, 255, 255};
    if (pSurface && x >= 0 && y >= 0 && x < pSurface->w && y < pSurface->h) {
        Uint32 *pixels = (Uint32 *)pSurface->pixels;
        Uint32 pixel = pixels[(y * pSurface->w) + x];
        SDL_GetRGB(pixel, pSurface->format, &color.r, &color.g, &color.b);
    }
    return color;
}

int collisionParfaite(SDL_Surface *mask, SDL_Rect pos) {
    if (!mask) return 0;
    if (pos.x < 0 || pos.y < 0 || pos.x + pos.w > 800 || pos.y + pos.h > 600) return 1;
    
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

int collisionPlayerNPC(SDL_Rect player, SDL_Rect npc) {
    return (player.x < npc.x + npc.w && player.x + player.w > npc.x &&
            player.y < npc.y + npc.h && player.y + player.h > npc.y);
}

int collisionPlayerPlatform(SDL_Rect player, SDL_Rect platform) {
    return (player.x < platform.x + platform.w &&
            player.x + player.w > platform.x &&
            player.y < platform.y + platform.h &&
            player.y + player.h > platform.y);
}

void initNPCs(NPC npcs[], int *count, int level) {
    if (level == 1) {
        npcs[0].rect = (SDL_Rect){300, 400, 60, 60};
        npcs[0].active = 1;
        npcs[0].direction = 1;
        npcs[0].frame = 0;
        npcs[0].lastMove = 0;
        npcs[1].rect = (SDL_Rect){550, 200, 60, 60};
        npcs[1].active = 1;
        npcs[1].direction = -1;
        npcs[1].frame = 0;
        npcs[1].lastMove = 0;
        *count = 2;
    } else {
        npcs[0].rect = (SDL_Rect){200, 300, 60, 60};
        npcs[0].active = 1;
        npcs[0].direction = 1;
        npcs[0].frame = 0;
        npcs[0].lastMove = 0;
        *count = 1;
    }
}

void updateNPCs(NPC npcs[], int count, SDL_Surface *mask) {
    for (int i = 0; i < count; i++) {
        if (!npcs[i].active) continue;
        Uint32 now = SDL_GetTicks();
        if (now - npcs[i].lastMove > 500) {
            SDL_Rect nextPos = npcs[i].rect;
            nextPos.x += npcs[i].direction * 10;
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

SDL_Surface* LoadCorrectMask(const char* filename) {
    SDL_Surface* temp = SDL_LoadBMP(filename);
    if (!temp) return NULL;
    SDL_Surface* optimized = SDL_ConvertSurfaceFormat(temp, SDL_PIXELFORMAT_RGBA8888, 0);
    SDL_FreeSurface(temp);
    return optimized;
}

int main(int argc, char* argv[]) {
    (void)argc; (void)argv;
    srand(time(NULL));
    
    if (SDL_Init(SDL_INIT_VIDEO) < 0) return 1;
    if (IMG_Init(IMG_INIT_PNG) == 0) return 1;
    
    if (Mix_OpenAudio(44100, MIX_DEFAULT_FORMAT, 2, 2048) < 0) {
        printf("Audio error\n");
    } else {
        Mix_Music *music = Mix_LoadMUS("music.mp3");
        if (music) {
            Mix_PlayMusic(music, -1);
        }
    }

    SDL_Window* window = SDL_CreateWindow("Maze Runner", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 800, 600, 0);
    if (!window) return 1;
    SDL_Renderer* renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);
    if (!renderer) return 1;

    int currentLevel = 1;
    SDL_Rect posJoueur = {100, 450, 60, 60};
    int curFrame = 0, isMoving = 0;
    SDL_RendererFlip flip = SDL_FLIP_NONE;
    int screenShakeTimer = 0;
    int screenShakeIntensity = 0;
    SDL_Rect originalCamera = {0, 0, 800, 600};
    SDL_Rect camera = {0, 0, 800, 600};
    int wallHitCooldown = 0;
    int playerHealth = 5;
    int playerScore = 0;
    Uint32 gameStartTime = SDL_GetTicks();
    (void)playerScore;
    (void)gameStartTime;
    
    int platformJustTouched = 0;
    int wasOnPlatform = 0;
    
    SDL_Texture* snowTexture = IMG_LoadTexture(renderer, "snow.png");
    SDL_Rect snowPos = {10, 10, 80, 80};
    double snowAngle = 0;
    int snowActive = 0;
    int snowTimer = 0;
    
    SDL_Texture* backTex1 = NULL;
    SDL_Surface* bgSurface = IMG_Load("background1.png");
    if (bgSurface) {
        if (bgSurface->w != 800 || bgSurface->h != 600) {
            SDL_Surface* resized = SDL_CreateRGBSurface(0, 800, 600, 32, 0, 0, 0, 0);
            SDL_BlitScaled(bgSurface, NULL, resized, NULL);
            backTex1 = SDL_CreateTextureFromSurface(renderer, resized);
            SDL_FreeSurface(resized);
        } else {
            backTex1 = SDL_CreateTextureFromSurface(renderer, bgSurface);
        }
        SDL_FreeSurface(bgSurface);
    } else {
        SDL_Surface* fallback = SDL_CreateRGBSurface(0, 800, 600, 32, 0, 0, 0, 0);
        SDL_FillRect(fallback, NULL, SDL_MapRGB(fallback->format, 135, 206, 235));
        backTex1 = SDL_CreateTextureFromSurface(renderer, fallback);
        SDL_FreeSurface(fallback);
    }
    
    SDL_Texture* backTex2 = NULL;
    bgSurface = IMG_Load("background2.png");
    if (bgSurface) {
        if (bgSurface->w != 800 || bgSurface->h != 600) {
            SDL_Surface* resized = SDL_CreateRGBSurface(0, 800, 600, 32, 0, 0, 0, 0);
            SDL_BlitScaled(bgSurface, NULL, resized, NULL);
            backTex2 = SDL_CreateTextureFromSurface(renderer, resized);
            SDL_FreeSurface(resized);
        } else {
            backTex2 = SDL_CreateTextureFromSurface(renderer, bgSurface);
        }
        SDL_FreeSurface(bgSurface);
    } else {
        SDL_Surface* fallback = SDL_CreateRGBSurface(0, 800, 600, 32, 0, 0, 0, 0);
        SDL_FillRect(fallback, NULL, SDL_MapRGB(fallback->format, 34, 139, 34));
        backTex2 = SDL_CreateTextureFromSurface(renderer, fallback);
        SDL_FreeSurface(fallback);
    }
    
    SDL_Texture* currentBackTex = backTex1;
    
    SDL_Texture* minimapTex1 = NULL;
    SDL_Surface* minimapSurface = IMG_Load("minimap1.png");
    if (minimapSurface) {
        if (minimapSurface->w != 200 || minimapSurface->h != 150) {
            SDL_Surface* resized = SDL_CreateRGBSurface(0, 200, 150, 32, 0, 0, 0, 0);
            SDL_BlitScaled(minimapSurface, NULL, resized, NULL);
            minimapTex1 = SDL_CreateTextureFromSurface(renderer, resized);
            SDL_FreeSurface(resized);
        } else {
            minimapTex1 = SDL_CreateTextureFromSurface(renderer, minimapSurface);
        }
        SDL_FreeSurface(minimapSurface);
    } else {
        SDL_Surface* fallback = SDL_CreateRGBSurface(0, 200, 150, 32, 0, 0, 0, 0);
        SDL_FillRect(fallback, NULL, SDL_MapRGB(fallback->format, 100, 100, 100));
        minimapTex1 = SDL_CreateTextureFromSurface(renderer, fallback);
        SDL_FreeSurface(fallback);
    }
    
    SDL_Texture* minimapTex2 = NULL;
    minimapSurface = IMG_Load("minimap2.png");
    if (minimapSurface) {
        if (minimapSurface->w != 200 || minimapSurface->h != 150) {
            SDL_Surface* resized = SDL_CreateRGBSurface(0, 200, 150, 32, 0, 0, 0, 0);
            SDL_BlitScaled(minimapSurface, NULL, resized, NULL);
            minimapTex2 = SDL_CreateTextureFromSurface(renderer, resized);
            SDL_FreeSurface(resized);
        } else {
            minimapTex2 = SDL_CreateTextureFromSurface(renderer, minimapSurface);
        }
        SDL_FreeSurface(minimapSurface);
    } else {
        SDL_Surface* fallback = SDL_CreateRGBSurface(0, 200, 150, 32, 0, 0, 0, 0);
        SDL_FillRect(fallback, NULL, SDL_MapRGB(fallback->format, 150, 150, 150));
        minimapTex2 = SDL_CreateTextureFromSurface(renderer, fallback);
        SDL_FreeSurface(fallback);
    }
    
    SDL_Surface* maskSurf = LoadCorrectMask("mask1.bmp");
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
    m.backgroundTexture = minimapTex1;
    m.playerTexture = IMG_LoadTexture(renderer, "gp.png");
    m.minimapPosition = (SDL_Rect){580, 20, 200, 150};
    m.originalPosition = (SDL_Rect){580, 20, 200, 150};
    m.playerPosition = (SDL_Rect){0, 0, 10, 10};
    m.shakeTimer = 0;
    m.shakeIntensity = 5;

    int continuer = 1;
    SDL_Event event;
    Uint32 lastAnimTime = 0;
    
    while (continuer) {
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) continuer = 0;
            if (event.type == SDL_KEYDOWN) {
                if (event.key.keysym.sym == SDLK_ESCAPE) continuer = 0;
                if (event.key.keysym.sym == SDLK_m) {
                    if (Mix_PausedMusic()) {
                        Mix_ResumeMusic();
                    } else {
                        Mix_PauseMusic();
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
        }
        
        if (!wallCollision) {
            posJoueur = nextPos;
        }
        
        int onPlatform = 0;
        for (int i = 0; i < platformCount; i++) {
            if (platforms[i].active && 
                collisionPlayerPlatform(posJoueur, platforms[i].rect)) {
                onPlatform = 1;
                break;
            }
        }
        
        if (onPlatform && !wasOnPlatform) {
            platformJustTouched = 1;
        }
        
        if (!onPlatform && wasOnPlatform) {
            platformJustTouched = 0;
        }
        
        if (platformJustTouched) {
            screenShakeTimer = 20;
            screenShakeIntensity = 12;
            startShakeMinimap(&m, 15, 8);
            
            if (snowTexture) {
                snowActive = 1;
                snowTimer = 60;
                snowAngle = 0;
            }
            
            platformJustTouched = 0;
        }
        
        wasOnPlatform = onPlatform;
        
        if (snowActive) {
            snowAngle += 20;
            if (snowAngle >= 360) snowAngle = 0;
            snowTimer--;
            if (snowTimer <= 0) snowActive = 0;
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
        
        if (wallHitCooldown > 0) wallHitCooldown--;

        MAJMinimap(posJoueur, &m, (SDL_Rect){0,0,0,0}, 25);

        if (posJoueur.x >= 700 && currentLevel == 1) {
            currentLevel = 2; 
            posJoueur.x = 40;
            posJoueur.y = 350;
            currentBackTex = backTex2;
            m.backgroundTexture = minimapTex2;
            
            if (maskSurf) SDL_FreeSurface(maskSurf);
            maskSurf = LoadCorrectMask("mask2.bmp");
            
            initMobilePlatforms(platforms, &platformCount, 2);
            
            wasOnPlatform = 0;
            platformJustTouched = 0;
            screenShakeTimer = 0;
            snowActive = 0;
        }

        SDL_RenderClear(renderer);
        
        if (currentBackTex) {
            SDL_RenderCopy(renderer, currentBackTex, NULL, &camera);
        }
        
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
        
        for (int i = 0; i < npcCount; i++) {
            if (npcs[i].active && npcSheet) {
                SDL_Rect srcNPC = {npcs[i].frame * 60, 0, 60, 60};
                SDL_RenderCopy(renderer, npcSheet, &srcNPC, &npcs[i].rect);
            }
        }

        SDL_Rect srcPlayer;
        if (isMoving) {
            srcPlayer = (SDL_Rect){curFrame * 51 + 2, (3 * 42) + 3, 47, 38};
        } else {
            srcPlayer = (SDL_Rect){0 * 51 + 2, (3 * 42) + 3, 47, 38};
        }
        
        if (playerSheet) {
            SDL_RenderCopyEx(renderer, playerSheet, &srcPlayer, &posJoueur, 0, NULL, flip);
        }

        if (snowActive && snowTexture) {
            SDL_RenderCopyEx(renderer, snowTexture, NULL, &snowPos, snowAngle, NULL, SDL_FLIP_NONE);
        }

        afficherMinimap(renderer, &m);
        
        float rX = (float)m.minimapPosition.w / 800.0f;
        float rY = (float)m.minimapPosition.h / 600.0f;
        SDL_Rect miniP = {
            m.minimapPosition.x + (int)(posJoueur.x * rX), 
            m.minimapPosition.y + (int)(posJoueur.y * rY), 
            12, 12
        };
        if (m.playerTexture) {
            SDL_RenderCopyEx(renderer, m.playerTexture, &srcPlayer, &miniP, 0, NULL, flip);
        }
        
        for (int i = 0; i < playerHealth; i++) {
            SDL_Rect heart = {750 - i * 25, 10, 20, 20};
            SDL_SetRenderDrawColor(renderer, 255, 0, 0, 255);
            SDL_RenderFillRect(renderer, &heart);
        }

        SDL_RenderPresent(renderer);
        SDL_Delay(16);
    }
    
    if (snowTexture) SDL_DestroyTexture(snowTexture);
    if (maskSurf) SDL_FreeSurface(maskSurf);
    if (backTex1) SDL_DestroyTexture(backTex1);
    if (backTex2) SDL_DestroyTexture(backTex2);
    if (minimapTex1) SDL_DestroyTexture(minimapTex1);
    if (minimapTex2) SDL_DestroyTexture(minimapTex2);
    if (playerSheet) SDL_DestroyTexture(playerSheet);
    if (npcSheet) SDL_DestroyTexture(npcSheet);
    if (platformTex) SDL_DestroyTexture(platformTex);
    libererMinimap(&m);
    
    Mix_CloseAudio();
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    IMG_Quit();
    SDL_Quit();
    
    return 0;
}
