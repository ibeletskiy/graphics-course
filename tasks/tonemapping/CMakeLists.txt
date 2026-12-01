
add_executable(tonemapping
  main.cpp
  App.cpp
  Renderer.cpp
  WorldRenderer.cpp
  Rocks.cpp
  Sky.cpp
  Tone.cpp
  Lut.cpp
)

target_link_libraries(tonemapping
  PRIVATE glfw etna glm::glm wsi gui scene)

target_add_shaders(tonemapping
  shaders/terrain.frag
  shaders/terrain.vert
  shaders/rocks.vert
  shaders/rocks.frag
  shaders/fullscreen.vert
  shaders/lighting.frag
  shaders/details.frag
  shaders/sky.comp
  shaders/range.comp
  shaders/histogram.comp
  shaders/exposure.comp
  shaders/post.frag
)
