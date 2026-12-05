#ifndef MORPH_PLAYER_H
#define MORPH_PLAYER_H
#include "core/module_api.h"

/* One game instance, private static storage; init/reset are explicit.
 * PortalPose.rotation and PlayerView.rotation are radians. */
PlayerApi PlayerModuleCreate(void);
/* Development overlay only; init turns it off. Never changes collision geometry. */
void PlayerSetDebugHitbox(bool enabled);
/* Pure narrative drawing: no mutation of the playable character. */
void PlayerDrawPortrait(int world,GameVec2 position,float scale,float seconds,bool happy,bool face_left);
#endif
