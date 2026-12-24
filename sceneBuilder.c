#include "sceneBuilder.h"
#include "cJSON.h"
#include <raylib.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <raymath.h>

bool InitScene(Scene *scene, const char *name){
    if(scene == NULL){
        printf("scene can be NULL pointer\n");
        return false;
    }

    *scene = (Scene){0};
    
    if(name == NULL || name[0] == '\0'){
        printf("name can be empty string or NULL\n");
        return false;
    }

    snprintf(scene->name, sizeof(scene->name), "%s", name);

    return true;
}

//helper function to convert form json to vec3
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

bool LoadScene(char *scenePath, Scene *scene){
    //read le file
    FILE *file = fopen(scenePath, "rb");

    if(file == NULL){
        return false;//I feel that i should also return a error msg
    }

    fseek(file, 0, SEEK_END);
    long fileSize = ftell(file);
    rewind(file);

    char *jsonData = malloc(fileSize + 1);

    if(jsonData == NULL){
        fclose(file);
        return false;
    }

    size_t bytesRead = fread(jsonData, 1, fileSize, file);
    jsonData[bytesRead] = '\0';

    fclose(file);

    //parse the frikcion jzon
    cJSON *root = cJSON_Parse(jsonData);

    if(root == NULL){
        free(jsonData);
        return false;
    }

    free(jsonData);

    cJSON *objectsArr = cJSON_GetObjectItemCaseSensitive(root, "objects");

    if (!cJSON_IsArray(objectsArr)){
        cJSON_Delete(root);
        return false;
    }

    //now lets put the json data into a struct SceneObj
    int totalObjcts = cJSON_GetArraySize(objectsArr);

    scene->objectCount = 0;//tecnically this is already zero
    
    for(int i = 0; i < totalObjcts && scene->objectCount < MAX_OBJECTS; i++){
        cJSON *item = cJSON_GetArrayItem(objectsArr, i);

        //lets get now model, pos, scale, rotation... everything
        cJSON *name = cJSON_GetObjectItemCaseSensitive(item, "name");
        if (!cJSON_IsString(name)) {
            return false;
        }
        const char *modelName = name->valuestring;

        cJSON *model = cJSON_GetObjectItemCaseSensitive(item, "model");

        if (!cJSON_IsString(model)) {
            return false;
        }

        const char *modelPath = model->valuestring;

        cJSON *position = cJSON_GetObjectItemCaseSensitive(item, "position");

        if(!cJSON_IsObject(position)){
            return false;
        }

        Vector3 positionVec;
        if(!jsonToVector3(position, &positionVec)){
            return false;
        }

        cJSON *scale = cJSON_GetObjectItemCaseSensitive(item, "scale");

        if(!cJSON_IsObject(scale)){
            return false;
        }

        Vector3 scaleVec;
        if(!jsonToVector3(scale, &scaleVec)){
            return false;
        }

        cJSON *rotation = cJSON_GetObjectItemCaseSensitive(item, "rotation");

        if(!cJSON_IsObject(rotation)){ 
            return false;
        }

        Vector3 rotationVec;
        if(!jsonToVector3(rotation, &rotationVec)){
            return false;
        }

        //population the scene
        SceneObj *obj = &scene->objects[scene->objectCount];

        strncpy(obj->name, modelName, sizeof(obj->name) - 1);
        
        strncpy(obj->modelPath, modelPath, sizeof(obj->modelPath) - 1);
        obj->modelPath[sizeof(obj->modelPath) - 1] = '\0';

        obj->model = LoadModel(obj->modelPath);

        if (obj->model.meshCount == 0) {
            return false;
        }

        obj->position = positionVec;
        obj->rotation = rotationVec;
        obj->scale = scaleVec;

        obj->selected = false;
        obj->localBounds = GetModelBoundingBox(obj->model);

        //UpdateWorldBounds(obj);
        
        scene->objectCount++;
    }

    cJSON_Delete(root);
    return scene->objectCount > 0;
}

SceneObj *GetObjectByName(Scene *scene, const char *name){
    
    //a perfect O(n) kkkkkkk
    for(int i = 0; i < scene->objectCount; i++){
        if(strcmp(scene->objects[i].name, name) == 0){
            return &scene->objects[i];
        }
    }

    return false;
}
