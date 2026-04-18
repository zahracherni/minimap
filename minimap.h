#ifndef MINIMAP_H
#define MINIMAP_H

#include <SDL2/SDL.h>

typedef struct {
    SDL_Texture* backgroundTexture;
    SDL_Rect minimapPosition;
    SDL_Rect originalPosition;
    SDL_Texture* playerTexture;
    SDL_Rect playerPosition;
    int shakeTimer;
    int shakeIntensity;
} Minimap;

void MAJMinimap(SDL_Rect posJoueur, Minimap* m, SDL_Rect camera, int redimensionnement);
void afficherMinimap(SDL_Renderer* renderer, Minimap* m);
void libererMinimap(Minimap* m);
void startShakeMinimap(Minimap* m, int dureeFrames, int intensite);
void updateShakeMinimap(Minimap* m);

#endif
