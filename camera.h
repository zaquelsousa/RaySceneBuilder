#ifndef CAMERA_H
#define CAMERA_H

#include "raylib.h"

typedef struct {
    Camera3D camera;

    float movementSpeed;
    float zoomSpeed;

    float yaw;
    float pitch;

    Vector3 velocity;
} SceneCamera;

void InitSceneCamera(SceneCamera *cam);
void UpdateSceneCamera(SceneCamera *cam);
void FocusCamera(SceneCamera *cam, Vector3 target);

#endif
