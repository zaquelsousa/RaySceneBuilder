#include "sceneBuilder.h"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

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

bool LoadScene(char *scenePath, Scene *scene){
    
}

