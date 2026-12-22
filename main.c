#include "camera.h"
#include "raylib.h"
#include <linux/limits.h>
#include <raymath.h>
#include <math.h>
#include <nfd.h>
#include <stdbool.h>
#include <stdio.h>
#include <limits.h>
#include "cJSON.h"

#define RAYGUI_IMPLEMENTATION
#include "raygui.h"


#define MAX_OBJECTS 100

typedef struct{
    char modelPath[PATH_MAX];
    Model model;

    Vector3 position;
    Vector3 rotation;
    Vector3 scale;

    BoundingBox localBounds;
    BoundingBox worldBounds;

    bool selected;
}SceneObj;

SceneObj objects[MAX_OBJECTS] = {0};

int objectCount = 0;
int selectedObject = -1;
char selectedPath[PATH_MAX] = "";

typedef struct {
    SceneObj objects[MAX_OBJECTS];
    int objectCount;
}Scene;

void OpenFilePicker(void){
    nfdfilteritem_t filters[1] = {"3D Models", "obj,gltf,glb,fbx"};

    nfdchar_t *outPath = NULL;

    nfdresult_t result = NFD_OpenDialog(&outPath, filters, 1, NULL);

    if(result == NFD_OKAY){
        snprintf(selectedPath, sizeof(selectedPath), "%s", outPath);
        NFD_FreePath(outPath);
    }
}


Matrix GetObjectTransform(SceneObj obj){
    Matrix scale = MatrixScale(
        obj.scale.x,
        obj.scale.y,
        obj.scale.z
    );

    Matrix rotation = MatrixRotateXYZ(
        (Vector3){
            obj.rotation.x * DEG2RAD,
            obj.rotation.y * DEG2RAD,
            obj.rotation.z * DEG2RAD
        }
    );

    Matrix translation = MatrixTranslate(
        obj.position.x,
        obj.position.y,
        obj.position.z
    );

    Matrix transform = MatrixMultiply(
        MatrixMultiply(scale, rotation),
        translation
    );

    return transform;
}

void UpdateWorldBounds(SceneObj *obj) {

    Matrix transform = GetObjectTransform(*obj);

    transform = MatrixMultiply(obj->model.transform, transform);

    Vector3 corners[8] = {
        {obj->localBounds.min.x, obj->localBounds.min.y, obj->localBounds.min.z},
        {obj->localBounds.max.x, obj->localBounds.min.y, obj->localBounds.min.z},
        {obj->localBounds.min.x, obj->localBounds.max.y, obj->localBounds.min.z},
        {obj->localBounds.max.x, obj->localBounds.max.y, obj->localBounds.min.z},
        {obj->localBounds.min.x, obj->localBounds.min.y, obj->localBounds.max.z},
        {obj->localBounds.max.x, obj->localBounds.min.y, obj->localBounds.max.z},
        {obj->localBounds.min.x, obj->localBounds.max.y, obj->localBounds.max.z},
        {obj->localBounds.max.x, obj->localBounds.max.y, obj->localBounds.max.z}
    };

    for (int i = 0; i < 8; i++) {

        Vector3 world = Vector3Transform(corners[i], transform);

        if (i == 0) {
            obj->worldBounds.min = world;
            obj->worldBounds.max = world;
            continue;
        }

        obj->worldBounds.min.x = fminf(obj->worldBounds.min.x, world.x);
        obj->worldBounds.min.y = fminf(obj->worldBounds.min.y, world.y);
        obj->worldBounds.min.z = fminf(obj->worldBounds.min.z, world.z);

        obj->worldBounds.max.x = fmaxf(obj->worldBounds.max.x, world.x);
        obj->worldBounds.max.y = fmaxf(obj->worldBounds.max.y, world.y);
        obj->worldBounds.max.z = fmaxf(obj->worldBounds.max.z, world.z);
    }
}

cJSON *Vector3ToJSON(Vector3 vector) {
    cJSON *json = cJSON_CreateObject();

    cJSON_AddNumberToObject(json, "x", vector.x);
    cJSON_AddNumberToObject(json, "y", vector.y);
    cJSON_AddNumberToObject(json, "z", vector.z);

    return json;
}

