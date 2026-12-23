this is a tiny scene 3d scene builder, so we can import 3d models and create, save and load a scene
it offers a UI so place 3d objectrs dont become to paifull 

it saves the scene into a json file that you can use to load into a scene.

it depends on raylib obvius, raygui, raymath, cJSON


## 
you can put sceneBuilder.h and sceneBuilder.c into you project and them the loader can be use to gest what? load the scene that you just create with the scene-builder.

exemple:

```c
Scene scene;
if(!InitScene(&scene, "my room")){
    //if fail do something aboot
}

if(!LoadScene("./scene2.json", &scene)){
    //if fail do something aboot
}
```

then you can do what ever you want with the model fi
