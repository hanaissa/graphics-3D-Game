#include "Scene2.h"

namespace stranger_things {
void Scene2::load()
{
    name = "Forest clearing";
    outdoor = true;
    bounds = {-10.0f,10.0f,-8.0f,8.0f};
    spawnPosition = {0.0f,0.0f,4.0f};
    backgroundColor = {0.055f,0.08f,0.12f};
    // Reuse furniture until dedicated forest props are added to assets/scene2.
    addObject("Abandoned television", PROJECT_ROOT "/assets/scene1/television/Game_2K/Vintage_CRT_Television.obj",
              {-2.0f,0.0f,-1.0f}, 1.3f, true, ObjectAnimation::Float);
    addObject("Old ottoman", PROJECT_ROOT "/assets/scene1/ottoman/Vintage_Crochet_Ottoman.obj",
              {2.0f,0.0f,-1.5f}, 0.65f);
    // The supplied STL has no texture and uses Z-up. Render its material color
    // and convert its coordinates before measuring and placing the model.
    addObject("Will Byers", PROJECT_ROOT "/assets/characters/will_byers/stranger-things-will-byers.stl",
              {2.4f,0.0f,0.8f}, 1.6f, false, ObjectAnimation::Rock, 0.0f, true, -90.0f);
}
}
