#include <assert.h>
#include <stdbool.h>
#include <string.h>
#include "../sceneBuilder.h"

void test_init_scene(void){
    Scene scene;

    bool restult = InitScene(&scene, "Test Scene");

    assert(restult == true);
    assert(strcmp(scene.name, "Test Scene") == 0);
    assert(scene.objectCount == 0);
    
    bool test_null = InitScene(NULL, "Null scene");
    assert(!test_null == true);

    bool test_name_null = InitScene(&scene, NULL);
    assert(!test_name_null == true);
    
    bool test_name_empty = InitScene(&scene, "");
    assert(!test_name_empty == true);
}


