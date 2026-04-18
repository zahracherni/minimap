#include "minimap.h"
#include <stdlib.h>

void MAJMinimap(SDL_Rect posJoueur, Minimap* m, SDL_Rect camera, int redimensionnement) {
    int absX = posJoueur.x + camera.x;
    int absY = posJoueur.y + camera.y;
    float ratio = (float)redimensionnement / 100.0f;
    m->playerPosition.x = m->minimapPosition.x + (int)(absX * ratio);
    m->playerPosition.y = m->minimapPosition.y + (int)(absY * ratio);
    m->playerPosition.w = 10;
    m->playerPosition.h = 10;
}

void afficherMinimap(SDL_Renderer* renderer, Minimap* m) {
    updateShakeMinimap(m);
    if (m->backgroundTexture) {
        SDL_RenderCopy(renderer, m->backgroundTexture, NULL, &m->minimapPosition);
    }
    if (m->playerTexture) {
        SDL_RenderCopy(renderer, m->playerTexture, NULL, &m->playerPosition);
    }
}

void libererMinimap(Minimap* m) {
    if (m->backgroundTexture != NULL) SDL_DestroyTexture(m->backgroundTexture);
    if (m->playerTexture != NULL) SDL_DestroyTexture(m->playerTexture);
}

void startShakeMinimap(Minimap* m, int dureeFrames, int intensite) {
    if (m->shakeTimer == 0) {
        m->originalPosition = m->minimapPosition;
    }
    m->shakeTimer = dureeFrames;
    m->shakeIntensity = intensite;
}

void updateShakeMinimap(Minimap* m) {
    if (m->shakeTimer > 0) {
        int offsetX = (rand() % (m->shakeIntensity * 2 + 1)) - m->shakeIntensity;
        int offsetY = (rand() % (m->shakeIntensity * 2 + 1)) - m->shakeIntensity;
        m->minimapPosition.x = m->originalPosition.x + offsetX;
        m->minimapPosition.y = m->originalPosition.y + offsetY;
        m->shakeTimer--;
        if (m->shakeTimer <= 0) {
            m->minimapPosition = m->originalPosition;
        }
    }
}