void saveData(const Scene *scene){
    cJSON *root = cJSON_CreateObject();
    cJSON *objectsArray = cJSON_CreateArray();

    cJSON_AddItemToObject(root, "objects", objectsArray);

    for(int i = 0; i < scene->objectCount; i++){
        //SceneObj *obj = &objects[i];
        const SceneObj *obj = &scene->objects[i];

        cJSON *object = cJSON_CreateObject();

        cJSON_AddStringToObject(
            object, "model", obj->modelPath
        );

        cJSON_AddItemToObject(
            object, "position", Vector3ToJSON(obj->position)
        );

        cJSON_AddItemToObject(
            object, "rotation", Vector3ToJSON(obj->rotation)
        );

        cJSON_AddItemToObject(
            object, "scale", Vector3ToJSON(obj->scale)
        );

        cJSON_AddItemToArray(objectsArray, object);
    }

    //serialize and write the file
    char *jsonString = cJSON_Print(root);

    FILE *file = fopen("scene.json", "w");

    if (file != NULL && jsonString != NULL) {
        fputs(jsonString, file);
        fclose(file);
    } else {
        printf("Failed to save scene.\n");
    }

    free(jsonString);
    cJSON_Delete(root);
}


bool jsonToVector3(cJSON *json, Vector3 *vector) {
    if(!cJSON_IsObject(json)) {
        return false;
    }

    cJSON *x = cJSON_GetObjectItemCaseSensitive(json, "x");
    cJSON *y = cJSON_GetObjectItemCaseSensitive(json, "y");
    cJSON *z = cJSON_GetObjectItemCaseSensitive(json, "z");

    if (!cJSON_IsNumber(x) ||
        !cJSON_IsNumber(y) ||
        !cJSON_IsNumber(z)) {
        return false;
    }

    vector->x = (float)x->valuedouble;
    vector->y = (float)y->valuedouble;
    vector->z = (float)z->valuedouble;

    return true;
}

bool loadScene(char *scenePath, Scene *scene){
    //read the file
    FILE *file = fopen(scenePath, "rb");

    if (file == NULL) {
        perror("Could not open scene");
        return false;
    }

    fseek(file, 0, SEEK_END);
    long fileSize = ftell(file);
    rewind(file);

    char *jsonData = malloc(fileSize + 1);

    if (jsonData == NULL) {
        fclose(file);
        return false;
    }

    size_t bytesRead = fread(jsonData, 1, fileSize, file);
    jsonData[bytesRead] = '\0';

    fclose(file);

    //parse to json
    cJSON *root = cJSON_Parse(jsonData);

    if (root == NULL) {
        printf("JSON parsing failed: %s\n", cJSON_GetErrorPtr());
        free(jsonData);
        return false;
    }

    free(jsonData);

    cJSON *objectsArray = cJSON_GetObjectItemCaseSensitive(
            root,
            "objects"
            );

    if (!cJSON_IsArray(objectsArray)) {
        printf("Invalid scene format\n");
        cJSON_Delete(root);
        return false;
    }

    //converto to struct sceneOBJ
    int totalObjects = cJSON_GetArraySize(objectsArray);

    printf("Objects found in JSON: %d\n", totalObjects);

    scene->objectCount = 0;

    for (int i = 0; i < totalObjects && scene->objectCount < MAX_OBJECTS; i++) {
        printf("\nProcessing object %d\n", i);

        cJSON *item = cJSON_GetArrayItem(objectsArray, i);

        // Get model, position, rotation and scale.
        cJSON *model = cJSON_GetObjectItemCaseSensitive(item, "model");

        if (!cJSON_IsString(model)) {
            printf("Invalid model field\n");
            continue;
        }

        const char *modelPath = model->valuestring;

        cJSON *position = cJSON_GetObjectItemCaseSensitive(item, "position");

        if(!cJSON_IsObject(position)){
            printf("Invalid position field\n");
            continue;
        }
        
        Vector3 positionVec;
        if(!jsonToVector3(position, &positionVec)){
            printf("Could not parse position\n");
            continue;
        }

        cJSON *scale = cJSON_GetObjectItemCaseSensitive(item, "scale");

        if(!cJSON_IsObject(scale)){
            printf("Invalid scale field");
            continue;
        }
        
        Vector3 scaleVec;
        if(!jsonToVector3(scale, &scaleVec)){
            printf("Could not parse scale");
            continue;
        }
        
        cJSON *rotation = cJSON_GetObjectItemCaseSensitive(item, "rotation");

        if(!cJSON_IsObject(rotation)){ 
            printf("Invalid rotation field");
            continue;
        }
        
        Vector3 rotationVec;
        if(!jsonToVector3(rotation, &rotationVec)){
            printf("Could not parse rotation");
            continue;
        }

        //populate the scene
        SceneObj *obj = &scene->objects[scene->objectCount];

        obj->model = LoadModel(modelPath);
        strncpy(obj->modelPath, modelPath, sizeof(obj->modelPath) - 1);
        obj->modelPath[sizeof(obj->modelPath) - 1] = '\0';

        if (obj->model.meshCount == 0) {
            printf("Failed to load model: %s\n", modelPath);
            continue;
        }

        obj->position = positionVec;
        obj->rotation = rotationVec;
        obj->scale = scaleVec;

        obj->selected = false;
        obj->localBounds = GetModelBoundingBox(obj->model);

        UpdateWorldBounds(obj);

        scene->objectCount++;
    }
    
    cJSON_Delete(root);
    return scene->objectCount > 0;;
}

