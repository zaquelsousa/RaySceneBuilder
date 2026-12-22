#include "camera.h"
#include <raylib.h>
#include "raymath.h"

void InitSceneCamera(SceneCamera *cam){
    cam->camera.position = (Vector3){10.0f, 10.0f, 10.0f};
    cam->camera.target = (Vector3){0.0f, 0.0f, 0.0f};
    cam->camera.up = (Vector3){0.0f, 1.0f, 0.0f};//the camera need to point up
    cam->camera.fovy = 45.0f;
    cam->camera.projection = CAMERA_PERSPECTIVE;

    cam->movementSpeed = 10.0f;
    cam->zoomSpeed = 10.0f;
    cam->velocity = (Vector3){0.0f, 0.0f, 0.0f};

    cam->yaw = -135.0f;
    cam->pitch = -35.0f;
}

void UpdateSceneCamera(SceneCamera *cam) {
    float deltaTime = GetFrameTime();

    if (IsMouseButtonDown(MOUSE_BUTTON_RIGHT)) {
        Vector2 mouseDelta = GetMouseDelta();

        float sensitivity = 0.15f;

        cam->yaw += mouseDelta.x * sensitivity;
        cam->pitch -= mouseDelta.y * sensitivity;

        // Prevent the camera from flipping
        if (cam->pitch > 89.0f) cam->pitch = 89.0f;
        if (cam->pitch < -89.0f) cam->pitch = -89.0f;
    }

    // Calculate camera forward direction
    Vector3 forward = {
        cosf(cam->yaw * DEG2RAD) * cosf(cam->pitch * DEG2RAD),
        sinf(cam->pitch * DEG2RAD),
        sinf(cam->yaw * DEG2RAD) * cosf(cam->pitch * DEG2RAD)
    };
    forward = Vector3Normalize(forward);

    // Calculate camera right direction
    Vector3 right = Vector3CrossProduct(
        forward,
        cam->camera.up
    );

    right = Vector3Normalize(right);

    // Movement input
    Vector3 movement = {0};

    if (IsKeyDown(KEY_W)) {
        movement = Vector3Add(movement, forward);
    }

    if (IsKeyDown(KEY_S)) {
        movement = Vector3Subtract(movement, forward);
    }

    if (IsKeyDown(KEY_D)) {
        movement = Vector3Add(movement, right);
    }

    if (IsKeyDown(KEY_A)) {
        movement = Vector3Subtract(movement, right);
    }

    // Normalize to prevent faster diagonal movement
    if (Vector3Length(movement) > 0.0f) {
        movement = Vector3Normalize(movement);
    }

    // Apply movement
    Vector3 displacement = Vector3Scale(
        movement,
        cam->movementSpeed * deltaTime
    );

    cam->camera.position = Vector3Add(
        cam->camera.position,
        displacement
    );

     cam->camera.target = Vector3Add(
        cam->camera.position,
        forward
    );
}
//void FocusCamera(SceneCamera *cam, Vector3 target);
