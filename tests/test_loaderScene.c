#include "../sceneBuilder.h"
#include <assert.h>
#include <stdbool.h>

void test_load_valid_Scene(void){
    Scene scene;

    bool result = LoadScene("tests/fixtures/valid_scene.json", &scene);

    assert(result == true);
    assert(scene.objectCount > 1);
    assert(scene.name[0] != '\0');

    //pos
    assert(scene.objects[0].position.x == 1.0f);
    assert(scene.objects[0].position.y == 2.0f);
    assert(scene.objects[0].position.z == 3.0f);
    
    //rotation
    assert(scene.objects[0].rotation.x == 0.0f);
    assert(scene.objects[0].rotation.y == 90.0f);
    assert(scene.objects[0].rotation.z == 0.0f);

    //scale
    assert(scene.objects[0].scale.x == 0.5f);
    assert(scene.objects[0].scale.y == 0.5f);
    assert(scene.objects[0].scale.z == 1.0f);

    //pos
    assert(scene.objects[1].position.x == -5.0f);
    assert(scene.objects[1].position.y == 0.0f);
    assert(scene.objects[1].position.z == 10.0f);

    //rotation
    assert(scene.objects[1].rotation.x == 45.0f);
    assert(scene.objects[1].rotation.y == 0.0f);
    assert(scene.objects[1].rotation.z == 180.0f);

    //scale
    assert(scene.objects[1].scale.x == 0.5f);
    assert(scene.objects[1].scale.y == 0.5f);
    assert(scene.objects[1].scale.z == 0.5f);

}

void test_load_invalid_position_type(void) {
    Scene scene;

    bool result = LoadScene(
        "tests/fixtures/invalid_type.json",
        &scene
    );

    assert(result == false);
}

void test_load_empty_json(void) {
    Scene scene;

    bool result = LoadScene(
        "tests/fixtures/empty_scene.json",
        &scene
    );

    assert(result == false);
}


