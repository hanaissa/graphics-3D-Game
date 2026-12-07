#include "Scene1.h"

namespace stranger_things {
void Scene1::load()
{
    name = "Byers living room";
    bounds = {-3.6f,3.6f,-3.8f,3.8f};
    spawnPosition = {-2.6f,0.0f,3.1f};
    spawnYaw = -65.0f;
    backgroundColor = {0.12f,0.10f,0.08f};
    // One game variant of each available prop. Heights are close to their real sizes.
    // Keep the telephone first so the existing interaction smoke test can use it.
    addObject("Telephone", PROJECT_ROOT "/assets/scene1/telephone/game/Vintage_Rotary_Telephone.obj",
              {2.35f,0.0f,-2.65f}, 0.865f, true, ObjectAnimation::Rock);
    addObject("Brown lamp", PROJECT_ROOT "/assets/scene1/brown_lamp/Game_2K/Vintage_Brown_Lamp_Table.obj",
              {-2.35f,0.0f,-2.65f}, 1.295f);
    addObject("Striped sofa", PROJECT_ROOT "/assets/scene1/sofa/game/Vintage_Striped_Sofa.obj",
              {0.0f,0.0f,-2.65f}, 1.08f);
    addObject("Plaid armchair", PROJECT_ROOT "/assets/scene1/armchair/Vintage_Plaid_Armchair.obj",
              {-2.45f,0.0f,-0.1f}, 1.0055f, false, ObjectAnimation::Rock, 90.0f);
    addObject("Vintage bookshelf", PROJECT_ROOT "/assets/scene1/bookshelf/Game_2K/Vintage_Bookshelf.obj",
              {3.05f,0.0f,-0.25f}, 2.063f, false, ObjectAnimation::Rock, -90.0f);
    addObject("Braided carpet", PROJECT_ROOT "/assets/scene1/carpet/Vintage_Braided_Carpet.obj",
              {0.0f,0.009f,-0.15f}, 0.022f, false, ObjectAnimation::Rock, 0.0f, false);
    addObject("Coffee table", PROJECT_ROOT "/assets/scene1/coffee_table/Game_2K/Vintage_Coffee_Table.obj",
              {0.0f,0.04f,-0.35f}, 0.545f);
    addObject("Television", PROJECT_ROOT "/assets/scene1/television/Game_2K/Vintage_CRT_Television.obj",
              {0.0f,0.0f,2.8f}, 1.48f, false, ObjectAnimation::Rock, 180.0f);
    addObject("Crochet ottoman", PROJECT_ROOT "/assets/scene1/ottoman/Vintage_Crochet_Ottoman.obj",
              {-1.65f,0.0f,0.85f}, 0.453f);
    addObject("Wooden bookshelf", PROJECT_ROOT "/assets/scene1/member4/wooden_bookshelf/Wooden_Bookshelf.obj",
              {3.05f,0.0f,2.15f}, 1.67f, false, ObjectAnimation::Rock, -90.0f);
    addObject("Alphabet wall", PROJECT_ROOT "/assets/scene1/member4/alphabet_lights/Byers_Alphabet_Lights.obj",
              {0.0f,0.0f,-3.64f}, 2.62f, false, ObjectAnimation::Rock, 0.0f, false);
    // Both light assets share an origin. Undo the ceiling model's bounds centering
    // with this placement so the strings meet the top of the alphabet wall.
    addObject("Ceiling string lights", PROJECT_ROOT "/assets/scene1/member4/alphabet_lights/Ceiling_String_Lights.obj",
              {-0.005f,2.1523f,-2.738f}, 0.470555f, false, ObjectAnimation::Rock, 0.0f, false);
    addObject("Eleven", PROJECT_ROOT "/assets/characters/eleven/dead_by_daylight_-_eleven.glb",
              {1.8f,0.0f,1.55f}, 1.6f, false, ObjectAnimation::Rock, 0.0f, true, 90.0f);
}
}
