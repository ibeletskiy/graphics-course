
add_executable(grass
  main.cpp
  App.cpp
  Renderer.cpp
  WorldRenderer.cpp
  Rocks.cpp
  Grass.cpp
  Sky.cpp
  Tone.cpp
  Lut.cpp
)

target_link_libraries(grass
  PRIVATE glfw etna glm::glm wsi gui scene)

target_add_shaders(grass
  shaders/terrain.frag
  shaders/terrain.vert
  shaders/rocks.vert
  shaders/rocks.frag
  shaders/grass.comp
  shaders/grass.vert
  shaders/grass.frag
  shaders/fullscreen.vert
  shaders/lighting.frag
  shaders/details.vert
  shaders/details.frag
  shaders/sky.comp
  shaders/range.comp
  shaders/histogram.comp
  shaders/exposure.comp
  shaders/post.frag
)