//gizmo for when select a model
void DrawGizmo(SceneObj *obj) {
    Vector3 p = obj->position;

    float size = 2.0f;

    // X axis - Red
    DrawLine3D(
        p,
        (Vector3){p.x + size, p.y, p.z},
        RED
    );

    DrawSphere(
        (Vector3){p.x + size, p.y, p.z},
        0.08f,
        RED
    );

    // Y axis - Green
    DrawLine3D(
        p,
        (Vector3){p.x, p.y + size, p.z},
        GREEN
    );

    DrawSphere(
        (Vector3){p.x, p.y + size, p.z},
        0.08f,
        GREEN
    );

    // Z axis - Blue
    DrawLine3D(
        p,
        (Vector3){p.x, p.y, p.z + size},
        BLUE
    );

    DrawSphere(
        (Vector3){p.x, p.y, p.z + size},
        0.08f,
        BLUE
    );
}
//to change the slides cors
void SetSliderAxisColor(Color color) {
    GuiSetStyle(SLIDER, BASE_COLOR_NORMAL, ColorToInt(color));
    GuiSetStyle(SLIDER, BASE_COLOR_FOCUSED, ColorToInt(color));
    GuiSetStyle(SLIDER, BASE_COLOR_PRESSED, ColorToInt(color));
}

