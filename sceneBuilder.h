#ifndef SCENEBUILDER_H
#define SCENEBUILDER_H

#include <raylib.h>
#include <limits.h>
#include <stdbool.h>

#define MAX_OBJECTS 100

//here goig to have a problem on future, ENCAPSULATRION
//so on future I might do some gets and sets, BUT NOT NOW
typedef struct{
    char name[64];

    char modelPath[PATH_MAX];
    Model model;

    Vector3 position;
    Vector3 rotation;
    Vector3 scale;

    BoundingBox localBounds;
    BoundingBox worldBounds;

    bool selected;
}SceneObj;

typedef struct {
    char name[64];
    SceneObj objects[MAX_OBJECTS];
    int objectCount;
}Scene;

bool InitScene(Scene *scene, const char *name);
void UpdateWorldBounds(SceneObj *obj);
bool LoadScene(char *scenePath, Scene *scene);

SceneObj *GetObjectByName(Scene *scene, const char *name);
#endif