int main(void){
    // Initialization
    const int screenWidth = 1280;
    const int screenHeight = 720;

    InitWindow(screenWidth, screenHeight, "scene bulder");

    //initialize NDF so we can use the file picker
    NFD_Init();
    
    SceneCamera camera = {0};
    InitSceneCamera(&camera);

    Scene scene = {0};

    SetTargetFPS(60);
    Rectangle inspectorRect = {
        .x = screenWidth - 340,
        .y = 0,
        .width = 320,
        .height = screenHeight
    };
    while (!WindowShouldClose()){
        // Update
        if (IsCursorHidden()) UpdateSceneCamera(&camera);

        // Toggle camera controls
        if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT))
        {
            if (IsCursorHidden()) EnableCursor();
            else DisableCursor();
        }

        // Select model on mouse click
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            Vector2 mouse = GetMousePosition();

            bool clickingUI = selectedObject >= 0 &&
                 CheckCollisionPointRec(mouse, inspectorRect);
            
            if (!clickingUI) {
                Ray ray = GetScreenToWorldRay(mouse, camera.camera);
                selectedObject = -1;

                for (int i = 0; i < scene.objectCount; i++) {
                    RayCollision hit = GetRayCollisionBox(
                            ray,
                            scene.objects[i].worldBounds
                            );

                    if (hit.hit) {
                        selectedObject = i;
                    }
                }
            }
        }

        
        //update rotation for the AABB
        for (int i = 0; i < scene.objectCount; i++) {
            UpdateWorldBounds(&scene.objects[i]);
        }
        // Draw
        BeginDrawing();

        ClearBackground(PURPLE);

        BeginMode3D(camera.camera);
        //render le gizmo
        if (selectedObject >= 0 &&
                selectedObject < scene.objectCount) {

            DrawGizmo(&scene.objects[selectedObject]);
        }
        for(int i = 0; i < scene.objectCount; i++){
            //rende rthe loaded scene
            SceneObj *sceneObj = &scene.objects[i];

            Matrix scene_transform = GetObjectTransform(*sceneObj);

            scene_transform = MatrixMultiply(sceneObj->model.transform, scene_transform);

            for (int j = 0; j < sceneObj->model.meshCount; j++) {

                int materialIndex = sceneObj->model.meshMaterial[j];

                DrawMesh(
                        sceneObj->model.meshes[j],
                        sceneObj->model.materials[materialIndex],
                        scene_transform
                        );
            }

            if (i == selectedObject) {
                DrawBoundingBox(sceneObj->worldBounds, GREEN);
            }

        }
        
        

        DrawGrid(10, 1.0f);

        EndMode3D();

        Rectangle importModelButton = {
            .x = 50,
            .y = 50,
            .width = 120,
            .height = 30
        };

        if (GuiButton(importModelButton, "#159# import model")) {
            OpenFilePicker();

            if (selectedPath[0] != '\0' && objectCount < MAX_OBJECTS) {
                SceneObj *obj = &scene.objects[scene.objectCount];

                obj->model = LoadModel(selectedPath);
                snprintf(obj->modelPath, sizeof(obj->modelPath), "%s", selectedPath);

                if (obj->model.meshCount > 0) {
                    obj->position = (Vector3){0, 0, 0};
                    obj->scale = (Vector3){0.02f, 0.02f, 0.02f};
                    obj->rotation = (Vector3){0, 0, 0};
                    obj->selected = false;

                    obj->localBounds = GetModelBoundingBox(obj->model);
                    UpdateWorldBounds(obj);

                    scene.objectCount++;
                } else {
                    UnloadModel(obj->model);
                    printf("Failed to load model\n");
                }
            }

        }

        Rectangle saveButton = {
            .x = 50,
            .y = 100,
            .width = 120,
            .height = 30
        };

        if (GuiButton(saveButton, "#159# Save Scene")) {
            saveData(&scene);
        }

        Rectangle loadButton = {
            .x = 50,
            .y = 150,
            .width = 120,
            .height = 30
        };

        if (GuiButton(loadButton, "#159# Load Scene")) {
            if (loadScene("./scene.json", &scene)) {
                selectedObject = -1;
                printf("Scene loaded: %d objects\n", scene.objectCount);
            } else {
                printf("Failed to load scene\n");
            }
        }

        if (selectedObject >= 0) {
            SceneObj *obj = &objects[selectedObject];

            GuiPanel(inspectorRect, "Object Inspector");

            int x = inspectorRect.x + 15;
            int width = inspectorRect.width - 30;
            int y = 65;
            int spacing = 28;

            GuiLabel((Rectangle){x, y, width, 20}, "Position");
            y += spacing;
            
            SetSliderAxisColor(RED);
            GuiSliderBar(
                    (Rectangle){x, y, width, 20},
                    "X", TextFormat("%.2f", obj->position.x),
                    &scene.objects[selectedObject].position.x, -10.0f, 10.0f
                    );
            y += spacing;

            SetSliderAxisColor(GREEN);
            GuiSliderBar(
                    (Rectangle){x, y, width, 20},
                    "Y", TextFormat("%.2f", obj->position.y),
                    &scene.objects[selectedObject].position.y, -10.0f, 10.0f
                    );
            y += spacing;

            SetSliderAxisColor(BLUE);
            GuiSliderBar(
                    (Rectangle){x, y, width, 20},
                    "Z", TextFormat("%.2f", obj->position.z),
                    &scene.objects[selectedObject].position.z, -10.0f, 10.0f
                    );
            y += spacing + 10;

            GuiLabel((Rectangle){x, y, width, 20}, "Rotation");
            y += spacing;
            
            SetSliderAxisColor(RED);
            GuiSliderBar(
                    (Rectangle){x, y, width, 20},
                    "X", TextFormat("%.1f", obj->rotation.x),
                    &scene.objects[selectedObject].rotation.x, -180.0f, 180.0f
                    );
            y += spacing;
            
            SetSliderAxisColor(GREEN);
            GuiSliderBar(
                    (Rectangle){x, y, width, 20},
                    "Y", TextFormat("%.1f", obj->rotation.y),
                    &scene.objects[selectedObject].rotation.y, -180.0f, 180.0f
                    );
            y += spacing;
            
            SetSliderAxisColor(BLUE);
            GuiSliderBar(
                    (Rectangle){x, y, width, 20},
                    "Z", TextFormat("%.1f", obj->rotation.z),
                    &scene.objects[selectedObject].rotation.z, -180.0f, 180.0f
                    );
            y += spacing + 10;

            GuiLabel((Rectangle){x, y, width, 20}, "Scale");
            y += spacing;
            
            SetSliderAxisColor(RED);
            GuiSliderBar(
                    (Rectangle){x, y, width, 20},
                    "X", TextFormat("%.3f", obj->scale.x),
                    &scene.objects[selectedObject].scale.x, 0.001f, 1.0f
                    );
            y += spacing;
            
            SetSliderAxisColor(GREEN);
            GuiSliderBar(
                    (Rectangle){x, y, width, 20},
                    "Y", TextFormat("%.3f", obj->scale.y),
                    &scene.objects[selectedObject].scale.y, 0.001f, 1.0f
                    );
            y += spacing;

            SetSliderAxisColor(BLUE);
            GuiSliderBar(
                    (Rectangle){x, y, width, 20},
                    "Z", TextFormat("%.3f", obj->scale.z),
                    &scene.objects[selectedObject].scale.z, 0.001f, 1.0f
                    );

            GuiLabel(
                    (Rectangle){x, y + spacing, width, 20},
                    TextFormat("Meshes: %d", obj->model.meshCount)
                    );
        }



        if (selectedObject >= 0) {
            DrawText("MODEL SELECTED",
                    GetScreenWidth() - 110, 10, 10, YELLOW);
        }
        DrawText(selectedPath, 20, 100, 20, YELLOW);
        DrawFPS(10, 10);

        EndDrawing();
    }

    // De-Initialization
    CloseWindow();
    NFD_Quit();
    return 0;
}
